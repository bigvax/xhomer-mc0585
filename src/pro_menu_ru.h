/* Russian menu cells. Codes 128..191 follow Unicode А..я, then Ё, ё, №.
   Storage and file names stay UTF-8; only the overlay uses cell codes. */
#ifndef PRO_MENU_RU_H
#define PRO_MENU_RU_H
static const char *const menu_ru_letters[] = {
    "А","Б","В","Г","Д","Е","Ж","З","И","Й","К","Л","М","Н","О","П",
    "Р","С","Т","У","Ф","Х","Ц","Ч","Ш","Щ","Ъ","Ы","Ь","Э","Ю","Я",
    "а","б","в","г","д","е","ж","з","и","й","к","л","м","н","о","п",
    "р","с","т","у","ф","х","ц","ч","ш","щ","ъ","ы","ь","э","ю","я",
    "Ё","ё","№"
};
#define MENU_RU_COUNT (sizeof(menu_ru_letters) / sizeof(menu_ru_letters[0]))
#endif
