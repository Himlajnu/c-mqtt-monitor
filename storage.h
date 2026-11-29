#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include <stdbool.h>

#define MAX_DEVICES 100
#define DEVICE_ID_SIZE 64

struct Device {
    char id[DEVICE_ID_SIZE];
    double temperature;
    double humidity;
    int battery;
    double timestamp;

    bool high_temperature;
    bool high_humidity;
    bool low_battery;
};


void store_device(const struct Device *incoming);

size_t copy_devices(struct Device *destination, size_t capacity);

#endif