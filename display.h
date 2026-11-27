#ifndef DISPLAY_H
#define DISPLAY_H

#include <stddef.h>

#include "storage.h"

/**
 * @brief Redraws the terminal with updated, supplied device readings.
 * @param records Array containing device records.
 * @param count Number of records in the array.
 */
void display_devices(const struct Device *records, size_t count);


#endif