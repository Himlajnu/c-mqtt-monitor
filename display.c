#include <stdio.h>

#include "display.h"

void display_devices(const struct Device *records, size_t count) {

    printf("\033[2J\033[H");
    
    printf("MQTT IoT Monitor\n");
    printf("Devices: %zu\n\n", count);

    printf("%-20s %12s %12s %10s     %s\n", "Device", "Temperature", "Humidity", "Battery", "Warnings");


    printf("------------------------------------------------------------------------\n");

    for (size_t i = 0; i < count; i++) {
        const struct Device *device = &records[i];

        printf("%-20.20s %10.1f C %10.1f %% %8d %%     ", records[i].id, records[i].temperature, records[i].humidity, records[i].battery);
    
        if (device->high_temperature) {
            printf("HIGH TEMP ");
        }
        if (device->high_humidity) {
            printf("HIGH HUMIDITY ");
        }
        if (device->low_battery) {
            printf("LOW BATTERY ");
        }
        printf("\n");
    }

    if (count == 0) {
        printf("Waiting for devices to start...\n");
    }

    printf("\n Ctrl+C to quit\n");
    fflush(stdout);

}