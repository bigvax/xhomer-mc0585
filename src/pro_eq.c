/* pro_eq.c: Event queue

   Copyright (c) 1997-2003, Tarik Isani (xhomer@isani.org)

   This file is part of Xhomer.

   Xhomer is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License version 2 
   as published by the Free Software Foundation.

   Xhomer is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with Xhomer; if not, write to the Free Software
   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#ifdef PRO
#include "simh/pdp11_defs.h"
#include <errno.h>
#include <time.h>
#include <string.h>

/* Instructions per millisecond. Zero preserves the original unlimited mode. */
static const int limits[] = {100, 200, 300, 400, 500, 1000, 2000, 4000, 8000, 16000, 32000, 0};
#define SPEED_MAX ((int)(sizeof limits / sizeof limits[0]) - 1)
static int speed_index = SPEED_MAX;
int pro_speed_kips;
static long long deadline;

static void select_speed(int index)
{
    speed_index = index;
    pro_speed_kips = limits[index];
    deadline = 0;
}

int pro_speed_set(const char *value)
{
    static const char *const names[] = {"0.1", "0.2", "0.3", "0.4", "0.5", "1", "2", "4", "8", "16", "32", "max"};
    int i;
    if (value[0] == '.' && value[1] >= '1' && value[1] <= '5' && !value[2]) {
        select_speed(value[1] - '1');
        return 1;
    }
    for (i = 0; i <= SPEED_MAX; ++i)
        if (!strcmp(value, names[i])) {
            select_speed(i);
            return 1;
        }
    return 0;
}

void pro_speed_step(int direction)
{
    int next = speed_index + direction;
    if (next >= 0 && next <= SPEED_MAX)
        select_speed(next);
}

/* Absolute deadlines avoid cumulative sleep drift. Never repay a long
   host pause or a visit to the emulator menu with a burst of execution. */
void pro_speed_wait(void)
{
#ifdef HAS_WIN32
    extern void win_pace(long long *next, int kips);
    win_pace(&deadline, pro_speed_kips);
#else
    struct timespec ts;
    long long now;
    if (!pro_speed_kips || clock_gettime(CLOCK_MONOTONIC, &ts))
        return;
    now = ts.tv_sec * 1000000000LL + ts.tv_nsec;
    if (!deadline || now - deadline > 10000000LL) {
        deadline = now;
        return;
    }
    deadline += PRO_SPEED_BATCH * 1000000LL / pro_speed_kips;
    if (deadline <= now) return;
    ts.tv_sec = deadline / 1000000000LL;
    ts.tv_nsec = deadline % 1000000000LL;
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == EINTR)
        continue;
#endif
}

unsigned char PRO_EQ[PRO_EQ_SIZE];

int	pro_eq_ptr;	/* pointer to current location in event queue */

void (*pro_event[PRO_EQ_NUM_EVENTS+1])(void) =
	{
	  NULL,
	  &pro_clk_eq,
	  &pro_clk_uf_eq,
	  &pro_vid_eq,
	  &pro_vid_cmd_eq,
	  &pro_2661kb_eq,
	  &pro_2661kb_poll_eq,
	  &pro_2661ptr_eq,
	  &pro_2661ptr_poll_eq,
	  &pro_com_eq,
	  &pro_com_poll_eq,
	  &pro_rd_eq
	};


/* Schedule event */

void pro_eq_sched (int eventnum, int interval)
{
int	i, j;

	/* Check for collision with other pending events */

	/* XXX This assumes at most one event of each type
	   can exist in the queue at a time */

	for(i=0; i<PRO_EQ_NUM_EVENTS; i++)
	{
	  j = (pro_eq_ptr + interval + i) & PRO_EQ_MASK;

	  /* Check if queue entry is empty */

	  if (PRO_EQ[j] == 0)
	  {
	    PRO_EQ[j] = eventnum;
	    break;
	  }
	}
}


/* Reset */

void pro_eq_reset ()
{
	/* Initialize event queue */

	memset(&PRO_EQ, 0, sizeof(PRO_EQ));

	pro_eq_ptr = 0;
	deadline = 0;
}

#endif
