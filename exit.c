#include <stdlib.h>
#include <stdbool.h>
#include <mosquitto.h>
#include <stdio.h>

#include "exit.h"

void terminate_program(struct mosquitto *client, bool library_initialized, bool network_loop_started, int status, const char *message, FILE *log_file) {


    if (message != NULL) {
        fprintf(stderr, "%s\n", message);
    }

    if (client != NULL) {
        mosquitto_disconnect(client);
        if (network_loop_started) {
            mosquitto_loop_stop(client, false);
        }
        mosquitto_destroy(client);
    }

    if (library_initialized == true) {
        mosquitto_lib_cleanup();
    }

    if (log_file != NULL) {
        if (fclose(log_file) == EOF) {
            perror("Could not close log file");
        }
    }

    exit(status);
}