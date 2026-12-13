/* pro_menu.c: Menu subsystem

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


/* TBD:
*/

#ifdef PRO
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "simh/pdp11_defs.h"
#include "pro_lk201.h"
#include "pro_mc7004.h"
#include "pro_menu_ru.h"

#define MENU_X		24			/* x position of top of menu */
#define MENU_Y		2			/* y position of top of menu */

#define MENU_BW		4			/* width of menu border */
#define MENU_AW		30			/* active width of menu */
#define MENU_W		2*MENU_BW+MENU_AW	/* width of menu */

#define MENU_BH		2			/* height of menu border */
#define MENU_AH		MENU_TOP_NUM		/* active height of menu */
#define MENU_H		2*MENU_BH+2+MENU_AH	/* height of menu */

#define MENU_PX		(MENU_X+1)
#define MENU_PY		(MENU_Y+MENU_BH+2+pro_menu_pos)

#define MENU_TOP_NUM	14			/* number of top level menu items */
#define MENU_SERIAL_NUM	9			/* number of serial menu items */
#define MENU_ABOUT_NUM	14			/* number of about menu items */

#define MENU_TOP	0
#define MENU_SERIAL	1
#define MENU_FILE	2
#define MENU_ABOUT	3
#define MENU_MC7004	4

#define MENU_TOP_RETURN	0
#define MENU_TOP_SCREEN	1
#define MENU_TOP_RX0	2
#define MENU_TOP_RX1	3
#define MENU_TOP_RD0	4
#define MENU_TOP_COM	5
#define MENU_TOP_PTR	6
#define MENU_TOP_KB	7
#define MENU_TOP_MC7004	8
#define MENU_TOP_SPEED	9
#define MENU_TOP_REST	10
#define MENU_TOP_RESET	11
#define MENU_TOP_ABOUT	12
#define MENU_TOP_SHUT	13

#define MENU_MAXENTRIES	1024		/* maximum number of menu entries */
#define MENU_MAXFILELEN	255		/* maximum filename length */

LOCAL int	pro_menu_last_char;	/* tracks last char, for auto-repeat */
LOCAL int	pro_menu_key_ctrl;	/* tracks whether ctrl key is depressed */
LOCAL int	pro_menu_on;		/* tracks whether menu is on */
LOCAL int	pro_menu_top_start;	/* start item number of item list */
LOCAL int	pro_menu_top_pos;	/* menu item selected */
LOCAL int	pro_menu_serial_start;	/* start item number of item list */
LOCAL int	pro_menu_serial_pos;	/* position of serial menu bar */
LOCAL int	pro_menu_file_start;	/* start item number of item list */
LOCAL int	pro_menu_file_pos;	/* position of file menu bar */
LOCAL int	pro_menu_active;	/* currently active menu */

LOCAL int	pro_menu_start;		/* start postion */
LOCAL int	pro_menu_pos;		/* current position */
LOCAL int	pro_menu_items;		/* number of menu items */

static char *browse_dir; /* Pending RX directory until the user selects an image. */
LOCAL char	title[MENU_MAXFILELEN+1];
LOCAL char	blank[MENU_W+1];
LOCAL char	blank_top[MENU_W+1];
LOCAL char	blank_bot[MENU_W+1];
LOCAL char	item[MENU_MAXENTRIES][MENU_MAXFILELEN+3];
LOCAL int	item_ok[MENU_MAXENTRIES];
LOCAL char	menu_bar[MENU_W+1];


/* Place menu bar on menu */

void pro_menu_bar (int pro_menu_pos)
{
	pro_overlay_print(MENU_PX, MENU_PY, 1, 1, menu_bar);
}


/* Concatenate s2 and s3 into s1, limited by length n */

void pro_menu_concat (char *s1, char *s2, char *s3, int n)
{
int	i, pos;


	pos = 0;

	if (s2 != NULL)
	  for(i=0; i<strlen(s2); i++)
	  if (pos<n)
	    s1[pos++] = s2[i];

	if (s3 != NULL)
	  for(i=0; i<strlen(s3); i++)
	  if (pos<n)
	    s1[pos++] = s3[i];

	s1[pos] = '\0';
}


/* Make serial assignments */

void pro_menu_assign_serial (int devnum, struct sercall **dev, int *port)
{
	switch(devnum)
	{
	  case 0:
	  case 1:
	  case 2:
	  case 3:
	    *dev = &pro_serial;
	    *port = devnum;
	    break;

	  case 4:
	    *dev = &pro_digipad;
	    *port = 0;
	    break;

	  case 5:
	    *dev = &pro_lk201;
	    *port = 0;
	    break;

	  case 6:
	    *dev = &pro_la50;
	    *port = 0;
	    break;

	  case 7:
	    *dev = &pro_null;
	    *port = 0;
	    break;

	  case 8:
	    *dev = &pro_mc7004;
	    *port = 0;
	    break;

	  default:
	    break;
	}
}


/* Return s2 + serial assignment printout in s1 */
/* Also return menu item number */

int pro_menu_print_serial (char *s1, char *s2, struct sercall *dev, int port)
{
int	item;
char	s3[MENU_MAXFILELEN+1], s4[MENU_MAXFILELEN+1];


	item = 0;

	if (dev == &pro_serial)
	{
	  sprintf(s4, "serial%d (", port);
	  pro_menu_concat(s3, s4, pro_serial_devname[port], MENU_MAXFILELEN);
	  pro_menu_concat(s4, s3, ")", MENU_MAXFILELEN);
	  item = port;
	}
	else if (dev == &pro_digipad)
	{
	  sprintf(s4, "планшет Digipad");
	  item = 4;
	}
	else if (dev == &pro_lk201)
	{
	  sprintf(s4, "DEC LK201");
	  item = 5;
	}
	else if (dev == &pro_la50)
	{
	  sprintf(s4, "принтер LA50");
	  item = 6;
	}
	else if (dev == &pro_null)
	{
	  sprintf(s4, "отключено");
	  item = 7;
	}
	else if (dev == &pro_mc7004)
	{
		sprintf(s4, "МС 7004");
		item = 8;
	}

	pro_menu_concat(s1, s2, s4, MENU_MAXFILELEN);

	return item;
}


/* Update directory path name */

void pro_menu_newdir(char **dir, char *new)
{
int	i, len;
char	*temp;


	/* Do nothing if current directory is specified */

	if (strcmp(new, ".") != 0)
	{
	  temp = strdup(*dir);

	  if (*dir != NULL)
	    free(*dir);

	  if (strcmp(new, "..") == 0)
	  {
	    /* Up one level */

	    /* Get last directory name
	       Remove it if it is not . or ..
	       Otherwise, add on a .. */

	    len = strlen(temp);

	    for(i=len-1; i>0; i--)
	    {
	      if (temp[i-1] == '/')
	        break;
	    }

	    if ((strcmp(temp+i, "./") == 0) || (strcmp(temp+i, "../") == 0))
	    {
	      *dir = malloc(len + 4);
	      strcpy(*dir, temp);
	      strcat(*dir, "../");
	    }
	    else
	    {
	      temp[i] = '\0';
	      *dir = strdup(temp);
	    }
	  }
	  else
	  {
	    /* Down one level */

	    len = strlen(temp) + strlen(new) + 2;
	    *dir = malloc(len);
	    strcpy(*dir, temp);
	    strcat(*dir, new);
	    strcat(*dir, "/");
	  }

	  free(temp);
	}
}


/* Print menu */

/* Clip UTF-8 labels to whole display cells. Never recode the path used for I/O. */
static void menu_label(int x, int y, int xnor, int font, const char *text)
{
    char cells[MENU_AW+1];
    unsigned i, n = 0;
    while (*text && n < MENU_AW) {
        if ((unsigned char)*text < 128) {
            cells[n++] = *text++;
            continue;
        }
        for (i = 0; i < MENU_RU_COUNT; ++i)
            if (!strncmp(text, menu_ru_letters[i], strlen(menu_ru_letters[i]))) break;
        cells[n++] = i == MENU_RU_COUNT ? '?' : (char)(128 + i);
        ++text;
        while (((unsigned char)*text & 0xc0) == 0x80) ++text;
    }
    cells[n] = 0;
    pro_overlay_print(x, y, xnor, font, cells);
}

void pro_menu_print (int start)
{
int	i;



	blank_top[0] = 24;
	blank_top[MENU_W-1] = 26;

	blank[0] = 31;
	blank[MENU_W-1] = 27;

	blank_bot[0] = 30;
	blank_bot[MENU_W-1] = 28;

	for(i=1; i<MENU_W-1; i++)
	{
	  blank_top[i] = 25;
	  blank[i] = 32;
	  blank_bot[i] = 29;
	}

	blank_top[MENU_W] = '\0';
	blank[MENU_W] = '\0';
	blank_bot[MENU_W] = '\0';

	pro_overlay_print(MENU_X, MENU_Y, 0, 1, blank_top);

	for(i=1; i<MENU_H-1; i++)
	  pro_overlay_print(MENU_X, MENU_Y+i, 0, 1, blank);

	pro_overlay_print(MENU_X, MENU_Y+MENU_H-1, 0, 1, blank_bot);

	menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH, 0, 1, title);

	for(i=0; i<MENU_AH; i++)
	  if ((i+start)<pro_menu_items)
	  {
            const char *label = item[i+start];
            if (pro_menu_active == MENU_FILE && i+start == 0) label = "Извлечь дискету";
            menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+2+i, 0, item_ok[i+start], label);
	  }
}


/* Initialize and print file menu */

void pro_menu_file (char **filename)
{
DIR		*dp;
struct dirent	*ep;
struct stat	statbuf;
int		i, j;
char		fname[MENU_MAXFILELEN+1];

char		strtemp[MENU_MAXFILELEN+3];
char		*dir = NULL;


	pro_menu_active = MENU_FILE;
	pro_menu_items = 1;
	pro_menu_file_pos = 0;

	if (filename == &pro_rx_file[0])
	{
	  sprintf(strtemp, "Дискета 0: ");
	  dir = browse_dir;
	}
	else if (filename == &pro_rx_file[1])
	{
	  sprintf(strtemp, "Дискета 1: ");
	  dir = browse_dir;
	}
	else if (filename == &pro_rd_file)
	{
	  sprintf(strtemp, "Жёсткий диск: ");
	  dir = pro_rd_dir;
	}

	sprintf(item[0], "  ");
	item_ok[0] = 1;

	pro_menu_concat(title, strtemp, dir, MENU_MAXFILELEN);

	dp = opendir(dir);
	if (dp != NULL)
	{
	  do
	  {
	    ep = readdir(dp);

	    if (ep != NULL)
	    {
	      pro_menu_concat(fname, "", ep->d_name, MENU_MAXFILELEN);
#ifdef HAS_WIN32
              char path[1024];
              if (snprintf(path, sizeof path, "%s/%s", dir, ep->d_name) >= sizeof path ||
                  stat(path, &statbuf)) continue;
#else
	      if (fstatat(dirfd(dp), ep->d_name, &statbuf, 0) != 0) continue;
#endif

	      /* Check if link or regular file or directory */

	      if ((statbuf.st_mode&S_IFMT) == S_IFDIR)
	      {
	        pro_menu_concat(item[pro_menu_items], "1 ", fname, MENU_MAXFILELEN+2);
	        item_ok[pro_menu_items] = 1;
	        pro_menu_items++;
	      }
#ifdef S_IFLNK
	      else if ((statbuf.st_mode&S_IFMT) == S_IFLNK)
	      {
	        pro_menu_concat(item[pro_menu_items], "2 ", fname, MENU_MAXFILELEN+2);
	        item_ok[pro_menu_items] = 1;
	        pro_menu_items++;
	      }
#endif
	      else if ((statbuf.st_mode&S_IFMT) == S_IFREG)
	      {
	        pro_menu_concat(item[pro_menu_items], "3 ", fname, MENU_MAXFILELEN+2);
	        item_ok[pro_menu_items] = 1;
	        pro_menu_items++;
	      }
	    }
	  }
	  while ((ep != NULL) && (pro_menu_items < (MENU_MAXENTRIES-1)));

	  (void) closedir(dp);

	  /* Sort directory */

	  for(j=pro_menu_items-1; j>1; j--)
	    for(i=pro_menu_items-1; i>1; i--)
	    {
	      if (strcmp(item[i], item[i-1]) < 0)
	      {
	        /* swap */

	        strcpy(strtemp, item[i-1]);
	        strcpy(item[i-1], item[i]);
	        strcpy(item[i], strtemp);
	      }
	    }

	  /* Replace first character and search for current name */

	  for(i=0; i<pro_menu_items; i++)
	  {
	    if (*filename && strcmp(*filename, item[i]+2) == 0)
	      pro_menu_file_pos = i;

	    if (item[i][0] == '1')
	      item[i][0] = '/';
	    else if (item[i][0] == '2')
	      item[i][0] = 'L';
	    else if (item[i][0] == '3')
	      item[i][0] = ' ';
	  }
	}
	else
	  printf("Не удалось открыть каталог\r\n");

	if (pro_menu_file_pos>MENU_AH-1)
	  pro_menu_file_start = pro_menu_file_pos - MENU_AH + 1;
	else
	  pro_menu_file_start = 0;

	pro_menu_pos = pro_menu_file_pos;
	pro_menu_start = pro_menu_file_start;

	pro_menu_print(pro_menu_start);
	pro_menu_bar(pro_menu_pos-pro_menu_start);
}


/* Initialize and print serial menu */

void pro_menu_serial (struct sercall **porttype, int port)
{
int	i;


	for(i=0; i<MENU_SERIAL_NUM; i++)
	  item_ok[i] = 1;

#ifdef HAS_WIN32
    for (i = 0; i < 4; i++) item_ok[i] = 0;
#endif
	pro_menu_serial_pos = pro_menu_print_serial(item[0], "", *porttype, port);
	if (pro_menu_serial_pos>(MENU_AH-1))
	  pro_menu_serial_start = pro_menu_serial_pos - MENU_AH + 1;
	else
	  pro_menu_serial_start = 0;

	/* Disable in-use ports from selection */

	if ((porttype != &pro_com) && (pro_com != &pro_null))
	  item_ok[pro_menu_print_serial(item[0], "", pro_com, pro_com_port)] = 0;

	if ((porttype != &pro_ptr) && (pro_ptr != &pro_null))
	  item_ok[pro_menu_print_serial(item[0], "", pro_ptr, pro_ptr_port)] = 0;

	if ((porttype != &pro_kb_orig) && (pro_kb_orig != &pro_null))
	  item_ok[pro_menu_print_serial(item[0], "", pro_kb_orig, pro_kb_port)] = 0;

	if ((porttype != &pro_la50device) && (pro_la50device != &pro_null))
	  item_ok[pro_menu_print_serial(item[0], "", pro_la50device, pro_la50device_port)] = 0;

	pro_menu_active = MENU_SERIAL;
	pro_menu_start = pro_menu_serial_start;
	pro_menu_pos = pro_menu_serial_pos;
	pro_menu_items = MENU_SERIAL_NUM;
	if (porttype != &pro_kb_orig)
	  item_ok[8] = 0;

	if (porttype == &pro_com)
	  sprintf(title, "Порт связи");
	else if (porttype == &pro_ptr)
	  sprintf(title, "Порт принтера");
	else if (porttype == &pro_kb_orig)
	  sprintf(title, "Клавиатура");

	pro_menu_print_serial(item[0], "", &pro_serial, 0);
	pro_menu_print_serial(item[1], "", &pro_serial, 1);
	pro_menu_print_serial(item[2], "", &pro_serial, 2);
	pro_menu_print_serial(item[3], "", &pro_serial, 3);
	pro_menu_print_serial(item[4], "", &pro_digipad, 0);
	pro_menu_print_serial(item[5], "", &pro_lk201, 0);
	pro_menu_print_serial(item[6], "", &pro_la50, 0);
	pro_menu_print_serial(item[7], "", &pro_null, 0);
	pro_menu_print_serial(item[8], "", &pro_mc7004, 0);

	pro_menu_print(pro_menu_start);
	pro_menu_bar(pro_menu_pos-pro_menu_start);
}


/* Initialize and print "about XHOMER" page */

void pro_menu_about ()
{
int	i;


	for(i=0; i<MENU_ABOUT_NUM; i++)
	  item_ok[i] = 1;

	pro_menu_active = MENU_ABOUT;
	pro_menu_start = 0;
	pro_menu_pos = MENU_ABOUT_NUM - 1;
	pro_menu_items = MENU_ABOUT_NUM;

	sprintf(title, "О программе Xhomer");

	strcpy(item[0], "Эмулятор DEC Professional 350");
	strcpy(item[1], "Ядро PDP-11 из SIMH");
	strcpy(item[2], "");
	strcpy(item[3], "Автор Xhomer: Tarik Isani");
	strcpy(item[4], "http://xhomer.isani.org/");
	strcpy(item[5], "xhomer@isani.org");
	strcpy(item[6], "");
	strcpy(item[7], "Адаптацию под МС 0585");
	strcpy(item[8], "и перевод на русский язык");
	strcpy(item[9], "выполнил Максим Живлюк");
	strcpy(item[10], "https://github.com/bigvax/");
	strcpy(item[11], "xhomer-mc0585");
	strcpy(item[12], "");
	strcpy(item[13], "< Назад");

	pro_menu_print(pro_menu_start);
	pro_menu_bar(pro_menu_pos-pro_menu_start);
}


/* The keyboard port selector and live MC 7004 options are independent. */
enum { MC_PC105, MC_DIGITS, MC_EXTRA, MC_BACK, MC_RESUME, MC_COUNT };

static void menu_mc7004(int pos)
{
    int i;
    pro_menu_active = MENU_MC7004;
    pro_menu_start = 0;
    pro_menu_pos = pos;
    pro_menu_items = MC_COUNT;
    for (i = 0; i < MC_COUNT; ++i) item_ok[i] = 1;
    strcpy(title, "Клавиатура МС 7004");
    sprintf(item[MC_PC105], "Раскладка PC105    : %s", pro_mc7004_pc105 ? "вкл." : "выкл.");
    sprintf(item[MC_DIGITS], "Цифры 4, 5, 6      : %s", pro_mc7004_lk_digits ? "LK201" : "исходные");
    sprintf(item[MC_EXTRA], "Символы Ё, ё и №   : %s", pro_mc7004_extra ? "вкл." : "выкл.");
    strcpy(item[MC_BACK], "Назад");
    strcpy(item[MC_RESUME], "Вернуться в эмулятор");
    pro_menu_print(0);
    pro_menu_bar(pos);
    if (pos == MC_PC105)
        menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+8, 0, 1, "Клавиши ПК и Ctrl+Shift");
    else if (pos == MC_DIGITS)
        menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+8, 0, 1, "Для ПРОС 2.03 выберите LK201");
    else if (pos == MC_EXTRA)
        menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+8, 0, 1, "Нужен диск с поддержкой Ё и №");
    if (pos < MC_BACK)
        menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+10, 0, 1, "Изменить: влево/вправо, Enter");
    menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+11, 0, 1, "Esc: назад");
    menu_label(MENU_X+MENU_BW, MENU_Y+MENU_BH+13, 0, 1, "Действует до перезапуска.");
}

static void menu_mc7004_change(int key)
{
    int *value;
    switch (pro_menu_pos) {
    case MC_PC105: value = &pro_mc7004_pc105; break;
    case MC_DIGITS: value = &pro_mc7004_lk_digits; break;
    case MC_EXTRA: value = &pro_mc7004_extra; break;
    default: return;
    }
    if (key == PRO_LK201_LEFT) *value = 0;
    else if (key == PRO_LK201_RIGHT) *value = 1;
    else *value = !*value;
    menu_mc7004(pro_menu_pos);
}


/* Keep the selection in place when a keypad shortcut changes the limit. */
int pro_menu_transparency = 25;

static void speed_label(void)
{
    if (pro_speed_kips)
        sprintf(item[MENU_TOP_SPEED], "Скорость    : < %.1f MIPS >", pro_speed_kips / 1000.0);
    else
        strcpy(item[MENU_TOP_SPEED], "Скорость    : < MAX >");
}

void pro_menu_speed_changed(void)
{
    if (!pro_menu_on || pro_menu_active != MENU_TOP) return;
    speed_label();
    pro_menu_print(pro_menu_start);
    pro_menu_bar(pro_menu_pos - pro_menu_start);
}

/* Initialize and print top-level menu */

void pro_menu_top ()
{
int	i;

	for(i=0; i<MENU_AW+2*MENU_BW-2; i++)
	  menu_bar[i] = ' ';
	menu_bar[i] = '\0';

	for(i=0; i<MENU_TOP_NUM; i++)
	  item_ok[i] = 1;

	item_ok[MENU_TOP_RD0] = 0;
	item_ok[MENU_TOP_MC7004] = MC_ACTIVE;
	item_ok[MENU_TOP_REST] = 0;
	item_ok[MENU_TOP_RESET] = 0;

	pro_menu_active = MENU_TOP;
	pro_menu_start = pro_menu_top_start;
	pro_menu_pos = pro_menu_top_pos;
	pro_menu_items = MENU_TOP_NUM;
	pro_menu_on = 1;
	pro_overlay_enable();

	sprintf(title, "Xhomer (версия %s)", PRO_VERSION);
	sprintf(item[0],  "Вернуться в эмулятор");
	sprintf(item[1], "Экран       : %s", pro_screen_full?"полный экран":"окно");
	pro_menu_concat(item[2], "Дискета 0   : ", pro_rx_file[0], MENU_MAXFILELEN);
	pro_menu_concat(item[3], "Дискета 1   : ", pro_rx_file[1], MENU_MAXFILELEN);
	pro_menu_concat(item[4], "Диск RD0: ", pro_rd_file, MENU_MAXFILELEN);
	pro_menu_print_serial(item[5], "Порт связи  : ", pro_com, pro_com_port);
	pro_menu_print_serial(item[6], "Принтер     : ", pro_ptr, pro_ptr_port);
	pro_menu_print_serial(item[7], "Клавиатура  : ", pro_kb_orig, pro_kb_port);
	strcpy(item[MENU_TOP_MC7004], "Настройки МС 7004  >");
	speed_label();
	sprintf(item[MENU_TOP_REST], "Сбросить настройки и систему");
	sprintf(item[MENU_TOP_RESET], "Сброс системы");
	sprintf(item[MENU_TOP_ABOUT], "О программе Xhomer");
	sprintf(item[MENU_TOP_SHUT], "Выйти из эмулятора");

	pro_menu_print(pro_menu_start);
	pro_menu_bar(pro_menu_pos-pro_menu_start);
}


/* This routine filters keyboard characters
   Any characters which are not menu commands are passed through */

int pro_menu (int key)
{
int	retchar, schar, menu_pos_old;

	retchar = key;
	schar = key;

	/* Handle auto-repeat from real LK201 */

	if (schar == PRO_LK201_REPEAT)
	  schar = pro_menu_last_char;
	else
	  pro_menu_last_char = schar;

	if (schar == PRO_LK201_CTRL)
	  pro_menu_key_ctrl = 1;
	else if (schar == PRO_LK201_ALLUPS)
	  pro_menu_key_ctrl = 0;
	else if ((schar == PRO_LK201_DEL) && (pro_menu_key_ctrl == 1))
	  pro_exit();
	else if (pro_menu_on == 1)
	{
	  /* Process menu commands */

	  menu_pos_old = pro_menu_pos;

	  if (schar == PRO_LK201_HOLD && pro_menu_active != MENU_TOP) {
            free(browse_dir);
            browse_dir = NULL;
            pro_menu_top();
            retchar = PRO_NOCHAR;
          }
          else if (pro_menu_active == MENU_TOP && schar == PRO_LK201_HOLD)
          {
            pro_menu_on = 0;
            pro_overlay_disable();
            retchar = PRO_NOCHAR;
          }
          else if (pro_menu_active == MENU_TOP && pro_menu_pos == MENU_TOP_SPEED &&
                   (schar == PRO_LK201_LEFT || schar == PRO_LK201_RIGHT ||
                    schar == PRO_LK201_RETURN || schar == PRO_LK201_DO))
          {
            if (schar == PRO_LK201_LEFT || schar == PRO_LK201_RIGHT)
              pro_speed_step(schar == PRO_LK201_LEFT ? -1 : 1);
            else
              pro_speed_set("max");
            pro_menu_speed_changed();
            retchar = PRO_NOCHAR;
          }
          else if (pro_menu_active == MENU_MC7004)
          {
            int select_item = schar == PRO_LK201_RETURN || schar == PRO_LK201_DO;
            if (schar == PRO_LK201_UP && pro_menu_pos > 0)
              menu_mc7004(pro_menu_pos - 1);
            else if (schar == PRO_LK201_DOWN && pro_menu_pos + 1 < MC_COUNT)
              menu_mc7004(pro_menu_pos + 1);
            else if (select_item && pro_menu_pos == MC_BACK)
              pro_menu_top();
            else if (select_item && pro_menu_pos == MC_RESUME) {
              pro_menu_on = 0;
              pro_overlay_disable();
            }
            else if (select_item || schar == PRO_LK201_LEFT || schar == PRO_LK201_RIGHT)
              menu_mc7004_change(schar);
            retchar = PRO_NOCHAR;
          }
          else if (pro_menu_active == MENU_ABOUT && (schar == PRO_LK201_UP || schar == PRO_LK201_DOWN))
            retchar = PRO_NOCHAR;
          else if (schar == PRO_LK201_UP)
	  {
	    /* Scroll menu bar up */

	    if (pro_menu_pos > 0)
	    {
	      pro_menu_bar(pro_menu_pos-pro_menu_start);

	      do
	        pro_menu_pos--;
	      while ((pro_menu_pos > 0) && (item_ok[pro_menu_pos] == 0));

	      if (item_ok[pro_menu_pos] == 0)
	        pro_menu_pos = menu_pos_old;

	      if (pro_menu_pos<pro_menu_start)
	      {
	        pro_menu_start = pro_menu_pos;
	        pro_menu_print(pro_menu_start);
	      }
	      pro_menu_bar(pro_menu_pos-pro_menu_start);
	    }
	    retchar = PRO_NOCHAR;
	  }
	  else if (schar == PRO_LK201_DOWN)
	  {
	    /* Scroll menu bar down */

	    if (pro_menu_pos < (pro_menu_items-1))
	    {
	      pro_menu_bar(pro_menu_pos-pro_menu_start);

	      do
	        pro_menu_pos++;
	      while ((pro_menu_pos < (pro_menu_items-1)) && (item_ok[pro_menu_pos] == 0));

	      if (item_ok[pro_menu_pos] == 0)
	        pro_menu_pos = menu_pos_old;

	      if (pro_menu_pos>pro_menu_start+MENU_AH-1)
	      {
	        pro_menu_start = pro_menu_pos - MENU_AH + 1;
	        pro_menu_print(pro_menu_start);
	      }
	      pro_menu_bar(pro_menu_pos-pro_menu_start);
	    }
	    retchar = PRO_NOCHAR;
	  }
	  else if ((schar == PRO_LK201_RETURN) || (schar == PRO_LK201_DO))
	  {
	    if (pro_menu_active == MENU_TOP)
	    {
	      /* Execute menu item */

	      pro_menu_top_start = pro_menu_start;
	      pro_menu_top_pos = pro_menu_pos;

	      switch (pro_menu_pos)
	      {
	        case MENU_TOP_RETURN:
	          /* Turn off menu */

	          pro_menu_on = 0;
	          pro_overlay_disable();
	          break;

	        case MENU_TOP_SCREEN:
	          /* Switch screen mode */

	          pro_screen_close();

	          if (pro_screen_full == 0)
	            pro_screen_full = 1;
	          else
	            pro_screen_full = 0;

	          if (pro_screen_init() == PRO_FAIL)
	          {
	            /* Switch mode back */

	            pro_screen_close();

	            if (pro_screen_full == 0)
	              pro_screen_full = 1;
	            else
	              pro_screen_full = 0;

	            pro_screen_init();
	          }

	          pro_menu_top();
	          break;

	        case MENU_TOP_RX0:
	        case MENU_TOP_RX1:
	          /* Floppy 0, 1 */

	          browse_dir = strdup(pro_rx_dir[pro_menu_pos-MENU_TOP_RX0]);
                  if (!browse_dir) break;
                  pro_menu_file(&pro_rx_file[pro_menu_pos-MENU_TOP_RX0]);
	          break;

	        case MENU_TOP_RD0:
	          /* Hard disk 0 */

	          pro_menu_file(&pro_rd_file);
	          break;

	        case MENU_TOP_COM:
	          /* com menu */

	          pro_menu_serial(&pro_com, pro_com_port);
	          break;

	        case MENU_TOP_PTR:
	          /* ptr menu */

	          pro_menu_serial(&pro_ptr, pro_ptr_port);
	          break;

	        case MENU_TOP_KB:
	          /* kb menu */

	          pro_menu_serial(&pro_kb_orig, pro_kb_port);
	          break;

		case MENU_TOP_MC7004:
                  if (MC_ACTIVE) menu_mc7004(MC_PC105);
                  break;

                case MENU_TOP_ABOUT:
		  pro_menu_about();
		  break;

	        case MENU_TOP_SHUT:
	          pro_exit();
	          break;

	        default:
	          break;
	      }
	    }
	    else if (pro_menu_active == MENU_SERIAL)
	    {
	      switch (pro_menu_top_pos)
	      {
	        case MENU_TOP_COM:
	          pro_com_exit();
		  pro_menu_assign_serial(pro_menu_pos, &pro_com, &pro_com_port);
	          pro_com_open();
	          break;

	        case MENU_TOP_PTR:
	          pro_ptr_exit();
		  pro_menu_assign_serial(pro_menu_pos, &pro_ptr, &pro_ptr_port);
	          pro_ptr_open();
	          break;

	        case MENU_TOP_KB:
	          pro_kb_exit();
		  pro_menu_assign_serial(pro_menu_pos, &pro_kb, &pro_kb_port);
	          pro_kb_open();
	          break;

	        default:
	          break;
	      }

	      pro_menu_top();
	    }
	    else if (pro_menu_active == MENU_FILE)
	    {
	      switch (pro_menu_top_pos)
	      {
	        case MENU_TOP_RX0:
	        case MENU_TOP_RX1:
	          /* Check if directory, file or none */

	          if (item[pro_menu_pos][0] == '/')
		  {
	            /* Update directory name */

	            pro_menu_newdir(&browse_dir, item[pro_menu_pos]+2);
	            pro_menu_file(&pro_rx_file[pro_menu_top_pos-MENU_TOP_RX0]);
	          }
	          else
	          {
	            int drive = pro_menu_top_pos-MENU_TOP_RX0;
                    pro_rx_open_door(drive);
                    free(pro_rx_dir[drive]);
                    pro_rx_dir[drive] = browse_dir;
                    browse_dir = NULL;

	            if (pro_rx_file[pro_menu_top_pos-MENU_TOP_RX0] != NULL)
	              free(pro_rx_file[pro_menu_top_pos-MENU_TOP_RX0]);

	            pro_rx_file[pro_menu_top_pos-MENU_TOP_RX0] = strdup(item[pro_menu_pos]+2);

	            /* Close floppy door */

	            /* Check if no image */

	            if (pro_menu_pos != 0)
	              pro_rx_close_door(pro_menu_top_pos-MENU_TOP_RX0);
	            pro_menu_top();
	          }
	          break;

	        case MENU_TOP_RD0:
	          pro_menu_top();
	          break;

	        default:
	          break;
	      }
	    }
	    else if (pro_menu_active == MENU_ABOUT)
	    {
	      pro_menu_top();
	    }

	    retchar = PRO_NOCHAR;
	  }
	}
	else if ((schar == PRO_LK201_HOLD) && (pro_menu_key_ctrl == 1))
	{
	  /* Turn on top-level menu */

	  pro_menu_top_start = 0;
	  pro_menu_top_pos = 0;
	  pro_menu_top();

	  retchar = PRO_NOCHAR;
	}

	return retchar;
}


int pro_menu_is_open(void)
{
	return pro_menu_on;
}

/* Reset menu subsystem */

void pro_menu_reset ()
{
	pro_menu_last_char = 0;
	pro_menu_key_ctrl = 0;
	pro_menu_on = 0;
}
#endif
