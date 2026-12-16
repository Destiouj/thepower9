/* Minimal SDL_syswm.h stub for The Power 9. */
#ifndef MAC9_SDL_SYSWM_H
#define MAC9_SDL_SYSWM_H

#include "SDL.h"

typedef struct SDL_version {
    Uint8 major;
    Uint8 minor;
    Uint8 patch;
} SDL_version;

#define SDL_VERSION(x) do { (x)->major = 1; (x)->minor = 2; (x)->patch = 15; } while (0)

typedef struct SDL_SysWMinfo {
    SDL_version version;
    int subsystem;
} SDL_SysWMinfo;

int SDL_GetWMInfo(SDL_SysWMinfo *info);

#endif
