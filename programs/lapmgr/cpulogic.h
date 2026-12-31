/* cpulogic.h - LAPMGR's decisions, without Windows (host-tested) */
#ifndef CPULOGIC_H
#define CPULOGIC_H

/* IA32_PERF_STATUS upper half: the high (bits 44:32) and low (60:48)
 * frequency mode pairs, each (ratio << 8) | VID as IA32_PERF_CTL takes it */
struct speeds {
    unsigned hfm, lfm;          /* PERF_CTL values */
    unsigned hi_ratio, lo_ratio;
    unsigned bus_khz;           /* measured TSC rate / high ratio */
    int ok;                     /* the pairs make sense: speed control allowed */
};

/* tsc_khz: measured TSC rate (the Atom's TSC runs at the high ratio) */
void cpu_speeds(unsigned long perf_status_hi, unsigned long tsc_khz, struct speeds *s);

/* the speed setting, as saved in the registry ("Mode"): one of these, or a
 * ratio between the low and the high one. (Build 2 had modes 3-5; no ratio
 * of an Atom N2xx / N4xx is that low, so they become Auto.) */
#define MODE_AUTO       0
#define MODE_LOW        1
#define MODE_HIGH       2

/* the setting as this processor can have it: a ratio in between needs
 * `steps` (this laptop and its driver do them); anything else becomes Auto,
 * the lowest and highest ratio MODE_LOW and MODE_HIGH */
int cpu_mode(const struct speeds *s, int mode, int steps);

/* the PERF_CTL value for a setting cpu_mode() returned; auto_high: Auto
 * wants full speed now. In between: the high speed's voltage. */
unsigned cpu_want(const struct speeds *s, int mode, int auto_high);

/* GHz x 100 of a ratio, as the processor's maker counts it: a bus measured
 * within 2 % of 166.67 MHz is that */
unsigned cpu_ghz100(const struct speeds *s, unsigned ratio);

/* ratio of the current PERF_STATUS (bits 12:8) */
unsigned cpu_cur_ratio(unsigned long perf_status_lo);

/* degrees C from IA32_THERM_STATUS, or -1 when not valid (TjMax 90 C, Atom N2xx) */
int cpu_temp(unsigned long therm_status);

/* busy per mille over an interval: from MPERF when the processor has it,
 * otherwise from the time W98CPU kept it halted */
unsigned cpu_busy(unsigned long d_tsc_kc, unsigned long d_mperf_kc, int have_mperf,
                  unsigned long d_halted_kc);

/* Auto mode: full speed as soon as the processor is busy, back to the low
 * speed once it has been mostly idle for a few seconds */
#define AUTO_UP_PM      600     /* busy >= 60 %: high */
#define AUTO_DOWN_PM    250     /* busy <= 25 % ... */
#define AUTO_DOWN_SECS  3       /* ... for 3 s in a row: low */
struct autostate {
    int high;
    int quiet_secs;
};
/* one call per second; returns 1 when `high` changed */
int cpu_auto_step(struct autostate *a, unsigned busy_pm);

#endif
