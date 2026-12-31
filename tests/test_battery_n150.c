/* test_battery_n150.c - the battery's state from the Samsung N150's EC bytes,
 * as LAPPROBE read them on the laptop */
#include <stdio.h>
#include <string.h>
#include "battery.h"
#include "machine.h"

static int failures;

static void check(unsigned lo, unsigned hi, unsigned abst, unsigned rsoc, const char *want)
{
    char t[64];
    struct battery b;
    battery_from_ec(lo | hi << 8, abst, rsoc, &b);
    battery_tip(&b, t);
    if (strcmp(t, want)) {
        printf("FAIL %02X %02X %02X %u: \"%s\", not \"%s\"\n", lo, hi, abst, rsoc, t, want);
        failures++;
    }
}

int main(void)
{
    /* read on the laptop: charging, and full */
    check(0x05, 0x00, 0x02, 0x5F, "Battery 95%, charging");
    check(0x05, 0x00, 0x00, 0x64, "Battery 100%, full, on mains power");
    /* from the DSDT: ACEX clear is on the battery, B1EX clear is no battery */
    check(0x01, 0x00, 0x01, 42, "Battery 42%");
    check(0x04, 0x00, 0x00, 0xFF, "No battery, on mains power");
    /* 81h has bits of its own (SWBE, DCBE): they change nothing */
    check(0x05, 0x03, 0x02, 50, "Battery 50%, charging");
    if (!failures)
        printf("battery tests (" MACHINE_NAME "): ok\n");
    return failures != 0;
}
