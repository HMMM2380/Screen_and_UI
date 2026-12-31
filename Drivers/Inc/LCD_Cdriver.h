#ifndef LCD_CDRIVER
#define LCD_CDRIVER

#define RED_FEILD   5U
#define BLUE_FEILD  5U
#define GREEN_FEILD 5U

#ifndef RED_FEILD
#error "RED_FEILD must be defined!"
#endif
#ifndef BLUE_FEILD
#error "BLUE_FEILD must be defined!"
#endif
#ifndef GREEN_FEILD
#error "GREEN_FEILD must be defined!"
#endif

#define COLOR_MSK(feild) ((0x01U << feild) - 0x01U)

#ifdef __cplusplus
extern "C" {
#endif

#include "State_code.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct LCD
{
	uint32_t *_Gbuf;
	size_t    _Gbuf_size;
	uint16_t  x_len;
	uint16_t  y_len;

#ifdef Bin2Dec_BCD_16bit
	BCD_16bit_t bcd_16bit;
#endif

	int (*send_data) (uint32_t *Gbuf, size_t size);
	int (*send_cmd) (uint8_t *cmd, size_t size);
};

static inline int
lcd_range_isok (struct LCD *lcd, const uint16_t x0, const uint16_t x1,
                const uint16_t y0, const uint16_t y1)
{
	if (!lcd || x0 >= lcd->x_len || x1 >= lcd->x_len || y0 >= lcd->y_len
	    || y1 >= lcd->y_len)
		return STATE_ARG_FAULT;
	else
		return STATE_NORMAL;
}

static inline int
lcd_init (struct LCD *lcd, uint8_t *init_cmd, size_t icmd_len, uint16_t x_len,
          uint16_t y_len, void *Gbuf, int (*send_data) (uint32_t *, size_t),
          int (*send_cmd) (uint8_t *, size_t))
{
	CHECK_ARG (!lcd, STATE_ARG_FAULT)

	lcd->_Gbuf = Gbuf;

	const size_t gbuf_size = x_len * y_len;

	memset (lcd, 0, sizeof (struct LCD));
	memset (Gbuf, 0, gbuf_size);

	lcd->_Gbuf      = Gbuf;
	lcd->_Gbuf_size = gbuf_size;
	lcd->x_len      = x_len;
	lcd->y_len      = y_len;
	lcd->send_data  = send_data;
	lcd->send_cmd   = send_cmd;

	if (!init_cmd || !icmd_len)
		return STATE_NORMAL;

	if (send_cmd)
		return send_cmd (init_cmd, icmd_len);

	return STATE_NORMAL;
}

static inline int
lcd_cmd (struct LCD *lcd, uint8_t *cmd, size_t s)
{
	if (lcd && lcd->send_cmd)
		return lcd->send_cmd (cmd, s);

	return STATE_SOFT_ERROR;
}

static inline int
lcd_flush_all (struct LCD *lcd)
{
	if (lcd && lcd->send_data)
		return lcd->send_data (lcd->_Gbuf, lcd->_Gbuf_size);

	return STATE_SOFT_ERROR;
}

static inline void
lcd_clear_all (struct LCD *lcd)
{
	memset (lcd->_Gbuf, 0, lcd->_Gbuf_size);
}

__attribute__ ((always_inline)) static inline uint32_t
pack_color (uint8_t r, uint8_t g, uint8_t b)
{
	return (((r & COLOR_MSK (RED_FEILD)) << (GREEN_FEILD + BLUE_FEILD))
	        | ((g & COLOR_MSK (GREEN_FEILD)) << BLUE_FEILD)
	        | (b & COLOR_MSK (BLUE_FEILD)));
}

static inline int
oled_pixel (struct LCD *oled, uint16_t x, uint16_t y, uint8_t r, uint8_t g,
            uint8_t b)
{
	CHECK_ARG (STATE_NOT_NORMAL (lcd_range_isok (oled, x, 0, y, 0)),
	           STATE_ARG_FAULT)

	(oled->_Gbuf)[y * oled->x_len + x] = pack_color (r, g, b);

	return STATE_NORMAL;
}

#ifdef __cplusplus
}
#endif

#endif
