#ifndef AMBIENT_BACKGROUND_H
#define AMBIENT_BACKGROUND_H
/*
 * $Id: background.h,v 1.9.10.1 2026/09/23 00:59:36 jacadcaps Exp $
 */

#include <exec/types.h>
#include <graphics/rastport.h>

enum {
	BGRENDER_Color,     /* just a plain color (root and window) */
	BGRENDER_Tiled,     /* normal tiling (root and window) */
	BGRENDER_Centered,  /* center image + color */
	BGRENDER_Scaled,    /* scale image */
	BGRENDER_Stretched, /* stretch image to screen dimensions */
	BGRENDER_Zoomed,    /* scale image in a way there are no borders visible */
};

/*
 * Temporary tracing of background/wallpaper changes. Set to 0 to disable.
 */
#define BGLOG_ENABLED 0
#if BGLOG_ENABLED
#define BGLOG(...) dprintf("[bg] " __VA_ARGS__)
#else
#define BGLOG(...) do { } while (0)
#endif

void background_blit(ULONG, APTR, ULONG, int, int, struct RastPort *, WORD, WORD, WORD, WORD);
struct Screen;
BOOL background_use_vmem(struct Screen *screen);
ULONG tr_background_load(APTR obj, ULONG type, ULONG mode, CONST_STRPTR filename, ULONG screenid);

#endif /* AMBIENT_BACKGROUND_H */
