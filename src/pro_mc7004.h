/* Elektronika MC 7004. Input is a physical PC position in LK201 notation.
   Host-only keys are outside the byte range and never reach the guest. */
#ifndef PRO_MC7004_H
#define PRO_MC7004_H
#include "pro_lk201.h"

#define PRO_MC7004_RUSLAT  0xb2
#define MC_SHIFT_L  257
#define MC_SHIFT_R  258
#define MC_RCTRL    259
#define MC_MAP      260

#define MC_ACTIVE (pro_kb_orig == &pro_mc7004)
extern int pro_mc7004_rus;
extern int pro_mc7004_lk_digits;
extern int pro_mc7004_pc105;
extern int pro_mc7004_extra;
char *pro_mc7004_title(const char *base);
void pro_mc7004_event(int key, int down, void (*emit)(int));
void pro_mc7004_focus(int left, int right, int ctrl, void (*emit)(int));
int pro_menu_is_open(void);
#endif
