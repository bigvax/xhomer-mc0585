#include "../src/pro_init.c"
#include <assert.h>
void test_rom(const char *name)
{
    FILE *file;
    int i;
    assert(set_menu_transparency("38") && pro_menu_transparency == 38);
    assert(!set_menu_transparency("-1") && !set_menu_transparency("101"));
    assert(!set_menu_transparency("10%") && !set_menu_transparency(""));
    assert(pro_menu_transparency == 38);
    assert(set_menu_transparency("100") && set_menu_transparency("0"));
    file = fopen(name,"wb");
    assert(file);
    for (i=0; i<8192; ++i) {
        fputc(i & 255,file);
        fputc(i >> 8,file);
    }
    fclose(file);
    assert(load_boot_rom(name));
    for (i=0; i<8192; ++i) assert(ROM[i] == i);
    file=fopen(name,"ab"); assert(file); fputc(0,file); fclose(file);
    assert(!load_boot_rom(name));
    file=fopen(name,"wb"); assert(file); fputc(99,file); fclose(file);
    assert(!load_boot_rom(name));
    for (i=0; i<8192; ++i) assert(ROM[i] == i);
    puts("ROM OK: valid, oversized and truncated");
}
