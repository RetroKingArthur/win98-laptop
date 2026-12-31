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

static void details(unsigned lo, unsigned abst, unsigned rsoc, struct battery_words w, const char *want)
{
    char t[BATTERY_DETAILS_MAX];
    struct battery b;
    battery_from_ec(lo, abst, rsoc, &b);
    battery_details(&b, &w, t);
    if (strcmp(t, want)) {
        printf("FAIL details:\n%s\nnot:\n%s\n", t, want);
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

    /* { left, full, design, current, mV }: read on the laptop, charging and full */
    details(0x05, 2, 95, (struct battery_words){ 0x0AC3, 0x0B54, 0x1130, 0x0185, 0x3119 },
            "Battery:\t\t95%, charging\r\nFull in:\t\tabout 22 min\r\nCharge:\t\t2755 of 2900 mAh\r\n"
            "Condition:\t\t65% of 4400 mAh when new\r\nCharging at:\t389 mA\r\nVoltage:\t\t12.56 V");
    details(0x05, 0, 100, (struct battery_words){ 0x0B54, 0x0B54, 0x1130, 0, 0x30B8 },
            "Battery:\t\t100%, full, on mains power\r\nCharge:\t\t2900 of 2900 mAh\r\n"
            "Condition:\t\t65% of 4400 mAh when new\r\nCurrent:\t\t0 mA\r\nVoltage:\t\t12.47 V");
    /* discharging: the current is negative (-1000) */
    details(0x01, 1, 50, (struct battery_words){ 1450, 2900, 4400, 0xFC18, 11005 },
            "Battery:\t\t50%\r\nTime left:\t\tabout 1 h 27 min\r\nCharge:\t\t1450 of 2900 mAh\r\n"
            "Condition:\t\t65% of 4400 mAh when new\r\nUsing:\t\t1000 mA\r\nVoltage:\t\t11.00 V");
    /* nothing known but the percentage; no battery */
    details(0x01, 1, 50, (struct battery_words){ 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF }, "Battery:\t\t50%");
    details(0x04, 0, 0xFF, (struct battery_words){ 0, 0, 0, 0, 0 }, "No battery, on mains power");
    if (!failures)
        printf("battery tests (" MACHINE_NAME "): ok\n");
    return failures != 0;
}
