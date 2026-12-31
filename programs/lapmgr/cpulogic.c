/* cpulogic.c - LAPMGR's decisions, without Windows (host-tested) */
#include "cpulogic.h"

void cpu_speeds(unsigned long hi, unsigned long tsc_khz, struct speeds *s)
{
    unsigned hvid, lvid;
    s->hfm = (unsigned)(hi & 0x1F3F);
    s->lfm = (unsigned)((hi >> 16) & 0x1F3F);
    s->hi_ratio = s->hfm >> 8;
    s->lo_ratio = s->lfm >> 8;
    hvid = s->hfm & 0x3F;
    lvid = s->lfm & 0x3F;
    s->bus_khz = s->hi_ratio ? (unsigned)(tsc_khz / s->hi_ratio) : 0;
    /* believe the decoding only if it explains the measured clock: a front
     * side bus of 100-270 MHz, a lower ratio below the higher one, a lower
     * voltage code no higher than the high one */
    s->ok = s->hi_ratio >= 4 && s->hi_ratio <= 31 &&
            s->lo_ratio >= 4 && s->lo_ratio < s->hi_ratio &&
            hvid && lvid && lvid <= hvid &&
            s->bus_khz >= 100000 && s->bus_khz <= 270000;
}

int cpu_mode(const struct speeds *s, int mode, int steps)
{
    if (mode == MODE_LOW || mode == MODE_HIGH)
        return mode;
    if (mode <= MODE_HIGH || !s->ok)
        return MODE_AUTO;
    if ((unsigned)mode == s->lo_ratio)
        return MODE_LOW;
    if ((unsigned)mode == s->hi_ratio)
        return MODE_HIGH;
    return steps && (unsigned)mode > s->lo_ratio && (unsigned)mode < s->hi_ratio ? mode : MODE_AUTO;
}

unsigned cpu_want(const struct speeds *s, int mode, int auto_high)
{
    if (mode == MODE_AUTO)
        return auto_high ? s->hfm : s->lfm;
    if (mode == MODE_LOW)
        return s->lfm;
    if (mode == MODE_HIGH)
        return s->hfm;
    return (unsigned)mode << 8 | (s->hfm & 0x3F);
}

unsigned cpu_ghz100(const struct speeds *s, unsigned ratio)
{
    if (s->bus_khz >= 163334 && s->bus_khz <= 170000)
        return ratio * 100 / 6;
    return (unsigned)((unsigned long)ratio * s->bus_khz / 10000);
}

unsigned cpu_cur_ratio(unsigned long lo)
{
    return (unsigned)((lo >> 8) & 0x1F);
}

int cpu_temp(unsigned long t)
{
    if (!(t & 0x80000000ul))
        return -1;
    return 90 - (int)((t >> 16) & 0x7F);
}

unsigned cpu_busy(unsigned long d_tsc_kc, unsigned long d_mperf_kc, int have_mperf,
                  unsigned long d_halted_kc)
{
    unsigned long long pm;
    if (!d_tsc_kc)
        return 0;
    if (have_mperf)
        pm = (unsigned long long)d_mperf_kc * 1000 / d_tsc_kc;
    else
        pm = d_halted_kc >= d_tsc_kc ? 0 : 1000 - (unsigned long long)d_halted_kc * 1000 / d_tsc_kc;
    return pm > 1000 ? 1000 : (unsigned)pm;
}

int cpu_auto_step(struct autostate *a, unsigned busy_pm)
{
    if (busy_pm >= AUTO_UP_PM) {
        a->quiet_secs = 0;
        if (!a->high) {
            a->high = 1;
            return 1;
        }
        return 0;
    }
    if (busy_pm <= AUTO_DOWN_PM) {
        if (a->high && ++a->quiet_secs >= AUTO_DOWN_SECS) {
            a->high = 0;
            a->quiet_secs = 0;
            return 1;
        }
        return 0;
    }
    a->quiet_secs = 0;
    return 0;
}
