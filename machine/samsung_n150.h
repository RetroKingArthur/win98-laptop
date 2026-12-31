/* samsung_n150.h - the Samsung N150 (Atom N450, Intel NM10, PCI subsystem
 * 144D:C072): what the drivers and programs here know about this laptop
 * model. From its DSDT (the embedded controller H_EC and its battery BAT1)
 * and LAPPROBE's reading of the controller.
 *
 * The battery and the processor's speeds so far. The BIOS handles the Fn keys through the same
 * embedded controller, and an early LAPPROBE that polled it from Windows
 * froze this laptop when an Fn key was pressed: so nothing is written to
 * it, its events are left to the BIOS, and it is read rarely.
 *
 * Constants only, so that the VxDs can use it too. machine.h says what a
 * machine file has to define. */
#ifndef SAMSUNG_N150_H
#define SAMSUNG_N150_H

#define MACHINE_NAME            "Samsung N150"

#define MACHINE_FNKEYS          0       /* the Fn keys and the backlight: not worked out */
#define MACHINE_EC_SHARED       1       /* the BIOS talks to the EC while Windows runs */
#define MACHINE_CPU_STEPS       1       /* measured: ratios 6 to 10, each at its speed */
#define MACHINE_BAT_EVERY       30      /* seconds between two looks at the battery */
#define MACHINE_BAT_DETAILS     1

/* ---- battery (H_EC fields, as the DSDT's BAT1._BST reads them) */
#define MACHINE_EC_BATD_LO      0x80    /* bit 0 B1EX: a battery is in; bit 2 ACEX: mains power */
#define MACHINE_EC_BATD_HI      0x81    /* nothing used from it */
#define MACHINE_EC_ABST         0x84    /* B1ST: 0 idle or full, 2 being charged */
#define MACHINE_EC_RSOC         0xA1    /* B1RP, big-endian at A0h: its low byte, the charge in percent */
#define MACHINE_BATD_PRESENT    0x0001
#define MACHINE_BATD_AC         0x0004
#define MACHINE_ABST_CHARGING   0x02
/* the details: 16-bit words, high byte first (BAT1._BST and _BIF swap them), FFFFh unknown */
#define MACHINE_EC_BAT_LEFT     0xA2    /* B1RA: what is left, mAh */
#define MACHINE_EC_BAT_CURRENT  0xA4    /* B1PR: the current, mA; negative while discharging */
#define MACHINE_EC_BAT_VOLTAGE  0xA6    /* B1VO: mV */
#define MACHINE_EC_BAT_DESIGN   0xB0    /* B1DA: the capacity when new, mAh */
#define MACHINE_EC_BAT_FULL     0xB2    /* B1DF: the capacity at the last full charge, mAh */

#endif
