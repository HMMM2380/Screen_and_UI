#ifndef OLED_CDRIVER
#define OLED_CDRIVER

#ifdef __cplusplus
extern "C" {
#endif

#include "State_code.h"
#include "fonts.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct OLED
{
	uint8_t *_Gbuf;
	size_t   _Gbuf_size;
	uint16_t x_len;
	uint16_t y_len;

#ifdef Bin2Dec_BCD_16bit
	BCD_16bit_t bcd_16bit;
#endif

	int (*send_data) (uint8_t *Gbuf, size_t size);
	int (*send_cmd) (uint8_t *cmd, size_t size);
};

enum OLED_COLOR
{
	OLED_COLOR_MAIN = (uint8_t)0x01,
	OLED_COLOR_NULL = (uint8_t)0x00,
};

static inline int
OLED_range_isok (struct OLED *oled, const uint16_t x0, const uint16_t x1,
                 const uint16_t y0, const uint16_t y1)
{
	if (!oled || x0 >= oled->x_len || x1 >= oled->x_len
	    || y0 >= oled->y_len || y1 >= oled->y_len)
		return STATE_ARG_FAULT;
	else
		return STATE_NORMAL;
}

static inline int
OLED_init (struct OLED *oled, uint8_t *init_cmd, size_t icmd_len,
           uint16_t x_len, uint16_t y_len, uint8_t *Gbuf,
           int (*send_data) (uint8_t *, size_t),
           int (*send_cmd) (uint8_t *, size_t))
{
	CHECK_ARG ((!oled || !send_data), STATE_ARG_FAULT)

	const size_t gbuf_size = x_len * (y_len >> 3);

	memset (oled, 0, sizeof (struct OLED));
	memset (Gbuf, 0, gbuf_size);

	oled->_Gbuf      = Gbuf;
	oled->_Gbuf_size = gbuf_size;
	oled->x_len      = x_len;
	oled->y_len      = y_len;
	oled->send_data  = send_data;
	oled->send_cmd   = send_cmd;

	if (!init_cmd || !icmd_len)
		return STATE_NORMAL;

	if (send_cmd)
		return send_cmd (init_cmd, icmd_len);
	else
		return STATE_NORMAL;
}

static inline int
OLED_cmd (struct OLED *oled, uint8_t *cmd, size_t s)
{
	if (oled && oled->send_cmd)
		return oled->send_cmd (cmd, s);

	return STATE_SOFT_ERROR;
}

static inline int
OLED_flush_all (struct OLED *oled)
{
	if (oled && oled->send_data)
		return oled->send_data (oled->_Gbuf, oled->_Gbuf_size);

	return STATE_SOFT_ERROR;
}

static inline void
OLED_clear_all (struct OLED *oled)
{
	memset (oled->_Gbuf, 0, oled->_Gbuf_size);
}

static inline int
OLED_pixel (struct OLED *oled, uint16_t x, uint16_t y, enum OLED_COLOR color)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x, 0, y, 0)),
	           STATE_ARG_FAULT)

	const uint16_t bit = 0x01 << (y & 0x07U);
	if (color)
		/* y / 8 <=> y >> 3 */
		(oled->_Gbuf)[(y >> 3) * oled->x_len + x] |= bit;
	else
		/* y / 8 <=> y >> 3 */
		(oled->_Gbuf)[(y >> 3) * oled->x_len + x] &= ~bit;

	return STATE_NORMAL;
}

static inline int
OLED_draw_vline (struct OLED *oled, uint16_t x, uint16_t y0, uint16_t y1,
                 enum OLED_COLOR color)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x, 0, y0, y1)),
	           STATE_ARG_FAULT)

	const uint16_t ys    = y0 < y1 ? y0 : y1;
	const uint16_t ye    = y0 > y1 ? y0 : y1;
	const uint16_t spage = ys >> 3;
	const uint16_t epage = ye >> 3;

	if (!(epage - spage)) {
		const uint8_t bits
		    = (uint8_t)((uint16_t)(0xFF << (ys & 0x07))
		                & (uint16_t)(0xFF >> (0x07 - (ye & 0x07))));

		if (color)
			(oled->_Gbuf)[spage * oled->x_len + x] |= bits;
		else
			(oled->_Gbuf)[spage * oled->x_len + x] &= ~bits;
	} else {
		const uint8_t sbits = (uint8_t)(0xFF << (ys & 0x07));
		const uint8_t ebits = (uint8_t)(0xFF >> (0x07 - (ye & 0x07)));

		if (color) {
			(oled->_Gbuf)[spage * oled->x_len + x] |= sbits;
			(oled->_Gbuf)[epage * oled->x_len + x] |= ebits;
			for (uint16_t i = spage + 1; i < epage; ++i)
				(oled->_Gbuf)[i * oled->x_len + x] = 0xFF;
		} else {
			(oled->_Gbuf)[spage * oled->x_len + x] &= ~sbits;
			(oled->_Gbuf)[epage * oled->x_len + x] &= ~ebits;

			for (uint16_t i = spage + 1; i < epage; ++i)
				(oled->_Gbuf)[i * oled->x_len + x] = 0x00;
		}
	}

	return STATE_NORMAL;
}

static inline int
OLED_draw_hline (struct OLED *oled, uint16_t x0, uint16_t x1, uint16_t y,
                 enum OLED_COLOR color)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x0, x1, y, 0)),
	           STATE_ARG_FAULT)

	const uint16_t xs = x0 < x1 ? x0 : x1;
	const uint16_t xe = x0 > x1 ? x0 : x1;

	const uint16_t bit = 0x01 << (y & 0x07U);
	/* y / 8 <=> y >> 3 */
	const uint16_t page = y >> 3;

	if (color)
		for (uint16_t i = xs; i <= xe; ++i)
			(oled->_Gbuf)[page * oled->x_len + i] |= bit;
	else
		for (uint16_t i = xs; i <= xe; ++i)
			(oled->_Gbuf)[page * oled->x_len + i] &= ~bit;

	return STATE_NORMAL;
}

static inline int
OLED_draw_rect (struct OLED *oled, uint16_t x0, uint16_t y0, uint16_t x1,
                uint16_t y1, enum OLED_COLOR color)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x0, x1, y0, y1)),
	           STATE_ARG_FAULT)

	OLED_draw_hline (oled, x0, x1, y0, color);
	OLED_draw_hline (oled, x0, x1, y1, color);
	OLED_draw_vline (oled, x0, y0, y1, color);
	OLED_draw_vline (oled, x1, y0, y1, color);

	return STATE_NORMAL;
}

static inline int
OLED_fill_rect (struct OLED *oled, uint16_t x0, uint16_t y0, uint16_t x1,
                uint16_t y1, enum OLED_COLOR color)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x0, x1, y0, y1)),
	           STATE_ARG_FAULT)

	const uint16_t xe = x0 > x1 ? x0 : x1;
	for (uint16_t x = (x0 < x1 ? x0 : x1); x <= xe; ++x)
		OLED_draw_vline (oled, x, y0, y1, color);

	return STATE_NORMAL;
}

static inline const char
OLED_putc (struct OLED *oled, const char c, uint16_t x, uint16_t y,
           const uint8_t font_size)
{
	CHECK_ARG (STATE_NOT_NORMAL (OLED_range_isok (oled, x, 0, y, 0)), '\0')

	if (c == '\0' || c == '\n')
		return c;

	const uint8_t *glyph;
	uint8_t        pages = 1;
	uint8_t        cols  = 6;
	switch (font_size) {
	case 6:
	default:
		glyph = &char_6x8[0][0] + (uint8_t)(c - ' ') * 6;
		break;
	case 8:
		pages = 2;
		cols  = 8;
		glyph = &char_8x16[0][0] + (uint8_t)(c - ' ') * 16;
		break;
	case 16:
		pages = 4;
		cols  = 16;
		glyph = &char_16x32[0][0] + (uint8_t)(c - ' ') * 64;
		break;
	}

	uint16_t page_base = (y >> 3) * oled->x_len;
	uint16_t xs        = x;
	if (xs >= (oled->x_len - cols)) {
		page_base += pages * oled->x_len;
		xs = 0;
	}
	if (page_base >= (oled->_Gbuf_size))
		page_base = 0;

	for (uint16_t i = 0; i < pages; ++i) {
		uint16_t page_idx = page_base + i * oled->x_len;
		for (uint16_t j = 0; j < cols; ++j)
			oled->_Gbuf[page_idx + j + xs] = glyph[j + i * cols];
	}

	return c;
}

static inline const char *
OLED_puts (struct OLED *oled, const char *s, uint16_t x, uint16_t y,
           const uint8_t font_size)
{
	CHECK_ARG (
	    (STATE_NOT_NORMAL (OLED_range_isok (oled, x, 0, y, 0)) || !s),
	    NULL)

	const uint8_t *font;
	uint8_t        pages = 1;
	uint8_t        cols  = 6;
	switch (font_size) {
	case 6:
	default:
		font = &char_6x8[0][0];
		break;
	case 8:
		pages = 2;
		cols  = 8;
		font  = &char_8x16[0][0];
		break;
	case 16:
		pages = 4;
		cols  = 16;
		font  = &char_16x32[0][0];
		break;
	}

	uint16_t xs = x;
	uint16_t ys = y;
	while ('\0' != *s) {
		if (xs >= (oled->x_len - cols)) {
			ys += pages * 8;
			if (ys >= oled->y_len)
				return s;
			xs = 0;
		}
		if (*s == '\n') {
			ys += pages * 8;
			++s;
			if (ys >= oled->y_len || *s == '\0')
				return s;
			xs = 0;
		}

		const uint16_t cidx      = (*s - ' ') * cols * pages;
		const uint16_t page_base = (ys >> 3) * oled->x_len;

		for (uint16_t i = 0; i < pages; ++i) {
			uint16_t page_idx = page_base + i * oled->x_len;
			for (uint16_t j = 0; j < cols; ++j)
				oled->_Gbuf[page_idx + j + xs]
				    = font[cidx + j + i * cols];
		}

		++s;
		xs += cols;
	}

	return s;
}

#ifdef __cplusplus
}
#endif

#endif
