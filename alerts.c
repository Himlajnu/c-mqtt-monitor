#include <stdio.h>
#include <string.h>
#include <cjson/cJSON.h>
#include <mosquitto.h>

#include "storage.h"
#include "alerts.h"


static void publish_alert(struct mosquitto *client, const struct Device *device, const char *type, double value, FILE *log_file) {

    char topic[DEVICE_ID_SIZE + 32];

    int length = snprintf(topic, sizeof topic, "iot/devices/%s/alert", device->id);

    if (length < 0 || (size_t)length >= sizeof topic) {
        fprintf(stderr, "Could not build alert topic\n");
        return;
    }

    cJSON *json = cJSON_CreateObject();

    if (json == NULL) {
        fprintf(stderr, "Could not allocate alert JSON\n");
        return;
    }

    if (cJSON_AddStringToObject(json, "device_id", device->id) == NULL ||
        cJSON_AddStringToObject(json, "alert", type) == NULL ||
        cJSON_AddNumberToObject(json, "value", value) == NULL ||
        cJSON_AddNumberToObject(json, "timestamp", device->timestamp) == NULL) {

            fprintf(stderr, "Could not build alert JSON\n");
            cJSON_Delete(json);
            return;
    }

    char *payload = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);

    if (payload == NULL) {
        fprintf(stderr, "Could not serialize alert JSON\n");
        return;
    }

    int result = mosquitto_publish(client, NULL, topic, (int)strlen(payload), payload, 0, false);

    if (result != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "Could not publish alert: %s\n", mosquitto_strerror(result));
    }

    //log file information
    if (log_file != NULL) {
        if (fprintf(log_file, "ALERT topic = %s payload=%s result=%d\n", topic, payload, result) < 0) {
            perror("Could not write alert log");
        }
        else if (fflush(log_file) == EOF) {
            perror("Could not flush alert log");
        }
    }

    cJSON_free(payload);
}

void evaluate_warnings(struct Device *device) {
    device->high_temperature = device->temperature > 30.0;
    device->high_humidity = device->humidity > 80.0;
    device->low_battery = device->battery < 20;
}

void publish_device_alerts(struct mosquitto *client, const struct Device *device, FILE *log_file) {

    if (device->high_temperature) {
        publish_alert(client, device, "HIGH_TEMPERATURE", device->temperature, log_file);
    }

    if (device->high_humidity) {
        publish_alert(client, device, "HIGH_HUMIDITY", device->humidity, log_file);
    }
    
    if (device->low_battery) {
        publish_alert(client, device, "LOW_BATTERY", device->battery, log_file);
    }

}