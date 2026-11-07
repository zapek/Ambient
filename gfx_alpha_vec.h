#ifndef AMBIENT_ALPHA_VEC_H
#define AMBIENT_ALPHA_VEC_H
/*
 * $Id: gfx_alpha_vec.h,v 1.3.24.1 2026/09/23 00:59:36 jacadcaps Exp $
 */

#if USE_ALTIVEC
void gfx_alpha_set_vec(APTR bm, ULONG x, ULONG y, ULONG width, ULONG height, UBYTE val);
void gfx_alpha_compose_vec(APTR bm, ULONG x, ULONG y, ULONG width, ULONG height, UBYTE val, void (*fp)(UBYTE *p, ULONG val));
void gfx_alpha_mix_vec(UBYTE *dst, ULONG dbpr, CONST UBYTE *a, ULONG abpr, CONST UBYTE *b, ULONG bbpr, ULONG bytes, ULONG height, UBYTE level);
#endif

#endif /* AMBIENT_ALPHA_VEC_H */
