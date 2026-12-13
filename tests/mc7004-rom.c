#include "../src/pro_init.c"
#include <assert.h>
void test_rom(const char *name)
{
    FILE *file;
    int i;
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
