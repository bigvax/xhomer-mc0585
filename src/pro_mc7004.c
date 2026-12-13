/* Elektronika MC 7004 keyboard for Xhomer (GPL-2.0-only). */
#ifdef PRO
#include "simh/pdp11_defs.h"
#include "pro_mc7004.h"
#include <stdlib.h>
#include <string.h>

#define MC_DOT   0x94
#define MC_COMMA 0x9c
#define MC_SLASH 0xca
/* MC guest positions differ from the LK201 bracket names. */
#define MC_LAT_H 0xf6
#define MC_STAR  0xfa
#define MC_HARD_SIGN 0xfd /* PROST, RUS: hard sign */

int pro_mc7004_rus;
int pro_mc7004_lk_digits;
int pro_mc7004_pc105;
int pro_mc7004_extra;
static int shifts, control, ruslat_down, chord;
static int hard_code, probe_next, probe_held;

char *pro_mc7004_title(const char *base)
{
    const char *suffix = !MC_ACTIVE ? "" : (pro_mc7004_rus ? " [RUS]" : " [LAT]");
    char *label;
    if (!base) base = "XHOMER";
    label = malloc(strlen(base) + strlen(suffix) + 1);
    if (label) {
        strcpy(label, base);
        strcat(label, suffix);
    }
    return label;
}

static void mc_reset(int dev, int port)
{
    shifts = control = ruslat_down = chord = pro_mc7004_rus = 0;
    {
        const char *opt = getenv("MC7004_HARD");
        hard_code = MC_HARD_SIGN;
        probe_next = probe_held = 0;
        if (opt && !strcmp(opt, "probe")) probe_next = 252;
        else if (opt && !strcmp(opt, "tail")) probe_next = 255;
        else if (opt && *opt) {
            char *end;
            long value = strtol(opt, &end, 10);
            if (!*end && value >= 191 && value <= 255) hard_code = (int)value;
        }
    }
    pro_lk201_reset(dev, port);
}

struct sercall pro_mc7004 = {
    pro_lk201_get, pro_lk201_put, pro_lk201_ctrl_get,
    pro_lk201_ctrl_put, mc_reset, pro_lk201_exit
};

/* LK201 ALLUPS releases both logical modifiers. Reassert any still held. */
static void modifiers(int next, int ctrl, void (*emit)(int))
{
    int clear = (shifts && !next) || (control && !ctrl);
    if (clear) emit(PRO_LK201_ALLUPS);
    if (ctrl && (clear || !control)) emit(PRO_LK201_CTRL);
    if (next && (clear || !shifts)) emit(PRO_LK201_SHIFT);
    shifts = next;
    control = ctrl;
}

void pro_mc7004_focus(int left, int right, int ctrl, void (*emit)(int))
{
    probe_held = ruslat_down = chord = 0;
    modifiers((left ? 1 : 0) | (right ? 2 : 0), !!ctrl, emit);
}

/* A complete chord goes through ONE frontend queue, in order. A physical
   Shift release must not be required to finish a synthetic chord. */
static void unshifted(int key, void (*emit)(int))
{
    int saved = shifts;
    modifiers(0, control, emit);
    emit(key);
    modifiers(saved, control, emit);
}

static int latin(int key)
{
    switch (key) {
    case PRO_LK201_A: return PRO_LK201_F;
    case PRO_LK201_B: return PRO_LK201_COMMA;
    case PRO_LK201_C: return PRO_LK201_W;
    case PRO_LK201_D: return PRO_LK201_L;
    case PRO_LK201_E: return PRO_LK201_T;
    case PRO_LK201_F: return PRO_LK201_A;
    case PRO_LK201_G: return PRO_LK201_U;
    case PRO_LK201_H: return MC_LAT_H;
    case PRO_LK201_I: return PRO_LK201_B;
    case PRO_LK201_J: return PRO_LK201_Q;
    case PRO_LK201_K: return PRO_LK201_R;
    case PRO_LK201_L: return PRO_LK201_K;
    case PRO_LK201_M: return PRO_LK201_V;
    case PRO_LK201_N: return PRO_LK201_Y;
    case PRO_LK201_O: return PRO_LK201_J;
    case PRO_LK201_P: return PRO_LK201_G;
    case PRO_LK201_Q: return PRO_LK201_Z;
    case PRO_LK201_R: return PRO_LK201_H;
    case PRO_LK201_S: return PRO_LK201_C;
    case PRO_LK201_T: return PRO_LK201_N;
    case PRO_LK201_U: return PRO_LK201_E;
    case PRO_LK201_V: return PRO_LK201_SEMI;
    case PRO_LK201_W: return PRO_LK201_D;
    case PRO_LK201_X: return PRO_LK201_M;
    case PRO_LK201_Y: return PRO_LK201_S;
    case PRO_LK201_Z: return PRO_LK201_P;
    case PRO_LK201_COMMA:  return MC_COMMA;
    case PRO_LK201_PERIOD: return MC_DOT;
    case PRO_LK201_BACKSL: return PRO_LK201_QUOTE;
    case PRO_LK201_QUOTE:  return PRO_LK201_7;
    case PRO_LK201_SLASH:  return MC_SLASH;
    default: return key;
    }
}

static int digit(int key)
{
    /* Preserve the original 4/5/6 permutation unless explicitly changed. */
    switch (key) {
    case PRO_LK201_0: return 0x92;
    case PRO_LK201_1: return 0x96;
    case PRO_LK201_2: return 0x97;
    case PRO_LK201_3: return 0x98;
    case PRO_LK201_4: return pro_mc7004_lk_digits ? 0x99 : 0x9a;
    case PRO_LK201_5: return pro_mc7004_lk_digits ? 0x9a : 0x9b;
    case PRO_LK201_6: return pro_mc7004_lk_digits ? 0x9b : 0x99;
    case PRO_LK201_7: return 0x9d;
    case PRO_LK201_8: return 0x9e;
    case PRO_LK201_9: return 0x9f;
    default: return PRO_NOCHAR;
    }
}

/* Opt-in diagnostic for a blank editor buffer. Eight labelled pairs per
   tap, no Enter. Use the guest keypad permutation for decimal labels. */
static void probe_row(void (*emit)(int))
{
    static const int keys[] = {PRO_LK201_0, PRO_LK201_1, PRO_LK201_2, PRO_LK201_3,
        PRO_LK201_4, PRO_LK201_5, PRO_LK201_6, PRO_LK201_7, PRO_LK201_8, PRO_LK201_9};
    int i, n, limit = probe_next == 255 ? 3 : 8;
    for (i = 0; i < limit && probe_next >= 191; ++i) {
        n = probe_next--;
        emit(digit(keys[n / 100]));
        emit(digit(keys[n / 10 % 10]));
        emit(digit(keys[n % 10]));
        emit(PRO_LK201_SPACE);
        emit(n);
        emit(PRO_LK201_SHIFT);
        emit(n);
        emit(PRO_LK201_ALLUPS);
        emit(PRO_LK201_SPACE);
        emit(PRO_LK201_SPACE);
    }
    if (limit == 3) probe_next = 255;
    else if (probe_next < 191) probe_next = 252;
}

/* Physical PC position -> PROST key and guest Shift, measured in LAT/RUS.
   -1 keeps the standard path. Restore both host Shift keys and Ctrl. */
static int pc_symbol(int key, void (*emit)(int))
{
    int saved = shifts, out = -1, upper = 0;
    if (shifts) {
        switch (key) {
        case PRO_LK201_1: case PRO_LK201_5: out = key; break;
        case PRO_LK201_2: out = pro_mc7004_rus ? 197 : 237; break;
        case PRO_LK201_3: out = 203; break;
        case PRO_LK201_4: out = pro_mc7004_rus ? 191 : 208; upper = pro_mc7004_rus; break;
        case PRO_LK201_6: out = pro_mc7004_rus ? 250 : 200; upper = pro_mc7004_rus; break;
        case PRO_LK201_7: out = pro_mc7004_rus ? 202 : 219; break;
        case PRO_LK201_8: out = MC_STAR; break;
        case PRO_LK201_9: out = 229; break;
        case PRO_LK201_0: out = 234; break;
        case PRO_LK201_EQUAL: out = 191; break;
        case PRO_LK201_MINUS: out = 241; upper = 1; break;
        case PRO_LK201_BACKSL: out = pro_mc7004_rus ? 202 : 252; upper = pro_mc7004_rus; break;
        }
        if (!pro_mc7004_rus) {
            switch (key) {
            case PRO_LK201_LEFTB: out = 252; upper = 1; break;
            case PRO_LK201_RIGHTB: out = 245; upper = 1; break;
            case PRO_LK201_COMMA: out = 243; break;
            case PRO_LK201_PERIOD: out = 247; break;
            case PRO_LK201_SLASH: out = 202; break;
            case PRO_LK201_SEMI: out = MC_STAR; upper = 1; break;
            case PRO_LK201_TICK: out = 196; upper = 1; break;
            }
        }
    } else {
        if (key == PRO_LK201_MINUS) { out = 249; upper = 1; }
        if (key == PRO_LK201_EQUAL) out = 249;
        if (!pro_mc7004_rus) {
            switch (key) {
            case PRO_LK201_LEFTB: out = 230; break;
            case PRO_LK201_RIGHTB: out = 235; break;
            case PRO_LK201_SEMI: out = 191; upper = 1; break;
            case PRO_LK201_SLASH: out = 202; upper = 1; break;
            case PRO_LK201_TICK: out = 245; break;
            }
        }
    }
    if (out < 0) return 0;
    modifiers(upper ? (saved ? saved : 1) : 0, control, emit);
    emit(out);
    modifiers(saved, control, emit);
    return 1;
}

static void toggle_language(void (*emit)(int))
{
    if (pro_menu_is_open()) return;
    if (probe_next && probe_next <= 252) probe_next = 252;
    pro_mc7004_rus = !pro_mc7004_rus;
    emit(PRO_MC7004_RUSLAT);
}

void pro_mc7004_event(int key, int down, void (*emit)(int))
{
    int bit, number;
    if (key == MC_SHIFT_L || key == MC_SHIFT_R || key == PRO_LK201_CTRL) {
        int both = shifts && control;
        if (key == PRO_LK201_CTRL)
            modifiers(shifts, down, emit);
        else {
            bit = key == MC_SHIFT_L ? 1 : 2;
            modifiers(down ? shifts | bit : shifts & ~bit, control, emit);
        }
        if (pro_mc7004_pc105 && !both && shifts && control)
            chord = 1;
        if (!shifts && !control && chord) {
            chord = 0;
            toggle_language(emit);
        }
        return;
    }
    if (down) chord = 0;
    if (probe_next && key == PRO_LK201_RIGHTB) {
        if (!down) { probe_held = 0; return; }
        if (probe_held) return;
        if (!control && !shifts && !pro_menu_is_open()) {
            probe_held = 1;
            probe_row(emit);
            return;
        }
    }
    if (key == MC_RCTRL) {
        if (down && !ruslat_down) toggle_language(emit);
        ruslat_down = down;
        return;
    }
    if (!down || key == PRO_NOCHAR || (key == PRO_LK201_LOCK && pro_mc7004_pc105)) return;
    /* Only for the extended PROS 2.03 keyboard and screen font. */
    if (pro_mc7004_extra && pro_mc7004_rus && !control) {
        if (key == PRO_LK201_TICK) {
            emit(201); /* yo and uppercase yo */
            return;
        }
        if (shifts && key == PRO_LK201_3) {
            emit(207); /* numero */
            return;
        }
    }
    if (pro_mc7004_rus && key == PRO_LK201_LEFTB) {
        emit(MC_LAT_H); /* Cyrillic Ha */
        return;
    }
    if (pro_mc7004_rus && key == PRO_LK201_RIGHTB) {
        emit(hard_code);
        return;
    }
    if (pro_mc7004_pc105 && pc_symbol(key, emit)) return;
    number = digit(key);
    if (number != PRO_NOCHAR && !shifts)
        emit(number);
    else if (shifts && pro_mc7004_rus && key == PRO_LK201_2)
        unshifted(PRO_LK201_2, emit);
    else if (shifts && pro_mc7004_rus && key == PRO_LK201_7)
        emit(MC_SLASH);
    else if (shifts && pro_mc7004_rus && key == PRO_LK201_BACKSL)
        unshifted(MC_SLASH, emit);
    else if (pro_mc7004_rus && key == PRO_LK201_SLASH)
        unshifted(shifts ? MC_COMMA : MC_DOT, emit);
    else if (!pro_mc7004_rus && key == PRO_LK201_QUOTE && shifts)
        unshifted(PRO_LK201_2, emit);
    else if (pro_mc7004_rus && key == PRO_LK201_TICK)
        emit(PRO_LK201_T); /* No separate Yo in this mapping. */
    else
        emit(pro_mc7004_rus ? key : latin(key));
}
#endif
