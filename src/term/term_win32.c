/* Native MC 0585 frontend. GPL-2.0-only. */
#ifdef HAS_WIN32
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../pro_defs.h"
#include "../pro_mc7004.h"
#include "../pro_font.h"
#include "../pro_font_ru.h"
#include "term_gfx.h"

enum {W=1024,H=240,KH=361};
static unsigned pixels[W*(H+KH)], palette[8];
static unsigned char layer[H*W];
static int visible, map_on;
static int fifo[512], rd, wr;
static void emit(int key)
{
    key = pro_menu(key);
    if (key == PRO_NOCHAR || (wr+1)%512 == rd) return;
    fifo[wr] = key;
    wr = (wr+1)%512;
}
static int get_key(void)
{
    int key;
    if (rd == wr) return PRO_NOCHAR;
    key = fifo[rd];
    rd = (rd+1)%512;
    return key;
}
#define K(n) PRO_LK201_##n
/* Set 1 physical positions. Windows input language does not affect them. */
static const int positions[89] = {
    0,K(HOLD),K(1),K(2),K(3),K(4),K(5),K(6),K(7),K(8),K(9),K(0),K(MINUS),K(EQUAL),K(DEL),K(TAB),
    K(Q),K(W),K(E),K(R),K(T),K(Y),K(U),K(I),K(O),K(P),K(LEFTB),K(RIGHTB),K(RETURN),K(CTRL),
    K(A),K(S),K(D),K(F),K(G),K(H),K(J),K(K),K(L),K(SEMI),K(QUOTE),K(TICK),MC_SHIFT_L,K(BACKSL),
    K(Z),K(X),K(C),K(V),K(B),K(N),K(M),K(COMMA),K(PERIOD),K(SLASH),MC_SHIFT_R,0,K(COMPOSE),K(SPACE),K(LOCK),
    K(PRINT),K(SETUP),K(FFOUR),K(BREAK),K(INT),K(RESUME),K(CANCEL),K(MAIN),K(EXIT),K(ESC),
    K(ADDOP),0,K(INSERT),K(UP),K(REMOVE),0,K(LEFT),0,K(RIGHT),0,K(PREV),K(DOWN),K(NEXT),K(HELP),K(SELECT),
    0,0,K(LT),K(BS),K(LF)
};
static void send_position(int key, int down)
{
    if (!key) return;
    if (MC_ACTIVE) pro_mc7004_event(key,down,emit);
    else {
        if (key == MC_SHIFT_L || key == MC_SHIFT_R) key=K(SHIFT);
        if (key == MC_RCTRL) key=K(CTRL);
        if (down) emit(key);
        else if (key == K(CTRL) || key == K(SHIFT)) emit(K(ALLUPS));
    }
}
static void toggle_menu(void)
{
    if (pro_menu_is_open()) pro_menu(K(HOLD));
    else {
        pro_menu(K(CTRL));
        pro_menu(K(HOLD));
        pro_menu(K(ALLUPS));
    }
}
static void noop(void) {}
static void overlay_on(void) { memset(layer,0,sizeof layer); visible=1; }
static void overlay_off(void) { visible=0; }
static void print_cells(int x,int y,int invert,int font,char *s)
{
    int a,b;
    if (x<0 || y<0 || y>=H/10) return;
    for (;*s && x<W/12;s++,x++) for (b=0;b<10;b++) {
        unsigned bits=menu_font_row(font,(unsigned char)*s,b);
        for (a=0;a<12;a++) {
            unsigned char *cell=&layer[(y*10+b)*W+x*12+a];
            if (invert) *cell=(*cell==1)?2:1;
            else *cell=(bits & (2048>>a))?2:1;
        }
    }
}
static void set_color(int i,int rgb)
{
    double gamma=pro_screen_gamma>0?10.0/pro_screen_gamma:1.0;
    unsigned r=255*pow(((rgb>>5)&7)/7.0,gamma);
    unsigned g=255*pow(((rgb>>2)&7)/7.0,gamma);
    unsigned b=255*pow((rgb&3)/3.0,gamma);
    palette[i&7]=(r<<16)|(g<<8)|b;
}
static void render(void)
{
    static const unsigned basic[]={0,0xff0000,0xff00,0xffff00,0xff,0xff00ff,0xffff,0xffffff};
    const unsigned *lut=(pro_vid_csr & PRO_VID_CME)?palette:basic;
    int blank=(pro_vid_p1c & PRO_VID_P1_HRS)==PRO_VID_P1_OFF;
    int p,j;
    for(p=0;p<W*H;p+=16) {
        int addr=vmem(p>>4);
        unsigned r=PRO_VRAM[0][addr],g=PRO_VRAM[1][addr],b=PRO_VRAM[2][addr];
        for(j=0;j<16;j++,r>>=1,g>>=1,b>>=1) {
            unsigned c=blank?0:lut[(r&1)|((g&1)<<1)|((b&1)<<2)];
            if (visible && layer[p+j]) {
                unsigned t=pro_menu_transparency;
                c=layer[p+j]==2?0xffffff:
                  (((c>>16)*t/100)<<16)|((((c>>8)&255)*t/100)<<8)|((c&255)*t/100);
            }
            pixels[p+j]=c;
        }
    }
}
static int read_map(void)
{
    FILE *fp=fopen("doc/mc7004-keymap.ppm","rb");
    int i;
    char header[16];
    if (!fp) return 0;
    if (fread(header,1,16,fp)!=16 || memcmp(header,"P6\n1024 361\n255\n",16)) {fclose(fp);return 0;}
    for(i=W*H;i<W*(H+KH);i++) {
        unsigned char rgb[3];
        if (fread(rgb,1,3,fp)!=3) {fclose(fp);return 0;}
        pixels[i]=(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
    }
    fclose(fp);
    return 1;
}

/* The GUI owns the keyboard. SIMH's terminal and Unix serial backends are omitted. */
int sim_int_char=5,pro_lp_workaround;
char *pro_serial_devname[4];
struct sercall pro_serial={pro_null_get,pro_null_put,pro_null_ctrl_get,pro_null_ctrl_put,pro_null_reset,pro_null_exit};
int ttclose(void){return 0;}
int ttcmdstate(void){return 0;}
int ttrunstate(void){return 0;}
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
static HWND window;
static HANDLE timer;
static LARGE_INTEGER frequency;
static int map_loaded;
static ULONGLONG next_frame;
static long long ticks(void)
{
    LARGE_INTEGER n;
    QueryPerformanceCounter(&n);
    return (n.QuadPart/frequency.QuadPart)*1000000000LL+
           (n.QuadPart%frequency.QuadPart)*1000000000LL/frequency.QuadPart;
}
void win_pace(long long *deadline,int kips)
{
    long long now=ticks(),delay;
    LARGE_INTEGER due;
    if (!*deadline || now-*deadline>10000000) {*deadline=now;return;}
    *deadline+=PRO_SPEED_BATCH*1000000LL/kips;
    delay=*deadline-now;
    if (delay<10000) return;
    due.QuadPart=-(delay/100);
    if (timer && SetWaitableTimer(timer,&due,0,NULL,NULL,FALSE))
        WaitForSingleObject(timer,INFINITE);
    else Sleep((DWORD)((delay+999999)/1000000));
}
static void fail(const wchar_t *msg)
{
    MessageBoxW(NULL,msg,L"Xhomer MC 0585",MB_ICONERROR);exit(1);
}
int ttinit(void)
{
    wchar_t path[32768],*slash;
    HANDLE lock;
    if (!GetModuleFileNameW(NULL,path,32768) || !(slash=wcsrchr(path,L'\\'))) return 1;
    *slash=0;
    if (!SetCurrentDirectoryW(path)) fail(L"Не удалось открыть каталог Xhomer.");
    lock=CreateFileW(L".xhomer-mc0585.lock",GENERIC_WRITE,0,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,NULL);
    if (lock==INVALID_HANDLE_VALUE) fail(L"Xhomer уже запущен или каталог недоступен для записи.");
    if (GetFileAttributesW(L"xhomer.cfg")==INVALID_FILE_ATTRIBUTES)
        fail(L"Распакуйте архив целиком. Файл xhomer.cfg не найден.");
    SetProcessDPIAware();
    QueryPerformanceFrequency(&frequency);
    timer=CreateWaitableTimerExW(NULL,NULL,2,TIMER_ALL_ACCESS);
    if (!timer) timer=CreateWaitableTimerW(NULL,FALSE,NULL);
    return 0;
}
static void draw(HDC dc)
{
    RECT rect;
    BITMAPINFO bmi={0};
    int w,h,dh;
    GetClientRect(window,&rect);
    w=rect.right;h=rect.bottom;
    if (!w || !h) return;
    dh=map_on?MulDiv(h,H*pro_screen_window_scale,H*pro_screen_window_scale+KH):h;
    bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth=W;
    bmi.bmiHeader.biHeight=-H;
    bmi.bmiHeader.biPlanes=1;
    bmi.bmiHeader.biBitCount=32;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,0,0,w,dh,0,0,W,H,pixels,&bmi,DIB_RGB_COLORS,SRCCOPY);
    if (map_on) {
        bmi.bmiHeader.biHeight=-KH;
        StretchDIBits(dc,0,dh,w,h-dh,0,0,W,KH,pixels+W*H,&bmi,DIB_RGB_COLORS,SRCCOPY);
    }
}
static void fit(void)
{
    RECT area,box={0,0,W,H*pro_screen_window_scale+(map_on?KH:0)};
    int x,y,w,h;
    if (pro_screen_full) return;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    AdjustWindowRect(&box,WS_OVERLAPPEDWINDOW,FALSE);
    w=min(box.right-box.left,area.right-area.left);
    h=min(box.bottom-box.top,area.bottom-area.top);
    x=min(max(area.left,pro_window_x),area.right-w);
    y=min(max(area.top,pro_window_y),area.bottom-h);
    SetWindowPos(window,NULL,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
}
static void key_event(WPARAM vk,LPARAM l,int down)
{
    int sc=(l>>16)&255, ext=(l>>24)&1, repeat=down && (l&(1L<<30));
    int k=sc<89?positions[sc]:0;
    switch(vk) {
    case VK_F12:
        if (down && !repeat) toggle_menu();
        return;
    case VK_SCROLL:
        if (down && !repeat) {
            if (!map_loaded) map_loaded=read_map();
            if (map_loaded) {map_on=!map_on;fit();}
        }
        return;
    case VK_ADD: case VK_SUBTRACT: case VK_MULTIPLY: case VK_DIVIDE:
        if (!down || repeat) return;
        if (vk==VK_MULTIPLY) pro_speed_set("max");
        else if (vk==VK_DIVIDE) pro_speed_set("1");
        else pro_speed_step(vk==VK_ADD?1:-1);
        pro_menu_speed_changed();
        return;
    case VK_PAUSE: k=K(DO);break;
    case VK_CONTROL: k=ext?MC_RCTRL:K(CTRL);break;
    case VK_INSERT: k=K(HELP);break;
    case VK_ESCAPE: k=K(HOLD);break;
    }
    if (repeat && (k==K(HOLD)||k==K(RETURN)||k==K(DO))) return;
    send_position(k,down);
}
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)
{
    switch(msg) {
    case WM_CLOSE: pro_exit();return 0;
    case WM_KILLFOCUS:
        if (MC_ACTIVE) pro_mc7004_focus(0,0,0,emit);
        else emit(K(ALLUPS));
        return 0;
    case WM_SYSKEYDOWN: case WM_SYSKEYUP:
        if (wp==VK_F10) {key_event(wp,lp,msg==WM_SYSKEYDOWN);return 0;}
        break;
    case WM_KEYUP: case WM_KEYDOWN:
        key_event(wp,lp,msg==WM_KEYDOWN);return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(hwnd,&ps);
        if (window) draw(dc);
        EndPaint(hwnd,&ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
static int open_screen(void)
{
    WNDCLASSW wc={0};
    wc.hInstance=GetModuleHandleW(NULL);
    wc.lpfnWndProc=proc;
    wc.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));
    wc.lpszClassName=L"XhomerMC0585";
    RegisterClassW(&wc);
    window=CreateWindowW(wc.lpszClassName,L"Xhomer MC 0585",
        pro_screen_full?WS_POPUP:WS_OVERLAPPEDWINDOW,0,0,GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),NULL,NULL,wc.hInstance,NULL);
    if (!window) fail(L"Не удалось создать окно Xhomer.");
    fit();ShowWindow(window,SW_SHOW);
    return PRO_SUCCESS;
}
static void close_screen(void)
{
    if(window) {DestroyWindow(window);window=NULL;}
}
static void refresh(void)
{
    MSG msg;
    char title[128],speed[24];
    ULONGLONG now=GetTickCount64();
    if (now<next_frame) return;
    next_frame=now+16;
    while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) DispatchMessageW(&msg);
    if (!window || IsIconic(window)) return;
    render();
    strcpy(speed,"MAX");
    if(pro_speed_kips) snprintf(speed,sizeof speed,"%.1f MIPS",pro_speed_kips/1000.0);
    snprintf(title,sizeof title,"Xhomer MC 0585 %s  [%s]  [%s]  F12 - Menu",PRO_VERSION,
             pro_mc7004_rus?"RUS":"LAT",speed);
    SetWindowTextA(window,title);
    InvalidateRect(window,NULL,FALSE);
    UpdateWindow(window);
}
#else
#include "win32_smoke.inc"
#endif
static void volume(int n) {(void)n;}
static void title_stub(char *s) {(void)s;}
pro_gfx_driver_t pro_win32_driver={
    {"Windows GDI"},noop,get_key,noop,noop,noop,noop,noop,volume,
    overlay_on,overlay_off,print_cells,open_screen,close_screen,title_stub,refresh,
    noop,noop,noop,set_color
};
#endif
