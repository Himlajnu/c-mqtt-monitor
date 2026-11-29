#ifndef ALERTS_H
#define ALERTS_H

#include <stdio.h>

void evaluate_warnings(struct Device *device);

void publish_device_alerts(struct mosquitto *client, const struct Device *device, FILE *log_file);

#endif