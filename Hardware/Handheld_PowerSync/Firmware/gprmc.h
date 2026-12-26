// SPDX-License-Identifier: GPL-3.0-only
#ifndef POWERSYNC_GPRMC_H
#define POWERSYNC_GPRMC_H

#include <stdint.h>

enum { GPRMC_BUFFER_SIZE = 83 };

typedef struct {
    uint8_t year, month, day, hour, minute, second;
} GprmcTime;

void gprmc_format(char sentence[GPRMC_BUFFER_SIZE], const GprmcTime *time);
void gprmc_advance_one_second(GprmcTime *time);

#endif
