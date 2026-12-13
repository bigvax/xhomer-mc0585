/* Headless frontend + serial path regression tests. See tests/mc7004.sh. */
#include <assert.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
static XImage *fake_image(Display *, Visual *, unsigned, int, int, char *,
                          unsigned, unsigned, int, int);
#define XCreateImage fake_image
#include "../src/term/term_x11.c"
#undef XCreateImage

static int image_bits = 32;
static XImage *fake_image(Display *d, Visual *v, unsigned depth, int fmt,
                          int offset, char *data, unsigned w, unsigned h,
                          int pad, int stride)
{
    XImage *im = calloc(1, sizeof(*im));
    assert(im);
    im->width = w; im->height = h;
    im->format = fmt; im->depth = depth;
    im->byte_order = LSBFirst; im->bitmap_unit = 32; im->bitmap_pad = pad;
    im->bitmap_bit_order = LSBFirst; im->bits_per_pixel = image_bits;
    im->red_mask = image_bits == 32 ? 0xff0000 : 0xf800;
    im->green_mask = image_bits == 32 ? 0xff00 : 0x07e0;
    im->blue_mask = image_bits == 32 ? 0xff : 0x001f;
    assert(XInitImage(im));
    return im;
}

static int count;
static void expect(int want)
{
    int got = pro_kb_get();
    if (got != want) {
        fprintf(stderr, "byte %d: expected %02x, received %02x\n", count, want, got);
        abort();
    }
    count++;
}
static void down(KeySym sym) { mc_x_event(sym, 0, 1); }
static void up(KeySym sym) { mc_x_event(sym, 0, 0); }
static void tap(KeySym sym) { down(sym); up(sym); }
static void toggle(void)
{
    down(XK_Control_R); down(XK_Control_R); up(XK_Control_R);
    expect(178); expect(PRO_NOCHAR);
}
static void menu_test(void)
{
    int i;
    pro_ptr = pro_com = pro_la50device = &pro_null;
    pro_rd_file = "pros-2.03-games.rd";
    pro_menu_transparency = 100;
    pro_x11_overlay_init(1, 1, 0, 255);
    assert(overlay_a == PRO_OVERLAY_MAXA);
    pro_x11_overlay_close();
    for (i = 0; i <= 100; i += 50) {
        pro_menu_transparency = i;
        pro_x11_overlay_init(4, 0, 0, 0xffffff);
        assert(overlay_a == (100-i)*128/100);
        pro_x11_overlay_clear();
        pro_x11_overlay_print(0, 0, 0, 1, " A");
        assert(pro_overlay_alpha[0] == overlay_a);
        assert(pro_overlay_alpha[30] == 0);
        pro_x11_overlay_close();
    }
    pro_menu_transparency = 0;
    pro_x11_overlay_init(1, 1, 0, 255);
    pro_mc7004_pc105 = pro_mc7004_lk_digits = pro_mc7004_extra = 1;
    down(XK_Control_L); tap(XK_Escape); up(XK_Control_L);
    assert(pro_menu_is_open());
    expect(175); expect(179); expect(PRO_NOCHAR);
    /* Cancelling the floppy browser must leave the drive alone. */
    pro_rx_dir[0] = strdup("./");
    pro_rx_file[0] = strdup("дискета.img");
    tap(XK_Down); tap(XK_Down); tap(XK_Return);
    tap(XK_Down); tap(XK_Down); tap(XK_Return); tap(XK_Escape);
    assert(!strcmp(pro_rx_dir[0], "./"));
    assert(!strcmp(pro_rx_file[0], "дискета.img"));
    tap(XK_Up); tap(XK_Up);
    /* Skip disabled RD, then open the item after the keyboard port. */
    for (i = 0; i < 7; ++i) tap(XK_Down);
    tap(XK_Down); /* Speed */
    tap(XK_Left); assert(pro_speed_kips == 32000);
    tap(XK_Right); assert(!pro_speed_kips);
    assert(speed_key(XK_KP_Divide, 106, 1) && pro_speed_kips == 1000);
    assert(speed_key(XK_KP_Divide, 106, 0));
    tap(XK_Left); assert(pro_speed_kips == 500);
    tap(XK_Return); assert(!pro_speed_kips && pro_menu_is_open());
    tap(XK_Left); tap(XK_Pause); assert(!pro_speed_kips);
    tap(XK_Down); tap(XK_Return); /* About */
    tap(XK_Up); tap(XK_Return); tap(XK_Up); tap(XK_Up);
    tap(XK_Return);
    tap(XK_Left); assert(!pro_mc7004_pc105);
    tap(XK_Right); assert(pro_mc7004_pc105);
    tap(XK_Down); tap(XK_Return); assert(!pro_mc7004_lk_digits);
    tap(XK_Down); tap(XK_Pause); assert(!pro_mc7004_extra);
    tap(XK_Control_R); assert(!pro_mc7004_rus);
    tap(XK_Escape); tap(XK_Return);
    tap(XK_Return); assert(!pro_mc7004_pc105);
    tap(XK_Down); tap(XK_Down); tap(XK_Down); tap(XK_Return);
    tap(XK_Return);
    for (i = 0; i < 4; ++i) tap(XK_Down);
    tap(XK_Return); assert(!pro_menu_is_open());
    expect(PRO_NOCHAR);
    tap(XK_4); expect(154);
    toggle(); tap(XK_grave); expect(215); toggle();
    /* Reopen with the first row selected; close with Shift held. */
    down(XK_Control_L); tap(XK_Escape); up(XK_Control_L);
    expect(175); expect(179);
    down(XK_Shift_R); tap(XK_Return); up(XK_Shift_R);
    assert(!pro_menu_is_open());
    expect(174); expect(179); tap(XK_h); expect(246); expect(PRO_NOCHAR);
    down(XK_Control_L); tap(XK_Escape); up(XK_Control_L);
    expect(175); expect(179);
    for (i = 0; i < 7; ++i) tap(XK_Down);
    tap(XK_Return); tap(XK_Escape); assert(pro_menu_is_open());
    tap(XK_Escape); assert(!pro_menu_is_open()); expect(PRO_NOCHAR);
    pro_x11_overlay_close();
}

static void keymap_test(void)
{
    FILE *fp;
    XImage *im;
    Screen screen;
    Visual visual;
    _XPrivDisplay display = calloc(1, sizeof(*display));
    assert(display);
    screen.root_visual = &visual;
    display->screens = &screen;
    ProDisplay = (Display *)display;
    ProDepth = 24;
    fp = fopen("doc/mc7004-keymap.ppm", "rb");
    if (fp) {
        im = load_keymap(fp);
        assert(im && im->width == 1024 && im->height == 361);
        assert(XGetPixel(im, 0, 0) == 0x243447);
        XDestroyImage(im);
        fclose(fp);
        puts("PPM 1024x361 OK");
    } else puts("PPM 1024x361 skipped (optional file not installed)");
    fp = tmpfile(); assert(fp);
    fputs("P6\n1 1\n255\n\x20\x10\x08", fp); rewind(fp);
    image_bits = ProDepth = 16;
    im = load_keymap(fp); assert(im && im->bytes_per_line == 4);
    assert(XGetPixel(im,0,0) == 0x2081);
    XDestroyImage(im); fclose(fp);
    fp = tmpfile(); assert(fp);
    fputs("P6\n1024 361\n255\nX", fp); rewind(fp);
    assert(!load_keymap(fp)); fclose(fp);
    fp = tmpfile(); assert(fp);
    fputs("P6\n99999 99999\n255\n", fp); rewind(fp);
    assert(!load_keymap(fp)); fclose(fp);
    free(display); ProDisplay = NULL;
}

void test_rom(const char *);
int main(int argc, char **argv)
{
    int i, mode;
    char *label;
    static const int digits[] = {146,150,151,152,154,155,153,157,158,159};
    static const int lk[] = {146,150,151,152,153,154,155,157,158,159};
    static const int lat[] = {210,232,198,236,215,194,225,246,217,193,209,231,211,
                              220,226,216,195,221,206,222,204,242,205,227,199,240};
    static const char *rows[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'", "zxcvbnm,./"};
    assert(argc==2);
    assert(!pro_speed_kips);
    assert(!speed_key(XK_minus, 20, 1));
    assert(!speed_key(XK_equal, 21, 1));
    assert(!speed_key(XK_slash, 61, 1));
    assert(speed_key(XK_KP_Subtract, 82, 1) && pro_speed_kips == 32000);
    assert(speed_key(XK_KP_Subtract, 82, 1) && pro_speed_kips == 32000);
    assert(speed_key(XK_KP_Subtract, 82, 0));
    assert(speed_key(XK_KP_Add, 86, 1) && !pro_speed_kips);
    assert(speed_key(XK_KP_Add, 86, 0));
    assert(speed_key(XK_KP_Divide, 106, 1) && pro_speed_kips == 1000);
    assert(speed_key(XK_KP_Divide, 106, 0));
    pro_speed_step(-1);
    pro_speed_step(-1);
    assert(!pro_speed_set("1x") && pro_speed_kips == 400);
    assert(pro_speed_set(".1") && pro_speed_kips == 100);
    assert(!pro_speed_set(".0") && !pro_speed_set(".11"));
    assert(speed_key(XK_KP_Subtract, 82, 1) && pro_speed_kips == 100);
    assert(speed_key(XK_KP_Subtract, 82, 0));
    assert(speed_key(XK_KP_Add, 86, 1) && pro_speed_kips == 200);
    assert(speed_key(XK_KP_Add, 86, 0));
    assert(speed_key(XK_KP_Multiply, 63, 1) && !pro_speed_kips);
    assert(speed_key(XK_KP_Multiply, 63, 0));
    unsetenv("MC7004_HARD");
    test_rom(argv[1]);
    pro_gfx_current_driver = &pro_x11_driver;
    pro_kb = &pro_mc7004;
    pro_kb_filter();
    pro_2661kb_wr(PRO_2661_TXEN, 6, 0);
    assert(pro_2661kb_rd(2) & PRO_2661_TR);
    pro_2661kb_wr(PRO_2661_TXEN|PRO_2661_OM0, 6, 0);
    assert(!(pro_2661kb_rd(2) & PRO_2661_TR));
    pro_mc7004.reset(PRO_SER_KB,0);
    pro_menu_reset();
    pro_screen_open = 1;
    label = pro_mc7004_title(NULL); assert(!strcmp(label, "XHOMER [LAT]")); free(label);
    for (i=0;i<4;i++) {
        int j;
        for (j=0;rows[i][j];j++) {
            char name[8];
            sprintf(name,"A%c%02d","EDCB"[i],j+1);
            assert(pc_position(name)==rows[i][j]);
        }
    }
    assert(pc_position("RCTL")==XK_Control_R);
    assert(pc_position("SCLK")==XK_Scroll_Lock);
    assert(mc_position_code(XK_Scroll_Lock)==MC_MAP);
    assert(mc_position_code(XK_Insert)==PRO_LK201_HELP);
    pro_mc7004.put(0,PRO_LK201_PWRUP);
    expect(1); expect(2); expect(0); expect(0); expect(PRO_NOCHAR);
    for (i=0;i<26;i++) { tap(XK_a+i); expect(lat[i]); }
    down(XK_Shift_L); tap(XK_h); up(XK_Shift_L); tap(XK_h);
    expect(174); expect(246); expect(179); expect(246);
    pro_mc7004_pc105 = 1;
    for (mode=0;mode<2;mode++) {
        for (i=0;i<10;i++) { tap(XK_0+i); expect(digits[i]); }
        pro_mc7004_lk_digits=1;
        for (i=0;i<10;i++) { tap(XK_0+i); expect(lk[i]); }
        pro_mc7004_lk_digits=0;
        toggle();
    }
    tap(XK_h); down(XK_Shift_R); tap(XK_h); tap(XK_8); tap(XK_semicolon); up(XK_Shift_R);
    expect(246); expect(174); expect(246); expect(179); expect(250); expect(174); expect(250); expect(179);
    tap(XK_Caps_Lock); expect(PRO_NOCHAR);
    tap(XK_comma); tap(XK_period); tap(XK_slash); tap(XK_apostrophe);
    expect(156); expect(148); expect(174); expect(202); expect(179); expect(224);
    down(XK_Shift_L); tap(XK_b); tap(XK_h); tap(XK_slash); up(XK_Shift_L);
    expect(174); expect(232); expect(246); expect(179); expect(202); expect(174); expect(179);
    tap(XK_semicolon); tap(XK_minus); tap(XK_equal);
    expect(174); expect(191); expect(179); expect(174); expect(249); expect(179); expect(249);
    down(XK_Shift_R); tap(XK_comma); tap(XK_period); tap(XK_equal); tap(XK_backslash); up(XK_Shift_R);
    expect(174); expect(179); expect(243); expect(174); expect(179); expect(247); expect(174);
    expect(179); expect(191); expect(174); expect(179); expect(252); expect(174); expect(179);
    down(XK_Control_L); tap(XK_slash); up(XK_Control_L);
    expect(175); expect(174); expect(202); expect(179); expect(175); expect(179);
    down(XK_Shift_L); tap(XK_1); tap(XK_2); tap(XK_7); up(XK_Shift_L);
    expect(174); expect(179); expect(192); expect(174);
    expect(179); expect(237); expect(174); expect(179); expect(219); expect(174); expect(179);
    for(i=0;i<2;i++) {
        down(XK_Shift_L); down(XK_apostrophe);
        if(i) { up(XK_apostrophe); up(XK_Shift_L); }
        else { up(XK_Shift_L); up(XK_apostrophe); }
        tap(XK_h);
        expect(174); expect(179); expect(197); expect(174); expect(179); expect(246);
        expect(PRO_NOCHAR);
    }
    down(XK_Shift_L); down(XK_Shift_R); up(XK_Shift_L); tap(XK_b); up(XK_Shift_R);
    expect(174); expect(232); expect(179);
    down(XK_Control_L); down(XK_Shift_L); tap(XK_a); up(XK_Shift_L); up(XK_Control_L);
    expect(175); expect(174); expect(210); expect(179); expect(175); expect(179);
    expect(PRO_NOCHAR); assert(!pro_mc7004_rus);
    down(XK_Shift_L); down(XK_Control_L); up(XK_Control_L); up(XK_Shift_L);
    expect(174); expect(175); expect(179); expect(174); expect(179); expect(178);
    assert(pro_mc7004_rus);
    /* Standard image, extended image, and unchanged Latin layout. */
    tap(XK_grave); down(XK_Shift_L); tap(XK_3); up(XK_Shift_L);
    expect(215); expect(174); expect(179); expect(203); expect(174); expect(179);
    pro_mc7004_extra = 1;
    tap(XK_grave); down(XK_Shift_R); tap(XK_Cyrillic_io); tap(XK_3); up(XK_Shift_R);
    expect(201); expect(174); expect(201); expect(207); expect(179);
    tap(XK_3); expect(152);
    toggle();
    tap(XK_grave); down(XK_Shift_L); tap(XK_grave); tap(XK_3); up(XK_Shift_L);
    expect(245); expect(174); expect(196); expect(179); expect(203); expect(174); expect(179);
    toggle();
    pro_mc7004_extra = 0;
    tap(XK_bracketright); expect(253);
    tap(XK_Cyrillic_hardsign); expect(253);
    down(XK_Shift_L); tap(XK_bracketright); up(XK_Shift_L);
    expect(174); expect(253); expect(179); expect(PRO_NOCHAR);
    mc_positions[35] = pc_position("AD12");
    down(XK_Shift_R);
    mc_x_event(XK_bracketright,35,1); mc_x_event(XK_bracketright,35,0);
    up(XK_Shift_R);
    expect(174); expect(253); expect(179); expect(PRO_NOCHAR);
    tap(XK_h); tap(XK_bracketleft); down(XK_Shift_L); tap(XK_Cyrillic_ha); up(XK_Shift_L);
    expect(221); expect(246); expect(174); expect(246); expect(179);
    label=pro_mc7004_title("Pro [350]"); assert(!strcmp(label,"Pro [350] [RUS]")); free(label);
    for (i=0;i<26;i++) { tap(XK_a+i); expect(pro_keyboard_lookup_down(XK_a+i)); }
    tap(XK_Caps_Lock); expect(PRO_NOCHAR);
    tap(XK_comma); tap(XK_period); tap(XK_slash); tap(XK_apostrophe);
    expect(232); expect(237); expect(148); expect(251);
    down(XK_Shift_R); tap(XK_comma); tap(XK_period); tap(XK_apostrophe); tap(XK_slash);
    tap(XK_2); up(XK_Shift_R);
    expect(174); expect(232); expect(237); expect(251);
    expect(179); expect(156); expect(174); expect(179); expect(197); expect(174); expect(179);
    mc_positions[61]=pc_position("AB10"); mc_x_event(XK_period,61,1); expect(148);
    tap(XK_Cyrillic_be); tap(XK_Cyrillic_yu); expect(232); expect(237);
    down(XK_Shift_R); mc_focus(0); up(XK_Shift_R); expect(174); expect(179); expect(PRO_NOCHAR);
    toggle();
    down(XK_Control_L); tap(XK_F1); up(XK_Control_L);
    expect(175); expect(179); expect(PRO_LK201_PF1); expect(175); expect(179);
    expect(PRO_NOCHAR);
    down(XK_Control_L); down(XK_Shift_L); tap(XK_F1); up(XK_Shift_L); up(XK_Control_L);
    expect(175); expect(174); expect(179); expect(PRO_LK201_PF1); expect(175);
    expect(174); expect(179); expect(175); expect(179); expect(PRO_NOCHAR);
    tap(XK_bracketleft); tap(XK_bracketright);
    down(XK_Shift_R); tap(XK_bracketleft); tap(XK_bracketright); up(XK_Shift_R);
    expect(230); expect(235); expect(174); expect(252); expect(245); expect(179);
    setenv("MC7004_HARD", "probe", 1);
    pro_mc7004.reset(PRO_SER_KB,0);
    pro_mc7004_lk_digits = 1;
    tap(XK_bracketright);
    for (i=252; i>=245; --i) {
        expect(lk[i/100]); expect(lk[i/10%10]); expect(lk[i%10]);
        expect(212); expect(i); expect(174); expect(i); expect(179);
        expect(212); expect(212);
    }
    expect(PRO_NOCHAR);
    pro_mc7004_lk_digits = 0;
    toggle();
    for (i=252; i>=191;) {
        int j;
        down(XK_bracketright); down(XK_bracketright); up(XK_bracketright);
        for (j=0; j<8 && i>=191; j++, i--) {
            expect(digits[i/100]); expect(digits[i/10%10]); expect(digits[i%10]);
            expect(212); expect(i); expect(174); expect(i); expect(179);
            expect(212); expect(212);
        }
        expect(PRO_NOCHAR);
    }
    setenv("MC7004_HARD", "tail", 1);
    pro_mc7004.reset(PRO_SER_KB,0); toggle();
    for (mode=0; mode<2; mode++) {
        tap(XK_bracketright);
        for (i=255; i>=253; --i) {
            expect(digits[2]); expect(digits[5]); expect(digits[i%10]);
            expect(212); expect(i); expect(174); expect(i); expect(179);
            expect(212); expect(212);
        }
        expect(PRO_NOCHAR);
    }
    down(XK_Shift_R); tap(XK_4); tap(XK_6); tap(XK_7); tap(XK_backslash); up(XK_Shift_R);
    expect(174); expect(191); expect(250); expect(179); expect(202); expect(174); expect(202); expect(179);
    setenv("MC7004_HARD", "243", 1);
    pro_mc7004.reset(PRO_SER_KB,0);
    toggle(); tap(XK_bracketright); expect(243);
    down(XK_Shift_L); tap(XK_bracketright); up(XK_Shift_L);
    expect(174); expect(243); expect(179);
    unsetenv("MC7004_HARD");
    pro_kb_orig=&pro_lk201; pro_lk201_reset(0,0);
    pro_lk201_put(0,PRO_LK201_ID); expect(1); expect(0);
    pro_keyboard_fifo_put(PRO_LK201_SHIFT); pro_keyboard_fifo_put(PRO_LK201_COMMA);
    expect(174); expect(179); expect(201); expect(174); expect(PRO_NOCHAR);
    pro_kb_orig=&pro_mc7004;
    pro_mc7004.reset(0,0);
    for(i=0;i<10000;i++) {
        down(XK_Shift_L); tap(XK_apostrophe); up(XK_Shift_L);
        expect(174); expect(179); expect(197); expect(174); expect(179);
    }
    expect(PRO_NOCHAR);
    menu_test();
    keymap_test();
    printf("OK: %d keyboard checks\n",count);
    return 0;
}
