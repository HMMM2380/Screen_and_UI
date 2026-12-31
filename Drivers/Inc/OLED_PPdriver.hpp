#ifndef OLED_PPDRIVER_HPP
#define OLED_PPDRIVER_HPP

#include "OLED_Cdriver.h"
#include "State_code.h"
#include <cstdint>
#include <cstring>

template <typename Bus, size_t x_len, size_t y_len, uint8_t send_cmd,
          const uint8_t *init_cmds, size_t init_cmd_size>
class OLEDCpp
{
      private:
	static inline constexpr size_t all_pages{ y_len >> 3 };
	static inline constexpr size_t _Gbuf_size{ all_pages * x_len };

	Bus _bus_;

	struct
	{
		uint8_t scmd{ send_cmd };
		uint8_t data[all_pages][x_len]{ { 0 } };
	} _all_buf_;
	uint8_t (&_Gbuf)[all_pages][x_len];

      public:
	explicit constexpr OLEDCpp () noexcept : _Gbuf{ _all_buf_.data } {}

	inline int
	Init ()
	{
		if (init_cmds && init_cmd_size)
			return _bus_.Write (init_cmds, init_cmd_size);

		return STATE_SOFT_ERROR;
	}

	inline int
	FlushAll ()
	{
		return _bus_.DMAWrite (&_all_buf_.scmd, sizeof (_all_buf_));
	}

	inline void
	ClearAll ()
	{
		std::memset (_Gbuf, 0, _Gbuf_size);
	}

	inline int
	Pixel (uint16_t x, uint16_t y, OLED_COLOR color)
	{
		CHECK_ARG ((x >= x_len || y >= y_len), STATE_ARG_FAULT)

		const uint16_t page = y >> 0x03U;
		const uint16_t bit  = 1U << (y & 0x07U);
		if (color)
			/* y / 8 <=> y >> 3 */
			_Gbuf[page][x] |= bit;
		else
			/* y / 8 <=> y >> 3 */
			_Gbuf[page][x] &= ~bit;

		return STATE_NORMAL;
	}

	inline int
	DrawVLine (uint16_t x, uint16_t y0, uint16_t y1, OLED_COLOR color)
	{
		CHECK_ARG ((x >= x_len || y0 >= y_len || y1 >= y_len),
		           STATE_ARG_FAULT)

		const uint16_t ys{ y0 < y1 ? y0 : y1 };
		const uint16_t ye{ y0 > y1 ? y0 : y1 };
		const uint16_t spage = ys >> 3;
		const uint16_t epage = ye >> 3;

		if (!(epage - spage)) {
			const uint8_t bits
			    = (uint8_t)((uint16_t)(0xFF << (ys & 0x07))
			                & (uint16_t)(0xFF
			                             >> (0x07 - (ye & 0x07))));

			if (color)
				_Gbuf[spage][x] |= bits;
			else
				_Gbuf[spage][x] &= ~bits;
		} else {
			const uint8_t sbits = (uint8_t)(0xFF << (ys & 0x07));
			const uint8_t ebits
			    = (uint8_t)(0xFF >> (0x07 - (ye & 0x07)));

			if (color) {
				_Gbuf[spage][x] |= sbits;
				_Gbuf[epage][x] |= ebits;
				for (uint16_t i = spage + 1; i < epage; ++i)
					(_Gbuf)[i][x] = 0xFF;
			} else {
				_Gbuf[spage][x] &= ~sbits;
				_Gbuf[epage][x] &= ~ebits;

				for (uint16_t i = spage + 1; i < epage; ++i)
					_Gbuf[i][x] = 0x00;
			}
		}
		return STATE_NORMAL;
	}

	inline int
	DrawHline (uint16_t x0, uint16_t x1, uint16_t y, OLED_COLOR color)
	{
		CHECK_ARG ((x0 >= x_len || x1 >= x_len || y >= y_len),
		           STATE_ARG_FAULT)

		const uint16_t xs{ x0 < x1 ? x0 : x1 };
		const uint16_t xe{ x0 > x1 ? x0 : x1 };

		const uint16_t bit = 0x01U << (y & 0x07U);
		/* y / 8 <=> y >> 3 */
		const uint16_t page = y >> 3;

		if (color)
			for (uint16_t i = xs; i <= xe; ++i)
				_Gbuf[page][i] |= bit;
		else
			for (uint16_t i = xs; i <= xe; ++i)
				_Gbuf[page][i] &= ~bit;

		return STATE_NORMAL;
	}

	inline int
	DrawRect (uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
	          OLED_COLOR color)
	{
		CHECK_ARG (
		    (x0 >= x_len || y0 >= y_len || x1 >= x_len || y1 >= y_len),
		    STATE_ARG_FAULT)

		DrawHline (x0, x1, y0, color);
		DrawHline (x0, x1, y1, color);
		DrawVLine (x0, y0, y1, color);
		DrawVLine (x1, y0, y1, color);

		return STATE_NORMAL;
	}

	inline int
	FillRect (uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
	          OLED_COLOR color)
	{
		CHECK_ARG (
		    (x0 >= x_len || y0 >= y_len || x1 >= x_len || y1 >= y_len),
		    STATE_ARG_FAULT)

		const uint16_t xe{ x0 > x1 ? x0 : x1 };
		for (uint16_t x{ x0 < x1 ? x0 : x1 }; x <= xe; ++x)
			DrawVLine (x, y0, y1, color);

		return STATE_NORMAL;
	}

	inline char
	PutC (const char c, uint16_t x, uint16_t y, const uint8_t font_size)
	{
		CHECK_ARG (x >= x_len || y >= y_len, '\0')

		if (c == '\0' || c == '\n')
			return c;

		const uint8_t *glyph;
		uint8_t        pages{ 1 };
		uint8_t        cols{ 6 };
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

		uint16_t page_base = y >> 3;
		uint16_t xs{ x };
		if (xs >= (x_len - cols)) {
			page_base += pages * x_len;
			xs = 0;
		}
		if (page_base >= all_pages)
			page_base = 0;

		for (uint16_t i{ 0 }; i < pages; ++i) {
			uint16_t page_idx = page_base + i;
			for (uint16_t j{ 0 }; j < cols; ++j)
				_Gbuf[page_idx][xs + j] = glyph[j + i * cols];
		}

		return c;
	}

	inline const char *
	PutS (const char *s, uint16_t x, uint16_t y, const uint8_t font_size)
	{
		CHECK_ARG ((x >= x_len || y >= y_len) || !s, NULL)

		const uint8_t *font;
		uint8_t        pages{ 1 };
		uint8_t        cols{ 6 };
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

		uint16_t xs{ x };
		uint16_t ys{ y };
		while ('\0' != *s) {
			if (xs >= (x_len - cols)) {
				ys += pages * 8;
				if (ys >= y_len)
					return s;
				xs = 0;
			}
			if (*s == '\n') {
				ys += pages * 8;
				++s;
				if (ys >= y_len || *s == '\0')
					return s;
				xs = 0;
			}

			const uint16_t cidx      = (*s - ' ') * cols * pages;
			const uint16_t page_base = ys >> 3;

			for (uint16_t i{ 0 }; i < pages; ++i) {
				uint16_t page_idx = page_base + i;
				for (uint16_t j{ 0 }; j < cols; ++j)
					_Gbuf[page_idx][xs + j]
					    = font[cidx + j + i * cols];
			}

			++s;
			xs += cols;
		}

		return s;
	}
};

#endif
