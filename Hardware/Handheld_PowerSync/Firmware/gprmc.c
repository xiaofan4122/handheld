// SPDX-License-Identifier: GPL-3.0-only
#include "gprmc.h"

static char *append(char *out, const char *text)
{
    while (*text)
        *out++ = *text++;
    return out;
}

static char *append_decimal_pair(char *out, uint8_t number)
{
    *out++ = '0' + number / 10;
    *out++ = '0' + number % 10;
    return out;
}

void gprmc_format(char sentence[GPRMC_BUFFER_SIZE], const GprmcTime *time)
{
    // The position and motion fields intentionally match the upstream test data.
    static const char prefix[] = "$GPRMC,";
    static const char position[] = ".00,A,2237.496474,N,11356.089515,E,0.0,225.5,";
    static const char suffix[] = ",2.3,W,A";
    static const char hex[] = "0123456789ABCDEF";
    _Static_assert(sizeof(prefix) + sizeof(position) + sizeof(suffix) - 3 +
                   12 + sizeof("*00\r\n") <= GPRMC_BUFFER_SIZE, "GPRMC buffer");

    char *out = append(sentence, prefix);
    out = append_decimal_pair(out, time->hour);
    out = append_decimal_pair(out, time->minute);
    out = append_decimal_pair(out, time->second);
    out = append(out, position);
    out = append_decimal_pair(out, time->day);
    out = append_decimal_pair(out, time->month);
    out = append_decimal_pair(out, time->year);
    out = append(out, suffix);

    uint8_t checksum = 0;
    for (const char *byte = sentence + 1; byte != out; ++byte)
        checksum ^= (uint8_t)*byte;

    *out++ = '*';
    *out++ = hex[checksum >> 4];
    *out++ = hex[checksum & 0xF];
    *out++ = '\r';
    *out++ = '\n';
    *out = '\0';
}

void gprmc_advance_one_second(GprmcTime *time)
{
    static const uint8_t days_per_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (++time->second < 60)
        return;
    time->second = 0;
    if (++time->minute < 60)
        return;
    time->minute = 0;
    if (++time->hour < 24)
        return;
    time->hour = 0;

    // Two-digit years represent the 2000–2099 epoch in this firmware.
    uint8_t month_days = days_per_month[time->month - 1];
    if (time->month == 2 && time->year % 4 == 0)
        ++month_days;
    if (++time->day <= month_days)
        return;
    time->day = 1;
    if (++time->month <= 12)
        return;
    time->month = 1;
    time->year = (time->year + 1) % 100;
}
