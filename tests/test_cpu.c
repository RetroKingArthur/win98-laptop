/* test_cpu.c - host tests for cpulogic.c */
#include <stdio.h>
#include "cpulogic.h"

static int fails;
#define CHECK(c, what) do { if (!(c)) { printf("FAIL %s\n", what); fails++; } } while (0)

int main(void)
{
    struct speeds s;
    struct autostate a = { 1, 0 };
    int i, changed;

    /* Atom N280: 10 x 166 MHz high, 6 x 166 MHz low (example VIDs) */
    cpu_speeds(0x06200A2Eul, 1663000, &s);
    CHECK(s.hfm == 0x0A2E && s.lfm == 0x0620, "pairs");
    CHECK(s.hi_ratio == 10 && s.lo_ratio == 6, "ratios");
    CHECK(s.bus_khz == 166300 && s.ok, "plausible");
    cpu_speeds(0x0A200A2Eul, 1663000, &s);
    CHECK(!s.ok, "low ratio not below high");
    cpu_speeds(0x06200A2Eul, 600000, &s);
    CHECK(!s.ok, "bus too slow");
    cpu_speeds(0x06300A2Eul, 1663000, &s);
    CHECK(!s.ok, "low VID above high VID");
    cpu_speeds(0, 1663000, &s);
    CHECK(!s.ok, "nothing reported");

    /* the speeds of the Samsung N150's Atom N450, as it reports them */
    cpu_speeds(0x06130A24ul, 1659163, &s);
    CHECK(s.ok && s.lo_ratio == 6 && s.hi_ratio == 10, "N450");
    CHECK(cpu_ghz100(&s, 6) == 100 && cpu_ghz100(&s, 7) == 116 && cpu_ghz100(&s, 8) == 133 &&
          cpu_ghz100(&s, 9) == 150 && cpu_ghz100(&s, 10) == 166, "the five speeds' names");
    CHECK(cpu_mode(&s, MODE_AUTO, 1) == MODE_AUTO && cpu_mode(&s, MODE_LOW, 0) == MODE_LOW &&
          cpu_mode(&s, MODE_HIGH, 0) == MODE_HIGH, "settings of earlier builds");
    CHECK(cpu_mode(&s, 8, 1) == 8 && cpu_mode(&s, 8, 0) == MODE_AUTO, "in between only with steps");
    CHECK(cpu_mode(&s, 6, 1) == MODE_LOW && cpu_mode(&s, 10, 1) == MODE_HIGH, "the ends by ratio");
    CHECK(cpu_mode(&s, 3, 1) == MODE_AUTO && cpu_mode(&s, 5, 1) == MODE_AUTO &&
          cpu_mode(&s, 11, 1) == MODE_AUTO && cpu_mode(&s, -1, 1) == MODE_AUTO, "nothing outside, no overclock");
    CHECK(cpu_want(&s, MODE_AUTO, 0) == 0x0613 && cpu_want(&s, MODE_AUTO, 1) == 0x0A24, "Auto");
    CHECK(cpu_want(&s, MODE_LOW, 1) == 0x0613 && cpu_want(&s, MODE_HIGH, 0) == 0x0A24, "the ends");
    CHECK(cpu_want(&s, 7, 0) == 0x0724 && cpu_want(&s, 9, 1) == 0x0924, "in between: the high voltage");
    s.bus_khz = 133333;
    CHECK(cpu_ghz100(&s, 10) == 133, "another bus");

    CHECK(cpu_cur_ratio(0x0A2E) == 10, "current ratio");
    CHECK(cpu_temp(0x88250000ul) == 90 - 0x25, "temperature");
    CHECK(cpu_temp(0x00250000ul) == -1, "temperature not valid");

    CHECK(cpu_busy(1000, 0, 0, 900) == 100, "busy from halted");
    CHECK(cpu_busy(1000, 0, 0, 1200) == 0, "halted longer than the interval");
    CHECK(cpu_busy(1000, 250, 1, 0) == 250, "busy from MPERF");
    CHECK(cpu_busy(0, 0, 0, 0) == 0, "empty interval");

    /* Auto: high -> low after 3 quiet seconds, straight back up when busy */
    for (i = 0, changed = 0; i < 2; i++)
        changed |= cpu_auto_step(&a, 100);
    CHECK(!changed && a.high, "2 quiet seconds: still high");
    CHECK(cpu_auto_step(&a, 100) && !a.high, "3rd quiet second: low");
    CHECK(!cpu_auto_step(&a, 400) && !a.high, "middle load: stays");
    CHECK(cpu_auto_step(&a, 800) && a.high, "busy: high at once");
    cpu_auto_step(&a, 100);
    cpu_auto_step(&a, 100);
    cpu_auto_step(&a, 400);                 /* interrupts the quiet run */
    cpu_auto_step(&a, 100);
    CHECK(a.high, "quiet run restarted by a busier second");

    printf(fails ? "CPU TESTS FAILED (%d)\n" : "cpu tests: ok\n", fails);
    return fails != 0;
}
