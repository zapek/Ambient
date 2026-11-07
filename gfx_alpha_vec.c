/*
 * Ambient - the ultimate desktop
 * ------------------------------
 * Copyright 2001-2005 by David Gerber <zapek@morphos.net>
 * All Rights Reserved
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA
 *
 * $Id: gfx_alpha_vec.c,v 1.5.12.1 2026/09/23 00:59:36 jacadcaps Exp $
 */

#include "ambient.h"

#if USE_ALTIVEC

/* public */
#if __GNUC__ > 3
#include <altivec.h>
#endif

/* private */
#include "gfx.h"
#include "gfx_alpha.h"
#include "gfx_alpha_vec.h"
#include "gfx_bitmap.h"
#include "align_vec.h"

void gfx_alpha_set_vec(APTR bm, ULONG x, ULONG y, ULONG width, ULONG height, UBYTE val)
{
	ULONG i, j;
	ULONG rw;
	union {
		ULONG alphaval;
		VECTOR_ULONG foo; /* just to enforce alignment of 16 */
	} align16;
	ULONG *ptr;
	VECTOR_ULONG vval;
	VECTOR_ULONG v1;

	align16.alphaval = val << 24;
	vval = vec_splat(vec_lde(0, &align16.alphaval), 0);

	rw = gfx_bitmap_modulo(bm);

	for (i = y; i < y + height; i++)
	{
		for (j = x; j < x + width;)
		{
			ptr	= (ULONG *)(gfx_bitmap_array(bm) + (i * rw + j) * 4);

			if (j + 3 < x + width)
			{
				CHECKALIGN(ptr, 16);
				v1 = vec_ld(0, ptr);
				v1 = vec_or(v1, vval);
				#if 1
				{ULONG l[4]; l[0] = l[1];/* don't touch that.. really (2.95.3vec workaround) */}
				#endif

				vec_st(v1, 0, (unsigned int *)ptr);

				j += 4;
			}
			else
			{
				*((UBYTE *)ptr) = val;
				j++;
			}
		}
	}
}


void gfx_alpha_compose_vec(APTR bm, ULONG x, ULONG y, ULONG width, ULONG height, UBYTE val, void (*fp)(UBYTE *p, ULONG val))
{
	ULONG i, j;
	ULONG rw;
	VECTOR_ULONG v1;
	VECTOR_ULONG vs = vs; /* shut up gcc */
	ULONG *ptr;

	rw = gfx_bitmap_modulo(bm);

	switch (val)
	{
		case 0x10:
			vs = vec_splat_u32(4);
			break;

		case 0x20:
			vs = vec_splat_u32(3);
			break;

		case 0x40:
			vs = vec_splat_u32(2);
			break;

		case 0x80:
			vs = vec_splat_u32(1);
			break;
	}

	for (i = y; i < y + height; i++)
	{
		for (j = x; j < x + width;)
		{
			ptr = (ULONG *)(gfx_bitmap_array(bm) + (i * rw + j) * 4);

			if (j + 3 < x + width)
			{
				CHECKALIGN(ptr, 16);

				v1 = vec_ld(0, ptr);
				v1 = vec_sr(v1, vs);

				vec_ste((VECTOR_UBYTE)v1, 0,  (UBYTE *)ptr);
				vec_ste((VECTOR_UBYTE)v1, 4,  (UBYTE *)ptr);
				vec_ste((VECTOR_UBYTE)v1, 8,  (UBYTE *)ptr);
				vec_ste((VECTOR_UBYTE)v1, 12, (UBYTE *)ptr);

				j += 4;
			}
			else
			{
				fp((UBYTE *)ptr, val);
				j++;
			}
		}
	}
}


/*
 * dst = a + (b - a) * level / 255, per byte. Doesn't care about the pixel
 * layout so it works for any 8 bits per component format. a and b can have
 * any alignment, dst is written with aligned stores after a scalar head.
 */
static inline UBYTE mix_byte(UBYTE a, UBYTE b, ULONG level)
{
	ULONG t = a * (255 - level) + b * level + 128;

	return (t + (t >> 8)) >> 8;
}

void gfx_alpha_mix_vec(UBYTE *dst, ULONG dbpr, CONST UBYTE *a, ULONG abpr, CONST UBYTE *b, ULONG bbpr, ULONG bytes, ULONG height, UBYTE level)
{
	union {
		VECTOR_UWORD v;
		UWORD w[8];
	} lv, iv;
	VECTOR_UBYTE vzero = vec_splat_u8(0);
	VECTOR_UWORD v8 = vec_splat_u16(8);
	VECTOR_UWORD vround = vec_sl(vec_splat_u16(1), vec_splat_u16(7)); /* 128 */
	VECTOR_UWORD vlevel, vinv;
	ULONG y;

	lv.w[0] = level;
	iv.w[0] = 255 - level;
	vlevel = vec_splat(lv.v, 0);
	vinv = vec_splat(iv.v, 0);

	for (y = 0; y < height; y++)
	{
		UBYTE *d = dst + y * dbpr;
		CONST UBYTE *pa = a + y * abpr;
		CONST UBYTE *pb = b + y * bbpr;
		ULONG i = 0;

		for (; i < bytes && ((ULONG)(d + i) & 15); i++)
			d[i] = mix_byte(pa[i], pb[i], level);

		for (; i + 16 <= bytes; i += 16)
		{
			VECTOR_UBYTE va = (VECTOR_UBYTE)vec_ld_align(pa + i);
			VECTOR_UBYTE vb = (VECTOR_UBYTE)vec_ld_align(pb + i);
			VECTOR_UWORD hi, lo;

			/* widen to 16 bits: a * (255 - level) + b * level + 128 fits */
			hi = vec_mladd((VECTOR_UWORD)vec_mergeh(vzero, vb), vlevel,
				vec_mladd((VECTOR_UWORD)vec_mergeh(vzero, va), vinv, vround));
			lo = vec_mladd((VECTOR_UWORD)vec_mergel(vzero, vb), vlevel,
				vec_mladd((VECTOR_UWORD)vec_mergel(vzero, va), vinv, vround));

			/* exact rounded division by 255 */
			hi = vec_sr(vec_add(hi, vec_sr(hi, v8)), v8);
			lo = vec_sr(vec_add(lo, vec_sr(lo, v8)), v8);

			vec_st(vec_packsu(hi, lo), 0, d + i);
		}

		for (; i < bytes; i++)
			d[i] = mix_byte(pa[i], pb[i], level);
	}
}

#endif /* USE_ALTIVEC */
