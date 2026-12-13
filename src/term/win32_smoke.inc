/* Exercise the Win32 framebuffer and keyboard against PROS without a desktop. */
#include <assert.h>
#include <time.h>
int ttinit(void) {return 0;}
void win_pace(long long *d,int k) {(void)d;(void)k;}
static int open_screen(void) {assert(read_map());return PRO_SUCCESS;}
static void close_screen(void) {}
static void save_screen(const char *name)
{
    int i;
    FILE *fp=fopen(name,"wb");
    assert(fp);
    if (visible) pro_menu_transparency=0;
    render();
    pro_menu_transparency=25;
    fprintf(fp,"P6\n1024 240\n255\n");
    for (i=0;i<W*H;i++) {
        putc(pixels[i]>>16,fp);putc(pixels[i]>>8,fp);putc(pixels[i],fp);
    }
    fclose(fp);
}
static void refresh(void)
{
    static time_t start;
    static int phase;
    int i;
    if (!start) start=time(NULL);
    if (time(NULL)-start<phase+5) return;
    switch(phase++) {
    case 0:
        assert(MC_ACTIVE);
        save_screen("pros.ppm");
        toggle_menu();
        assert(pro_menu_is_open());
        for (i=0;i<8;i++) send_position(positions[80],1);
        send_position(positions[75],1);
        assert(pro_speed_kips==32000);
        assert(pro_menu_transparency==25);
        for(i=0;i<12;i++) send_position(positions[75],1);
        assert(pro_speed_kips==100);

        save_screen("menu.ppm");
        send_position(positions[72],1);
        send_position(K(RETURN),1);
        save_screen("keyboard.ppm");
        send_position(K(HOLD),1);
        send_position(positions[80],1);
        send_position(positions[80],1);
        send_position(K(RETURN),1);
        save_screen("about.ppm");
        send_position(K(HOLD),1);
        send_position(positions[72],1);
        for(i=0;i<12;i++) send_position(positions[77],1);
        assert(!pro_speed_kips);
        toggle_menu();
        assert(!pro_menu_is_open());
        send_position(positions[80],1);
        break;
    case 1: send_position(positions[80],1); break;
    case 2: send_position(K(DO),1);break;
    case 3: save_screen("game.ppm");pro_exit();break;
    }
}
