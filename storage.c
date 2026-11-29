#include "storage.h"
#include<stddef.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

static pthread_mutex_t storage_mutex = PTHREAD_MUTEX_INITIALIZER;

static struct Device devices[MAX_DEVICES];
static size_t device_count = 0;

void store_device(const struct Device *incoming) {
    pthread_mutex_lock(&storage_mutex);

    size_t index;

    for (index=0; index < device_count; index++) {
        if(strcmp(devices[index].id, incoming->id) == 0) {
            break;
        }
    }

    if (index == device_count) {
        // This is a new device thats not recorded
        if (device_count == MAX_DEVICES) {
            fprintf(stderr, "Device storage is FULL\n");
            pthread_mutex_unlock(&storage_mutex);
            return;
        }

        device_count++;
    }

    devices[index] = *incoming;

    pthread_mutex_unlock(&storage_mutex);
}

size_t copy_devices(struct Device *destination, size_t capacity) {
    pthread_mutex_lock(&storage_mutex);

    size_t count = device_count;

    if (count > capacity) {
        count = capacity;
    }

    for (size_t i = 0; i < count; i++) {
        destination[i] = devices[i];
    }

    pthread_mutex_unlock(&storage_mutex);

    return count;
}