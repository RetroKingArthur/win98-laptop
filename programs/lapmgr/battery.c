/* battery.c - see battery.h */
#include "battery.h"
#include "machine.h"

void battery_from_ec(unsigned batd, unsigned abst, unsigned rsoc, struct battery *b)
{
    b->known = 1;
    b->present = (batd & MACHINE_BATD_PRESENT) != 0;
    b->ac = (batd & MACHINE_BATD_AC) != 0;
    b->percent = b->present ? (rsoc > 100 ? 100 : (int)rsoc) : 0;
    /* as the DSDT's UPBS: "being charged" counts until the battery is full */
    b->charging = b->present && b->ac && (abst & MACHINE_ABST_CHARGING) && b->percent < 100;
}

void battery_from_windows(unsigned ac_line, unsigned flag, unsigned percent, struct battery *b)
{
    b->known = 0;
    if (percent > 100 && !(flag & 0x80))    /* 255: unknown; flag 80h: no battery */
        return;
    if (flag == 255 || ac_line > 1)
        return;
    b->known = 1;
    b->present = !(flag & 0x80);
    b->ac = ac_line == 1;
    b->percent = b->present ? (int)percent : 0;
    b->charging = b->present && (flag & 0x08) != 0;
}

static char *put(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = 0;
    return p;
}

static char *put_n(char *p, int n)
{
    if (n >= 100)
        *p++ = (char)('0' + n / 100);
    if (n >= 10)
        *p++ = (char)('0' + n / 10 % 10);
    *p++ = (char)('0' + n % 10);
    *p = 0;
    return p;
}

void battery_tip(const struct battery *b, char *out)
{
    char *p = out;
    if (!b->known) {
        put(p, "Battery: not known");
        return;
    }
    if (!b->present) {
        put(p, b->ac ? "No battery, on mains power" : "No battery");
        return;
    }
    p = put(p, "Battery ");
    p = put_n(p, b->percent);
    p = put(p, "%");
    if (b->charging)
        put(p, ", charging");
    else if (b->ac)
        put(p, b->percent >= 100 ? ", full, on mains power" : ", on mains power");
}

int battery_warning(const struct battery *b, int *warned)
{
    if (!b->known || !b->present || b->ac || b->percent > 15) {
        *warned = 0;
        return 0;
    }
    if (b->percent <= 5 && *warned != 5) {
        *warned = 5;
        return 5;
    }
    if (b->percent <= 10 && *warned == 0) {
        *warned = 10;
        return 10;
    }
    return 0;
}

#if MACHINE_BAT_DETAILS
#define UNKNOWN 0xFFFFu

static char *put_u(char *p, unsigned long n)
{
    char d[12];
    int i = 0;
    do
        d[i++] = (char)('0' + n % 10);
    while (n /= 10);
    while (i)
        *p++ = d[--i];
    *p = 0;
    return p;
}

static char *put_time(char *p, unsigned long minutes)
{
    if (minutes >= 60) {
        p = put_u(p, minutes / 60);
        p = put(p, " h ");
    }
    p = put_u(p, minutes % 60);
    return put(p, " min");
}

void battery_details(const struct battery *b, const struct battery_words *w, char *out)
{
    char *p = out, tip[64];
    unsigned ma = w->current >= 0x8000u ? 0x10000u - w->current : w->current;
    int left = w->left != UNKNOWN, full = w->full != UNKNOWN && w->full;

    battery_tip(b, tip);
    if (!b->known || !b->present) {
        put(p, tip);
        return;
    }
    p = put(p, "Battery:\t\t");
    p = put(p, tip + sizeof("Battery ") - 1);   /* "76%, charging": every line is a name and a value */
    /* the current swings from moment to moment: a rough time, and none from a trickle */
    if (w->current != UNKNOWN && ma >= 20) {
        if (b->charging && left && full && w->full > w->left) {
            p = put(p, "\r\nFull in:\t\tabout ");
            p = put_time(p, (unsigned long)(w->full - w->left) * 60 / ma);
        } else if (!b->ac && left) {
            p = put(p, "\r\nTime left:\t\tabout ");
            p = put_time(p, (unsigned long)w->left * 60 / ma);
        }
    }
    if (left && full) {
        p = put(p, "\r\nCharge:\t\t");
        p = put_u(p, w->left);
        p = put(p, " of ");
        p = put_u(p, w->full);
        p = put(p, " mAh");
    }
    if (full && w->design != UNKNOWN && w->design) {
        p = put(p, "\r\nCondition:\t\t");
        p = put_u(p, (unsigned long)w->full * 100 / w->design);
        p = put(p, "% of ");
        p = put_u(p, w->design);
        p = put(p, " mAh when new");
    }
    if (w->current != UNKNOWN) {
        p = put(p, b->charging ? "\r\nCharging at:\t" : b->ac ? "\r\nCurrent:\t\t" : "\r\nUsing:\t\t");
        p = put_u(p, ma);
        p = put(p, " mA");
    }
    if (w->mv != UNKNOWN) {
        p = put(p, "\r\nVoltage:\t\t");
        p = put_u(p, w->mv / 1000);
        p = put(p, ".");
        *p++ = (char)('0' + w->mv / 100 % 10);
        *p++ = (char)('0' + w->mv / 10 % 10);
        put(p, " V");
    }
}
#endif
