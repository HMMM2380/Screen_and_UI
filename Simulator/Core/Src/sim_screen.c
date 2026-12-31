#include "sim_screen.h"
#include "SDL3/SDL.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_hints.h"
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_pixels.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL_surface.h>
#include <stdint.h>
#include <wchar.h>

static SDL_Window   *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture  *g_tex;
static uint32_t      g_buf[OLED_X_LENGTH * OLED_Y_LENGTH];

int
Sim_init (const char *title, int scale)
{
	if (!SDL_Init (SDL_INIT_VIDEO))
		return -1;

	g_win = SDL_CreateWindow (title, OLED_X_LENGTH * scale,
	                          OLED_Y_LENGTH * scale, SDL_WINDOW_RESIZABLE);
	if (!g_win)
		goto WIN_ERR;

	SDL_DisplayID display = SDL_GetPrimaryDisplay ();
	SDL_SetWindowPosition (g_win, SDL_WINDOWPOS_CENTERED_DISPLAY (display),
	                       SDL_WINDOWPOS_CENTERED_DISPLAY (display));
	SDL_SetHint (SDL_HINT_RENDER_DRIVER, "software");

	g_ren = SDL_CreateRenderer (g_win, "software");
	if (!g_ren)
		goto REN_ERR;

	SDL_SetRenderLogicalPresentation (g_ren, OLED_X_LENGTH, OLED_Y_LENGTH,
	                                  SDL_LOGICAL_PRESENTATION_STRETCH);

	g_tex = SDL_CreateTexture (g_ren, SDL_PIXELFORMAT_ABGR8888,
	                           SDL_TEXTUREACCESS_STREAMING, OLED_X_LENGTH,
	                           OLED_Y_LENGTH);
	if (g_tex) {
		SDL_SetTextureScaleMode (g_tex, SDL_SCALEMODE_NEAREST);
		return 0;
	}

	SDL_DestroyTexture (g_tex);
REN_ERR:
	SDL_DestroyRenderer (g_ren);
WIN_ERR:
	SDL_DestroyWindow (g_win);
	SDL_Quit ();
	return -1;
}

void
Sim_present (const uint8_t *buf)
{
	const uint32_t off_color = 0xFF000000;

	for (int page = 0; page < OLED_PAGES; ++page) {
		for (int x = 0; x < OLED_X_LENGTH; ++x) {
			uint8_t bits = buf[page * OLED_RAWS + x];

			int y0 = page * 8;
			for (int b = 0; b < 8; ++b) {
				int y = y0 + b;
				g_buf[y * OLED_RAWS + x]
				    = (bits & (1U << b) ? 0xFFFFFFFF
				                        : off_color);
			}
		}
	}

	SDL_UpdateTexture (g_tex, NULL, g_buf, OLED_RAWS * sizeof (uint32_t));
	SDL_RenderClear (g_ren);
	SDL_RenderTexture (g_ren, g_tex, NULL, NULL);
	SDL_RenderPresent (g_ren);
}

int
Sim_pump (void)
{
	SDL_Event e;
	while (SDL_PollEvent (&e)) {
		if (e.type == SDL_EVENT_QUIT)
			return 0;
		if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)
			return 0;
	}

	return 1;
}

void
Sim_delay (uint32_t ms)
{
	SDL_Delay (ms);
}

void
Sim_shutdown ()
{
	if (g_tex)
		SDL_DestroyTexture (g_tex);
	if (g_ren)
		SDL_DestroyRenderer (g_ren);
	if (g_win)
		SDL_DestroyWindow (g_win);
	SDL_Quit ();
}
