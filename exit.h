#ifndef EXIT_H
#define EXIT_H

#include <stdbool.h>
#include <mosquitto.h>

/** 
 * @brief Cleans up MQTT resources and terminates the program with an optional message output
 * @param client MQTT client to destroy, or NULL if none was created.
 * @param library_initialized true if mosquitto_lib_init() succeeded.
 * @param network_loop_started true if mosquitto_loop_start() succeeded.
 * @param status Exit status, such as EXIT_SUCCESS or EXIT_FAILURE.
 * @param message Message printed to stderr, or NULL for no message.
 * 
 * @note This function does not return.
*/
void terminate_program(struct mosquitto *client, bool library_initialized, bool network_loop_started, int status, const char *message, FILE *log_file);


#endif