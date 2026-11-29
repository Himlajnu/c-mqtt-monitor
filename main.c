#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <mosquitto.h>
#include <cjson/cJSON.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <stdatomic.h>
#include <math.h>

#include "settings.h"
#include "exit.h"
#include "storage.h"
#include "display.h"
#include "alerts.h"

static volatile sig_atomic_t shutdown_requested = 0;
static atomic_bool mqtt_failed = false;

static void handle_shutdown(int signal_number) {
    (void)signal_number;
    shutdown_requested = 1;
}


struct Device snapshot[MAX_DEVICES];

const struct timespec refresh_interval = {
    .tv_sec = 0,
    .tv_nsec = 500000000L
};




static void on_connect(struct mosquitto *client, void *userdata, int code) {
    (void)userdata;
    if (code != 0) {
        fprintf(stderr, "Broker rejeccted connection: %s\n", mosquitto_connack_string(code));

        atomic_store(&mqtt_failed, true);
        return;
    }

    fprintf(stderr, "Connected; requesting subscription\n");

    int result = mosquitto_subscribe(client, NULL, "iot/devices/+/telemetry", 0);

    if (result != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "Subscription request failed: %s\n", mosquitto_strerror(result));
        if (result != MOSQ_ERR_NO_CONN) {
            atomic_store(&mqtt_failed, true);
        }
    }
}
static void on_disconnect(struct mosquitto *client, void *userdata, int code) {
    (void)client;
    (void)userdata;
    
    if (code == 0) {
        fprintf(stderr, "Disconnected intentionally\n");
    }
    else {
        fprintf(stderr, "Connection lost: %s; reconnecting automatically\n", mosquitto_strerror(code));
    }

    return;
}

static void on_subscribe(struct mosquitto *client, void *userdata, int message_id, int qos_count, const int *granted_qos) {
    //because we only have 1 topic filter, we expect there to be only 1 result
    (void)client;
    (void)userdata;

    if (qos_count != 1 || granted_qos == NULL) {
        fprintf(stderr, "Unexpected subscription response\n");
        atomic_store(&mqtt_failed, true);
        return;
    }

    if (granted_qos[0] < 0 || granted_qos[0] > 2) {
        fprintf(stderr, "Broker rejected subscription request %d\n", message_id);

        atomic_store(&mqtt_failed, true);
        return;
    }

    fprintf(stderr, "Subscription confirmed, QoS %d\n", granted_qos[0]);
}

static void on_message(struct mosquitto *client, void *userdata, const struct mosquitto_message *message) {
    (void)client;
    FILE *log_file = userdata;

    if (message->payloadlen <= 0) {
        fprintf(stderr, "Received an empty payload\n");
        return;
    }
    cJSON *json = cJSON_ParseWithLength(message-> payload, (size_t)message->payloadlen);

    if (json == NULL) {
        fprintf(stderr, "Invalid JSON on topic %s\n", message->topic);
        return;
    }

    const cJSON *device_id = cJSON_GetObjectItemCaseSensitive(json, "device_id");
    const cJSON *temperature = cJSON_GetObjectItemCaseSensitive(json, "temperature");
    const cJSON *humidity = cJSON_GetObjectItemCaseSensitive(json, "humidity");
    const cJSON *battery = cJSON_GetObjectItemCaseSensitive(json, "battery");
    const cJSON *timestamp = cJSON_GetObjectItemCaseSensitive(json, "timestamp");

    if (!cJSON_IsString(device_id)) {
        fprintf(stderr, "Fauly device ID received\n");
        //if no device_id, we cannot attach any information, so return the function or something.
        cJSON_Delete(json);
        return;
    }
    if (!cJSON_IsNumber(temperature)) {
        fprintf(stderr, "Faulty temperature received\n");
        cJSON_Delete(json);
        return;
    }
    if (!cJSON_IsNumber(humidity)) {
        fprintf(stderr, "Faulty humidity level received\n");
        cJSON_Delete(json);
        return;
    }
    if (!cJSON_IsNumber(battery)) {
        fprintf(stderr, "Faulty battery level received\n");
        cJSON_Delete(json);
        return;
    }
    if (!cJSON_IsNumber(timestamp)) {
        fprintf(stderr, "fauly timestamp received\n");
        cJSON_Delete(json);
        return;
    }
    //In theory, no faulty information has been received

    double temperature_value = temperature->valuedouble;
    double humidity_value = humidity->valuedouble;
    double battery_value = battery->valuedouble;
    double timestamp_value = timestamp->valuedouble;

    size_t id_length = strlen(device_id->valuestring);

    if (id_length == 0 || id_length >= DEVICE_ID_SIZE) {
        fprintf(stderr, "Device ID is empty or too long\n");
        cJSON_Delete(json);
        return;
    }

    if (!isfinite(temperature_value) ||
        !isfinite(humidity_value) ||
        !isfinite(battery_value) ||
        !isfinite(timestamp_value)) {
            fprintf(stderr, "Telemtry values must be finite numbers\n");
            cJSON_Delete(json);
            return;
    }

    if (humidity_value < 0.0 || humidity_value > 100.0) {
        fprintf(stderr, "Humidity must be between 0 and 100\n");
        cJSON_Delete(json);
        return;
    }

    if (battery_value <0 || battery_value > 100) {
        fprintf(stderr, "Battery must be between 0 and 100\n");
        cJSON_Delete(json);
        return;
    }
    if (battery_value != (int)battery_value) {
        fprintf(stderr, "Battery must be a whole number\n");
        cJSON_Delete(json);
        return;
    }

    if (timestamp_value < 0.0 ||
        floor(timestamp_value) != timestamp_value) {
            fprintf(stderr, "Invalid timestamp\n");
            cJSON_Delete(json);
            return;
        }
    
    struct Device incoming = {
        .temperature = temperature_value,
        .humidity = humidity_value,
        .battery = (int)battery_value,
        .timestamp = timestamp_value
    };

    strcpy(incoming.id, device_id->valuestring);

    evaluate_warnings(&incoming);
    store_device(&incoming);
    publish_device_alerts(client, &incoming, log_file);

    if (log_file != NULL) {
        int written = fprintf(
            log_file,
            "INFORMATION device=%s temperature=%.1f humidity=%.1f battery=%d timestamp=%.0f\n",
            incoming.id,
            incoming.temperature,
            incoming.humidity,
            incoming.battery,
            incoming.timestamp
        );

        if (written < 0) {
            perror("Could not write information log");
        }
        else if (fflush(log_file) == EOF) {
            perror("Could not flush information log");
        }
    }
    
    cJSON_Delete(json);

}

int main(int argc, char *argv[])
{   

    struct sigaction action = {0};

    action.sa_handler = handle_shutdown;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("Could not register SIGINT handler");
        return EXIT_FAILURE;
    }

    struct Settings settings = extract_arguments(argc, argv);

    FILE *log_file = NULL;

    if (settings.log_file != NULL) {
        log_file = fopen(settings.log_file, "a");

        if (log_file == NULL) {
            perror("Could not open log file");
            return EXIT_FAILURE;
        }
    }

    int result = mosquitto_lib_init();
    if (result != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "%s\n", mosquitto_strerror(result));
        terminate_program(NULL, false, false, EXIT_FAILURE, "MQTT failed to initialize", log_file);
    }

    struct mosquitto *client = mosquitto_new(NULL, true, log_file);

    if(client == NULL) {
        //fprintf(stderr, "MQTT Client failed to be created\n");
        terminate_program(NULL, true, false, EXIT_FAILURE, "MQTT failed to initialize", log_file);
    }
    
    mosquitto_message_callback_set(client, on_message);
    mosquitto_connect_callback_set(client, on_connect);
    mosquitto_disconnect_callback_set(client, on_disconnect);
    mosquitto_subscribe_callback_set(client, on_subscribe);

    result = mosquitto_connect(client, settings.host, settings.port, 60);
    if (result != MOSQ_ERR_SUCCESS) {
        terminate_program(client, true, false, EXIT_FAILURE, "Could not connect to the broker", log_file);
    }

    result = mosquitto_loop_start(client);
    if (result != MOSQ_ERR_SUCCESS) {
        terminate_program(client, true, false, EXIT_FAILURE, "Could not start MQTT network loop", log_file);
    }

    while (!shutdown_requested && !atomic_load(&mqtt_failed)) {
        size_t count = copy_devices(snapshot, MAX_DEVICES);

        display_devices(snapshot, count);

        nanosleep(&refresh_interval, NULL);
    }

    bool failed = atomic_load(&mqtt_failed);

    fprintf(stdout, "\nClosing application.\n");

    terminate_program(client, true, true,
        failed ? EXIT_FAILURE : EXIT_SUCCESS,
        failed ? "Stopping after an MQTT failure" : "Program closed succesfully.\n",
        log_file
        );

    return 0;
}