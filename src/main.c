#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>



/* defines */

#define LENGTH(A)		(sizeof(A) / sizeof(A[0]) )

/* enums */

enum { 
	MBTN_COUNT = 5,
	MBTN_LEFT = 0,
	MBTN_MIDDLE = 1,
	MBTN_RIGHT = 2,
	MBTN_PREV = 3,
	MBTN_NEXT = 4
} MouseButtons;

/* structs */

typedef struct {
	int32_t x, y;
	int32_t dx, dy;
	uint8_t *btn;
} MouseState;

// "Particles" because we're fancy now
typedef struct {
	SDL_FPoint centre;
	uint16_t radius;
} Particle;

typedef struct {
	SDL_Window *sdl_win;
	SDL_Renderer *sdl_renderer;
} Window;

/* function defintions */

static void addparticle(SDL_Renderer *r, Particle **p, uint16_t *p_num, SDL_FPoint c, uint16_t rad);
static void __debug_infotext(uint8_t *text);
static void drawcirclefan(SDL_Renderer *r, SDL_FPoint centre, uint16_t radius);
static void drawparticles(SDL_Renderer *r, Particle *p, uint16_t p_num);
static uint16_t easeinoutsine(uint16_t x);
static void events(SDL_Renderer *r, SDL_Event *e);
static bool init(Window *w);
static void keyboardinput(SDL_Renderer *r);
static void kill(Window *w);
static MouseState mouseinput(SDL_Renderer *r);
static void physics(Particle p);
static void start(void);
static void stop(void);
static float translateworldtoscreen(void);
static float translatescreentoworld(void);
static void update(Window *w, SDL_Event *e);

/* variables */

static SDL_Color g_colour_black = { 0, 0, 0, 255 };
static SDL_Color g_colour_cyan = { 0, 255, 255, 255 };
static float g_offset_x = 360.0F,
	     g_offset_y = 360.0F;
static float g_offset_scale = 1;
static Particle *g_particles;
static uint16_t g_particles_num = 0;
static bool g_running = true;

/* functions */

void
addparticle(SDL_Renderer *r, Particle **p, uint16_t *p_num, SDL_FPoint c, uint16_t rad)
{
	Particle *q;
	q = (Particle *)malloc( ( *p_num + 1 ) * sizeof(*q));
	for (uint16_t i = 0; i < *p_num; i++)
	{
		q[i] = (*p)[i];
	}
	if ( *p_num > 0 )
		free(*p);
	*p = q;
	(*p)[*p_num].centre = c;
	(*p)[*p_num].radius = rad;
	*p_num += 1;
}

void
__debug_infofps(SDL_Renderer *r, char *text)
{
	// TTF_Font *font = TTF_OpenFont("MingLiU-ExtB.ttf", 24);
	// if (!font)
	// {
	// 	printf("Failed to load font:  %s\n", TTF_GetError());
	// }
}

// Superior circle function :)
// 2025-07-17
void
drawcirclefan(SDL_Renderer *r, SDL_FPoint centre, uint16_t radius)
{
	const uint16_t circ_res = 9;
	const uint16_t circ_res_mod = circ_res * 4;

	const float scale = ( (float)radius + g_offset_scale <= 0 ) ? (float)( -radius + 1 ) : g_offset_scale;

	const float pi = 3.141592653589793F;
	const float tau = 2.0F * pi;
	const float step = pi / ( 2.0F * (float)circ_res );
	SDL_Vertex v[circ_res_mod] = {0};
	// Could probably optimize using a faster sin function and only using a forth of the circle
	for (uint16_t i = 0; i < circ_res_mod; i++)
	{
		const float a = (float)i * step;
		
		const float a_c = cosf(a);
		const float a_s = sinf(a);

		// x,y are the coords of the circle
		// pos_x,pos_y are the transformed coords of the circle (where to render it)
		const float x = ( a_c * (float)radius ) + centre.x;
		const float y = ( a_s * (float)radius ) + centre.y;
		const float pos_x = ( x + g_offset_x );
		const float pos_y = ( y + g_offset_y );
		
		SDL_FPoint pos = { pos_x, pos_y };
		SDL_Color colour = g_colour_black;
		SDL_FPoint tex = {0};
		v[i].position = pos;
		v[i].color = colour;
		v[i].tex_coord = tex;
	}
	const uint16_t ind_res = circ_res_mod * 3;
	int32_t ind[ind_res] = {0};
	for (uint16_t i = 0, j = 0; i < ind_res; i++)
	{
		if ( ( i + 1 ) % 3 == 0)
		{
			ind[i] = circ_res_mod - 1;
			--j;
		}
		else
		{
			if ( j >= circ_res_mod - 1 )
				j = 0;
			ind[i] = j++;
		}
	}
	
	SDL_RenderGeometry(r, NULL, v, circ_res_mod, ind, ind_res);
}

void
drawparticles(SDL_Renderer *r, Particle *p, uint16_t p_num)
{
	SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
	for (uint16_t i = 0; i < p_num; i++)
	{
		// printf("Index: %d\tCentre: %f %f;  Radius: %d\n", i, p[i].centre.x, p[i].centre.y, p[i].radius);
		drawcirclefan(r, p[i].centre, p[i].radius);
	}
}

void
events(SDL_Renderer *r, SDL_Event *e)
{
	Uint32 t = e->type;
	switch ( t )
	{
		case SDL_QUIT:
			g_running = false;
			break;
		case SDL_KEYDOWN:
			switch ( e->key.keysym.scancode )
			{
				case SDL_SCANCODE_SPACE:;
					MouseState ms = mouseinput(r);
					printf("x: %d\ty: %d\n", ms.x, ms.y);
					SDL_FPoint cent = (SDL_FPoint){(float)ms.x, (float)ms.y};
					addparticle(r, &g_particles, &g_particles_num, cent, 9);
					break;
			}

			break;
		case SDL_KEYUP:
			break;
		case SDL_MOUSEWHEEL:
			// g_offset_scale += e->wheel.y * 3;
			g_offset_scale *= 1.0F + ( (float)e->wheel.y / 100.0F );
			break;
	}
}

bool
init(Window *w)
{
	w->sdl_win = SDL_CreateWindow("Ball", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 720, 720, SDL_WINDOW_SHOWN);
	if (!w->sdl_win)
	{
		printf("Failed to create a window!  Error: %s\n", SDL_GetError());
		getchar();
		return false;
	}
	// SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED
	w->sdl_renderer = SDL_CreateRenderer(w->sdl_win, -1, SDL_RENDERER_ACCELERATED); 
	if (!w->sdl_renderer)
	{	
		printf("Failed to create renderer!  Error: %s\n", SDL_GetError());
		getchar();
		return false;
	}

	return true;
}

void
keyboardinput(SDL_Renderer *r)
{	
	const uint8_t *keys = SDL_GetKeyboardState( NULL );
}

void
kill(Window *w)
{
	SDL_DestroyRenderer(w->sdl_renderer);
	SDL_DestroyWindow(w->sdl_win);
	SDL_Quit();
}

MouseState
mouseinput(SDL_Renderer *r)
{
	int32_t x = -1,
		y = -1;
	int32_t dx = 0,
		dy = 0;
	uint32_t m = SDL_GetMouseState(&x, &y);
	SDL_GetRelativeMouseState(&dx, &dy);

	// Mouse button parser moved here
	uint8_t btn[MBTN_COUNT] = {0};
	for (uint8_t i = 0; i < 5; i++)
	{
		uint8_t j = 1 << i;
		if ( ( m & j ) == j )
			btn[i] = 1;
	}

	MouseState ms = { x, y, dx, dy, btn };
	return ms;
}

void
update(Window *w, SDL_Event *e)
{
	uint64_t timer_start = SDL_GetPerformanceCounter();	
	SDL_Renderer *r = w->sdl_renderer;

	SDL_SetRenderDrawColor(r, 255, 201, 74, 255);
	SDL_RenderClear(r);

	while ( SDL_WaitEvent(e) ) { events(r, e); }
	MouseState ms = mouseinput(r);
	if ( ms.btn[MBTN_LEFT] )
	{
		g_offset_x += ms.dx;
		g_offset_y += ms.dy;
	}
	const uint8_t *keys = SDL_GetKeyboardState(NULL);
	
	drawparticles(r, g_particles, g_particles_num);
	SDL_RenderPresent(r);

	uint64_t timer_end = SDL_GetPerformanceCounter();
	uint64_t timer_fps = SDL_GetPerformanceFrequency() / (timer_end - timer_start);
	// printf("FPS: %u\n", timer_fps );
}


int
main(int argc, char **args)
{
	if (SDL_Init(SDL_INIT_EVERYTHING) < 0)
	{
		printf("Error initializing SDL:  %s\n", SDL_GetError());
		exit(1);
	}	
	Window win = { NULL };
	if (!init(&win))
		exit(1);

	SDL_Event e;
	while ( g_running ) { update(&win, &e); }
	
	// getchar();
	kill(&win);

	
	return 0;
}
