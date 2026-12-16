/* Native Mac OS 9 QuickDraw + WaitNextEvent SDL 1.2 shim for The Power 9.
 * Also compiles cleanly as a headless stub on Linux/host for unit tests. */
#include "SDL/SDL.h"
#include "SDL/SDL_audio.h"
#include "SDL/SDL_syswm.h"

#include <stdlib.h>
#include <string.h>

static SDL_PixelFormat g_fmt = {
    32, 4,
    0, 0, 0, 8,
    16, 8, 0, 24,
    0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0x00000000u
};
static SDL_Surface g_surf;
static SDL_VideoInfo g_vinfo = { 800, 600 };

#ifdef MACOS9
#include <Multiverse.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

#include "core/core.h"
#include "net/net.h"
#include "net/roots.h"
#include "platform/macos9/appearance.h"
#include "platform/macos9/clock_mac.h"
#include "platform/macos9/entropy.h"
#include "platform/macos9/net_ot.h"
#include "mac9_net.h"
#include "updater.h"
#include "version.h"

static const unsigned char kEmbeddedRoots[] = {
#embed "../../../assets/aura-roots.bin"
};

int mkdir(const char *path, mode_t mode)
{
    (void)mode;
    if (!path || !path[0])
        return -1;
    Str255 ps;
    size_t n = strlen(path);
    if (n > 255)
        n = 255;
    ps[0] = (unsigned char)n;
    memcpy(ps + 1, path, n);
    long dir_id = 0;
    OSErr err = DirCreate(0, 0, ps, &dir_id);
    return (err == noErr || err == dupFNErr) ? 0 : -1;
}

int chdir(const char *path)
{
    (void)path;
    return 0;
}

int clock_gettime(clockid_t clk_id, struct timespec *tp)
{
    (void)clk_id;
    if (!tp)
        return -1;
    unsigned long ticks = TickCount();
    tp->tv_sec = (time_t)(ticks / 60UL);
    tp->tv_nsec = (long)((ticks % 60UL) * 16666667UL);
    return 0;
}

enum {
    kMenuApple = 128,
    kMenuFile = 129,
    kFileUpdate = 1,
    kFileVersions = 2,
    kFileQuit = 4
};

static WindowPtr g_win = NULL;
static GWorldPtr g_gw = NULL;
static int g_gw_depth = 32;
static int g_w = 0, g_h = 0;
static int g_inited = 0;
static int g_quit_queued = 0;
static int g_mouse_x = 0, g_mouse_y = 0;
static unsigned long g_last_wne_tick = 0;
static unsigned long g_last_net_tick = 0;

static AuMacEntropy *g_entropy = NULL;
static AuOtNet *g_ot = NULL;
static AuNet *g_net = NULL;
static AuRootStore *g_roots = NULL;
static bool g_updater_running = true;

static void to_pstr(const char *s, Str255 out)
{
    if (!s) {
        out[0] = 0;
        return;
    }
    size_t n = strlen(s);
    if (n > 255)
        n = 255;
    out[0] = (unsigned char)n;
    if (n > 0)
        memcpy(out + 1, s, n);
}

typedef unsigned char MacKeyMap[16];
extern pascal void GetKeys(MacKeyMap theKeys);

static int keymap_down(const MacKeyMap km, int keycode)
{
    return (km[keycode >> 3] & (1u << (keycode & 7))) != 0;
}

static SDLMod read_mac_mods(void)
{
    MacKeyMap km;
    GetKeys(km);
    unsigned m = 0;
    if (keymap_down(km, 56) || keymap_down(km, 60))
        m |= KMOD_LSHIFT;
    if (keymap_down(km, 59) || keymap_down(km, 62))
        m |= KMOD_LCTRL;
    if (keymap_down(km, 58) || keymap_down(km, 61))
        m |= KMOD_LALT;
    if (keymap_down(km, 57))
        m |= KMOD_CAPS;
    return (SDLMod)m;
}

static SDLKey map_mac_key(unsigned char ch, int keycode)
{
    switch (keycode) {
    case 0x33: return SDLK_BACKSPACE;
    case 0x75: return SDLK_DELETE;
    case 0x30: return SDLK_TAB;
    case 0x24:
    case 0x4C: return SDLK_RETURN;
    case 0x35: return SDLK_ESCAPE;
    case 0x31: return SDLK_SPACE;
    case 0x7E: return SDLK_UP;
    case 0x7D: return SDLK_DOWN;
    case 0x7B: return SDLK_LEFT;
    case 0x7C: return SDLK_RIGHT;
    case 0x73: return SDLK_HOME;
    case 0x77: return SDLK_END;
    case 0x72: return SDLK_INSERT;
    case 0x7A: return SDLK_F1;
    case 0x78: return SDLK_F2;
    case 0x63: return SDLK_F3;
    case 0x76: return SDLK_F4;
    case 0x60: return SDLK_F5;
    case 0x61: return SDLK_F6;
    case 0x62: return SDLK_F7;
    case 0x64: return SDLK_F8;
    case 0x65: return SDLK_F9;
    case 0x6D: return SDLK_F10;
    case 0x67: return SDLK_F11;
    case 0x6F: return SDLK_F12;
    default: break;
    }
    if (ch >= 'A' && ch <= 'Z')
        return (SDLKey)(SDLK_a + (ch - 'A'));
    if (ch >= 'a' && ch <= 'z')
        return (SDLKey)ch;
    if (ch >= '0' && ch <= '9')
        return (SDLKey)ch;
    switch (ch) {
    case '+':
    case '=': return SDLK_PLUS;
    case '-':
    case '_': return SDLK_MINUS;
    case '[':
    case '{': return SDLK_LEFTBRACKET;
    case ']':
    case '}': return SDLK_RIGHTBRACKET;
    case ';':
    case ':': return SDLK_SEMICOLON;
    case '`':
    case '~': return SDLK_BACKQUOTE;
    case ' ': return SDLK_SPACE;
    case '\r':
    case '\n': return SDLK_RETURN;
    case 0x1B: return SDLK_ESCAPE;
    case 0x08: return SDLK_BACKSPACE;
    case 0x09: return SDLK_TAB;
    default: break;
    }
    return SDLK_UNKNOWN;
}

static void handle_menu(long choice)
{
    short menu = (short)((choice >> 16) & 0xFFFF);
    short item = (short)(choice & 0xFFFF);
    if (menu == kMenuApple) {
        if (item == 1) {
            Str255 vp;
            to_pstr(PWR9_VERSION, vp);
            ParamText(vp, (ConstStr255Param) "\p", (ConstStr255Param) "\p", (ConstStr255Param) "\p");
            InitCursor();
            Alert(138, NULL);
        } else {
            Str255 da;
            GetMenuItemText(GetMenuHandle(kMenuApple), item, da);
            OpenDeskAcc(da);
        }
    } else if (menu == kMenuFile) {
        if (item == kFileUpdate)
            updater_check_now();
        else if (item == kFileVersions)
            updater_open_versions();
        else if (item == kFileQuit)
            g_quit_queued = 1;
    }
    HiliteMenu(0);
}

static void on_aura_oom(size_t bytes)
{
    char buf[32];
    Str255 p;
    snprintf(buf, sizeof buf, "%lu", (unsigned long)bytes);
    to_pstr(buf, p);
    ParamText(p, (ConstStr255Param) "\p", (ConstStr255Param) "\p", (ConstStr255Param) "\p");
    InitCursor();
    StopAlert(130, NULL);
    ExitToShell();
}

static void init_network(void)
{
    g_entropy = au_mac_entropy_new();
    long err = 0;
    g_ot = au_ot_net_new(g_entropy, &err);
    if (!g_ot)
        return;
    g_net = au_net_new(au_ot_net_ops(g_ot));
    char rerr[128] = {0};
    g_roots = au_roots_load(kEmbeddedRoots, sizeof kEmbeddedRoots, rerr, sizeof rerr);
    if (g_roots)
        au_net_set_roots(g_net, g_roots);
    g_updater_running = true;
    if (g_net)
        updater_init(g_net, &g_updater_running, true, NULL);
}

AuNet *mac9_get_net(void) { return g_net; }

void mac9_net_pump(void)
{
    if (g_entropy)
        au_mac_entropy_idle(g_entropy);
    if (g_net)
        au_net_pump(g_net);
    if (g_ot)
        au_ot_net_idle(g_ot);
    updater_idle();
    if (!g_updater_running)
        g_quit_queued = 1;
}

static void free_video(void)
{
    if (g_gw) {
        DisposeGWorld(g_gw);
        g_gw = NULL;
    }
    if (g_win) {
        DisposeWindow(g_win);
        g_win = NULL;
    }
    g_surf.pixels = NULL;
}

static void blit_gworld(void)
{
    if (!g_win || !g_gw)
        return;
    PixMapHandle pm = GetGWorldPixMap(g_gw);
    GrafPtr saved;
    GetPort(&saved);
    SetPort((GrafPtr)g_win);
    ForeColor(blackColor);
    BackColor(whiteColor);
    Rect src_r = {0, 0, (short)g_h, (short)g_w};
    Rect dst_r = ((GrafPtr)g_win)->portRect;
    CopyBits((BitMap *)*pm, &((GrafPtr)g_win)->portBits, &src_r, &dst_r, srcCopy, NULL);
    SetPort(saved);
}

void mac9_blit_rgb32(const Uint32 *src, int src_pitch, int x, int y, int w, int h, int scale)
{
    if (!g_win || !g_gw || !src || w <= 0 || h <= 0)
        return;
    if (scale < 1)
        scale = 1;
    if (x < 0 || y < 0)
        return;
    int max_w = g_w / scale;
    int max_h = g_h / scale;
    if (x + w > max_w)
        w = max_w - x;
    if (y + h > max_h)
        h = max_h - y;
    if (w <= 0 || h <= 0)
        return;

    PixMapHandle pm = GetGWorldPixMap(g_gw);
    int row_bytes = (**pm).rowBytes & 0x3FFF;
    unsigned char *base = (unsigned char *)GetPixBaseAddr(pm);

    if (g_gw_depth == 32) {
        if (x == 0 && w == src_pitch && row_bytes == w * 4) {
            memcpy(base + (size_t)y * (size_t)row_bytes, src, (size_t)w * (size_t)h * 4u);
        } else {
            size_t row_cp = (size_t)w * 4u;
            for (int j = 0; j < h; j++) {
                memcpy(base + (size_t)(y + j) * (size_t)row_bytes + (size_t)x * 4u,
                       src + (size_t)j * (size_t)src_pitch, row_cp);
            }
        }
    } else if (g_gw_depth == 16) {
        /* Single fused xRGB8888 -> Mac RGB555 pass writing 2 pixels per 32-bit store. */
        int dst_stride = row_bytes >> 1;
        int w4 = w & ~3;
        for (int j = 0; j < h; j++) {
            const Uint32 *s = src + (size_t)j * (size_t)src_pitch;
            Uint16 *d = (Uint16 *)base + (size_t)(y + j) * (size_t)dst_stride + x;
            int i = 0;
            if ((((uintptr_t)d) & 3u) == 0) {
                Uint32 *d32 = (Uint32 *)d;
                for (; i < w4; i += 4) {
                    Uint32 p0 = s[i];
                    Uint32 p1 = s[i + 1];
                    Uint32 p2 = s[i + 2];
                    Uint32 p3 = s[i + 3];
                    Uint32 q0 = ((p0 >> 9) & 0x7C00u) | ((p0 >> 6) & 0x03E0u) | ((p0 >> 3) & 0x001Fu);
                    Uint32 q1 = ((p1 >> 9) & 0x7C00u) | ((p1 >> 6) & 0x03E0u) | ((p1 >> 3) & 0x001Fu);
                    Uint32 q2 = ((p2 >> 9) & 0x7C00u) | ((p2 >> 6) & 0x03E0u) | ((p2 >> 3) & 0x001Fu);
                    Uint32 q3 = ((p3 >> 9) & 0x7C00u) | ((p3 >> 6) & 0x03E0u) | ((p3 >> 3) & 0x001Fu);
                    d32[i >> 1] = (q0 << 16) | q1;
                    d32[(i >> 1) + 1] = (q2 << 16) | q3;
                }
            }
            for (; i < w; i++) {
                Uint32 p = s[i];
                d[i] = (Uint16)(((p >> 9) & 0x7C00u) | ((p >> 6) & 0x03E0u) | ((p >> 3) & 0x001Fu));
            }
        }
    }

    GrafPtr saved;
    GetPort(&saved);
    SetPort((GrafPtr)g_win);
    ForeColor(blackColor);
    BackColor(whiteColor);
    Rect src_r = {(short)y, (short)x, (short)(y + h), (short)(x + w)};
    Rect dst_r = {(short)(y * scale), (short)(x * scale), (short)((y + h) * scale), (short)((x + w) * scale)};
    CopyBits((BitMap *)*pm, &((GrafPtr)g_win)->portBits, &src_r, &dst_r, srcCopy, NULL);
    SetPort(saved);
}

int SDL_Init(Uint32 flags)
{
    (void)flags;
    if (g_inited)
        return 0;
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    RegisterAppearanceClient();
    au_set_oom_handler(on_aura_oom);

    Handle mbar = GetNewMBar(128);
    if (mbar) {
        SetMenuBar(mbar);
        AppendResMenu(GetMenuHandle(kMenuApple), 'DRVR');
        DrawMenuBar();
    }

    init_network();

    Rect sr = qd.screenBits.bounds;
    g_vinfo.current_w = sr.right - sr.left;
    g_vinfo.current_h = sr.bottom - sr.top;
    g_inited = 1;
    return 0;
}

void SDL_Quit(void)
{
    updater_shutdown();
    if (g_net) {
        au_net_free(g_net);
        g_net = NULL;
    }
    if (g_roots) {
        au_roots_free(g_roots);
        g_roots = NULL;
    }
    if (g_ot) {
        au_ot_net_free(g_ot);
        g_ot = NULL;
    }
    if (g_entropy) {
        au_mac_entropy_free(g_entropy);
        g_entropy = NULL;
    }
    free_video();
    UnregisterAppearanceClient();
    updater_finish_relaunch();
}

void mac9_oom_alert(void)
{
    if (!g_inited)
        SDL_Init(SDL_INIT_VIDEO);
    InitCursor();
    Alert(140, NULL);
}

const char *SDL_GetError(void) { return "Mac OS 9 QuickDraw error"; }
const SDL_VideoInfo *SDL_GetVideoInfo(void) { return &g_vinfo; }

SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags)
{
    (void)bpp;
    (void)flags;
    if (!g_inited)
        SDL_Init(SDL_INIT_VIDEO);
    free_video();

    Rect sr = qd.screenBits.bounds;
    short left = (short)((sr.left + sr.right - width) / 2);
    short top = (short)((sr.top + sr.bottom - height) / 2);
    if (top < 44) top = 44;
    if (left < 4) left = 4;
    Rect wr = {top, left, (short)(top + height), (short)(left + width)};

    g_win = NewCWindow(NULL, &wr, (ConstStr255Param) "\pThe Power 9", true, noGrowDocProc,
                       (WindowPtr)-1, true, 0);
    if (!g_win)
        return NULL;

    /* Create screen-device-matched GWorld (depth 0 + GetMainDevice) so QuickDraw
     * hits the ATI Rage 2D hardware BitBlt fast path with zero color translation. */
    Rect gr = {0, 0, (short)height, (short)width};
    GDHandle main_dev = GetMainDevice();
    QDErr qerr = NewGWorld(&g_gw, 0, &gr, NULL, main_dev, useTempMem);
    if (qerr != noErr || !g_gw)
        qerr = NewGWorld(&g_gw, 0, &gr, NULL, main_dev, 0);
    if (qerr != noErr || !g_gw)
        qerr = NewGWorld(&g_gw, 32, &gr, NULL, NULL, 0);
    if (qerr != noErr || !g_gw) {
        free_video();
        return NULL;
    }
    PixMapHandle pm = GetGWorldPixMap(g_gw);
    LockPixels(pm);
    g_gw_depth = (**pm).pixelSize;
    if (g_gw_depth != 16 && g_gw_depth != 32) {
        DisposeGWorld(g_gw);
        g_gw = NULL;
        g_gw_depth = 32;
        if (NewGWorld(&g_gw, 32, &gr, NULL, NULL, 0) != noErr || !g_gw) {
            free_video();
            return NULL;
        }
        pm = GetGWorldPixMap(g_gw);
        LockPixels(pm);
    }

    g_w = width;
    g_h = height;
    g_surf.flags = SDL_SWSURFACE;
    g_surf.format = &g_fmt;
    g_surf.w = width;
    g_surf.h = height;
    g_surf.pixels = GetPixBaseAddr(pm);
    g_surf.pitch = (Uint16)((**pm).rowBytes & 0x3FFF);
    return &g_surf;
}

void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h)
{
    (void)screen; (void)x; (void)y; (void)w; (void)h;
    blit_gworld();
}

void SDL_WM_SetCaption(const char *title, const char *icon)
{
    (void)icon;
    if (!g_win || !title)
        return;
    Str255 ps;
    to_pstr(title, ps);
    SetWTitle(g_win, ps);
}

int SDL_PollEvent(SDL_Event *event)
{
    if (!event)
        return 0;
    unsigned long now = TickCount();
    bool net_active = updater_busy() || (g_net && au_net_active(g_net) > 0);
    if (net_active || (unsigned long)(now - g_last_net_tick) >= 30UL) {
        g_last_net_tick = now;
        mac9_net_pump();
    }
    if (g_quit_queued) {
        g_quit_queued = 0;
        memset(event, 0, sizeof *event);
        event->type = SDL_QUIT;
        return 1;
    }

    EventRecord ev;
    /* Avoid per-frame WaitNextEvent Process Manager yields when no event is queued;
     * still yield cooperatively at ~30 Hz (every 2 ticks) or whenever an event waits. */
    if (!EventAvail(everyEvent, &ev) && !net_active && (unsigned long)(now - g_last_wne_tick) < 2UL)
        return 0;
    g_last_wne_tick = now;

    while (WaitNextEvent(everyEvent, &ev, 0L, NULL)) {
        if (g_entropy)
            au_mac_entropy_event(g_entropy, &ev);
        if (updater_handle_event(&ev))
            continue;
        switch (ev.what) {
        case mouseDown: {
            WindowPtr hw = NULL;
            short part = FindWindow(ev.where, &hw);
            if (part == inMenuBar) {
                handle_menu(MenuSelect(ev.where));
                if (g_quit_queued) {
                    g_quit_queued = 0;
                    memset(event, 0, sizeof *event);
                    event->type = SDL_QUIT;
                    return 1;
                }
                continue;
            }
            if (part == inSysWindow) {
                SystemClick(&ev, hw);
                continue;
            }
            if (hw != g_win)
                continue;
            if (FrontWindow() != g_win) {
                SelectWindow(g_win);
                continue;
            }
            if (part == inDrag) {
                Rect lim = qd.screenBits.bounds;
                InsetRect(&lim, 4, 4);
                DragWindow(g_win, ev.where, &lim);
                continue;
            }
            if (part == inGoAway) {
                if (TrackGoAway(g_win, ev.where)) {
                    memset(event, 0, sizeof *event);
                    event->type = SDL_QUIT;
                    return 1;
                }
                continue;
            }
            if (part == inContent) {
                GrafPtr saved;
                GetPort(&saved);
                SetPort((GrafPtr)g_win);
                Point pt = ev.where;
                GlobalToLocal(&pt);
                SetPort(saved);
                g_mouse_x = pt.h;
                g_mouse_y = pt.v;
                memset(event, 0, sizeof *event);
                event->type = SDL_MOUSEBUTTONDOWN;
                event->button.x = (Uint16)(pt.h < 0 ? 0 : pt.h);
                event->button.y = (Uint16)(pt.v < 0 ? 0 : pt.v);
                if (ev.modifiers & cmdKey)
                    event->button.button = SDL_BUTTON_RIGHT;
                else if (ev.modifiers & optionKey)
                    event->button.button = SDL_BUTTON_MIDDLE;
                else
                    event->button.button = SDL_BUTTON_LEFT;
                return 1;
            }
            break;
        }
        case keyDown:
        case autoKey: {
            unsigned char ch = (unsigned char)(ev.message & charCodeMask);
            int kc = (int)((ev.message >> 8) & 0xFF);
            if (ev.modifiers & cmdKey) {
                handle_menu(MenuKey((short)ch));
                if (g_quit_queued) {
                    g_quit_queued = 0;
                    memset(event, 0, sizeof *event);
                    event->type = SDL_QUIT;
                    return 1;
                }
                continue;
            }
            SDLKey sym = map_mac_key(ch, kc);
            memset(event, 0, sizeof *event);
            event->type = SDL_KEYDOWN;
            event->key.keysym.scancode = (Uint8)kc;
            event->key.keysym.sym = sym;
            event->key.keysym.mod = read_mac_mods();
            event->key.keysym.unicode = (ch >= 0x20 && ch < 0x7F) ? (Uint16)ch : 0;
            return 1;
        }
        case keyUp: {
            unsigned char ch = (unsigned char)(ev.message & charCodeMask);
            int kc = (int)((ev.message >> 8) & 0xFF);
            memset(event, 0, sizeof *event);
            event->type = SDL_KEYUP;
            event->key.keysym.scancode = (Uint8)kc;
            event->key.keysym.sym = map_mac_key(ch, kc);
            event->key.keysym.mod = read_mac_mods();
            return 1;
        }
        case updateEvt:
            if ((WindowPtr)ev.message == g_win) {
                BeginUpdate(g_win);
                blit_gworld();
                EndUpdate(g_win);
            }
            break;
        default:
            break;
        }
    }
    return 0;
}

Uint8 SDL_GetMouseState(int *x, int *y)
{
    if (g_win) {
        GrafPtr saved;
        GetPort(&saved);
        SetPort((GrafPtr)g_win);
        Point pt;
        GetMouse(&pt);
        SetPort(saved);
        if (pt.h < 0) pt.h = 0;
        if (pt.v < 0) pt.v = 0;
        if (g_w > 0 && pt.h >= g_w) pt.h = (short)(g_w - 1);
        if (g_h > 0 && pt.v >= g_h) pt.v = (short)(g_h - 1);
        g_mouse_x = pt.h;
        g_mouse_y = pt.v;
    }
    if (x) *x = g_mouse_x;
    if (y) *y = g_mouse_y;

    if (g_win && FrontWindow() == g_win && Button()) {
        MacKeyMap km;
        GetKeys(km);
        if (keymap_down(km, 55)) /* Command key -> Right-click */
            return (Uint8)SDL_BUTTON(SDL_BUTTON_RIGHT);
        if (keymap_down(km, 58) || keymap_down(km, 61)) /* Option key -> Middle-click */
            return (Uint8)SDL_BUTTON(SDL_BUTTON_MIDDLE);
        return (Uint8)SDL_BUTTON(SDL_BUTTON_LEFT);
    }
    return 0;
}

SDLMod SDL_GetModState(void) { return read_mac_mods(); }

Uint32 SDL_GetTicks(void)
{
    return (Uint32)(((uint64_t)TickCount() * 1000ULL) / 60ULL);
}

void SDL_Delay(Uint32 ms)
{
    if (ms < 16)
        return;
    unsigned long ticks = (unsigned long)((ms + 15u) / 16u);
    unsigned long target = TickCount() + ticks;
    EventRecord ev;
    while (TickCount() < target)
        (void)WaitNextEvent(0, &ev, 1L, NULL);
}

#else /* Headless host stub for Linux/CI unit tests */

static Uint32 *g_host_pix = NULL;

int SDL_Init(Uint32 flags) { (void)flags; return 0; }
void SDL_Quit(void) { free(g_host_pix); g_host_pix = NULL; }
const char *SDL_GetError(void) { return "headless"; }
const SDL_VideoInfo *SDL_GetVideoInfo(void) { return &g_vinfo; }

SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags)
{
    (void)bpp; (void)flags;
    free(g_host_pix);
    g_host_pix = (Uint32 *)calloc((size_t)width * (size_t)height, sizeof(Uint32));
    g_surf.flags = SDL_SWSURFACE;
    g_surf.format = &g_fmt;
    g_surf.w = width;
    g_surf.h = height;
    g_surf.pitch = (Uint16)(width * 4);
    g_surf.pixels = g_host_pix;
    return &g_surf;
}

void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h)
{
    (void)screen; (void)x; (void)y; (void)w; (void)h;
}

void SDL_WM_SetCaption(const char *title, const char *icon) { (void)title; (void)icon; }
int SDL_PollEvent(SDL_Event *event) { (void)event; return 0; }
Uint8 SDL_GetMouseState(int *x, int *y) { if (x) *x = 0; if (y) *y = 0; return 0; }
SDLMod SDL_GetModState(void) { return KMOD_NONE; }
Uint32 SDL_GetTicks(void) { return 0; }
void SDL_Delay(Uint32 ms) { (void)ms; }

#endif

/* Shared helpers */
SDL_Surface *SDL_CreateRGBSurfaceFrom(void *pixels, int width, int height, int depth, int pitch,
                                      Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask)
{
    (void)pixels; (void)width; (void)height; (void)depth; (void)pitch;
    (void)Rmask; (void)Gmask; (void)Bmask; (void)Amask;
    return NULL;
}

void SDL_FreeSurface(SDL_Surface *surface) { (void)surface; }
int SDL_LockSurface(SDL_Surface *surface) { (void)surface; return 0; }
void SDL_UnlockSurface(SDL_Surface *surface) { (void)surface; }

Uint32 SDL_MapRGB(const SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b)
{
    (void)fmt;
    return ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
}

void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask) { (void)icon; (void)mask; }
int SDL_EnableKeyRepeat(int delay, int interval) { (void)delay; (void)interval; return 0; }
int SDL_EnableUNICODE(int enable) { (void)enable; return 0; }
Uint8 SDL_EventState(Uint8 type, int state) { (void)type; (void)state; return 0; }
int SDL_GetWMInfo(SDL_SysWMinfo *info) { (void)info; return 0; }

/* Audio stubs (TPT v83 only uses optional sound effects) */
int SDL_OpenAudio(SDL_AudioSpec *desired, SDL_AudioSpec *obtained) { (void)desired; (void)obtained; return -1; }
void SDL_CloseAudio(void) {}
void SDL_PauseAudio(int pause_on) { (void)pause_on; }
void SDL_LockAudio(void) {}
void SDL_UnlockAudio(void) {}
SDL_AudioSpec *SDL_LoadWAV(const char *file, SDL_AudioSpec *spec, Uint8 **audio_buf, Uint32 *audio_len)
{
    (void)file; (void)spec; (void)audio_buf; (void)audio_len;
    return NULL;
}
void SDL_FreeWAV(Uint8 *audio_buf) { (void)audio_buf; }
int SDL_BuildAudioCVT(SDL_AudioCVT *cvt, Uint16 src_format, Uint8 src_channels, int src_rate,
                      Uint16 dst_format, Uint8 dst_channels, int dst_rate)
{
    (void)cvt; (void)src_format; (void)src_channels; (void)src_rate;
    (void)dst_format; (void)dst_channels; (void)dst_rate;
    return -1;
}
int SDL_ConvertAudio(SDL_AudioCVT *cvt) { (void)cvt; return -1; }
void SDL_MixAudio(Uint8 *dst, const Uint8 *src, Uint32 len, int volume)
{
    (void)dst; (void)src; (void)len; (void)volume;
}
