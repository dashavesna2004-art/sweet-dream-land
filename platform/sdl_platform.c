#define SDL_MAIN_USE_CALLBACKS 1

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "platform.h"
#include "core.h"

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

static GameState game = {0};
static Uint64 previous_time = 0;

static void rectangle(float x, float y,
                      float w, float h,
                      Uint8 r, Uint8 g, Uint8 b)
{
    SDL_FRect rect = {x, y, w, h};

    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderFillRect(renderer, &rect);
}

static void ellipse(float x, float y,
                    int rx, int ry,
                    Uint8 r, Uint8 g, Uint8 b)
{
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);

    for (int dy = -ry; dy <= ry; dy++) {
        int dx = rx;

        while (dx > 0 &&
               dx * dx * ry * ry +
               dy * dy * rx * rx >
               rx * rx * ry * ry) {
            dx--;
        }

        SDL_RenderLine(renderer,
                       x - dx, y + dy,
                       x + dx, y + dy);
    }
}

static void draw_star(float x, float y)
{
    static const char *pixels[] = {
        ".....X.....",
        "....XXX....",
        "....XXX....",
        "XXXXXXXXXXX",
        ".XXXXXXXXX.",
        "..XXXXXXX..",
        "...XXXXX...",
        "..XXXXXXX..",
        "..XXX.XXX..",
        ".XX.....XX."
    };

    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 11; col++) {
            if (pixels[row][col] == 'X') {
                rectangle(x - 11 + col * 2,
                          y - 10 + row * 2,
                          2, 2, 255, 205, 55);
            }
        }
    }
}

bool platform_open(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return false;

    if (!SDL_CreateWindowAndRenderer(
        "Sweet Dream Land",
        800, 480, 0,
        &window, &renderer))
        return false;

    SDL_SetRenderVSync(renderer, 1);

    previous_time = SDL_GetTicks();

    return true;
}

bool platform_draw(const GameState *state)
{
    float x = state->x;
    float y = state->y;
    SDL_SetRenderDrawColor(renderer, 255, 220, 235, 255);
    SDL_RenderClear(renderer);

    /* Clouds */
    for (int i = 0; i < 4; i++) {
        float cx = 100.0f + i * 200.0f;

        ellipse(cx, 85, 35, 18, 255, 248, 252);
        ellipse(cx - 24, 93, 24, 14, 255, 248, 252);
        ellipse(cx + 25, 93, 24, 14, 255, 248, 252);
    }

    /* Ground */
    rectangle(0, 400, 800, 80, 167, 216, 173);
    rectangle(0, 400, 800, 8, 119, 186, 139);

    /* Flowers */
    for (int i = 0; i < 10; i++) {
        float fx = 35.0f + i * 80.0f;

        rectangle(fx, 422, 3, 15, 91, 157, 111);
        ellipse(fx + 1, 420, 7, 7, 249, 156, 195);
        ellipse(fx + 1, 420, 3, 3, 255, 232, 133);
    }

    /* Floating platforms */
    for (int i = 0; i < state->platform_count; i++) {
        const GamePlatform *p = &state->platforms[i];

        rectangle(p->x, p->y, p->w, p->h,
                  189, 145, 197);

        rectangle(p->x, p->y, p->w, 6,
                  119, 186, 139);

        rectangle(p->x, p->y + 6, p->w, 3,
                  167, 216, 173);

        rectangle(p->x, p->y + p->h - 3,
                  p->w, 3, 157, 111, 173);
    }

    /* Collectible stars */
    for (int i = 0; i < state->star_count; i++) {
        if (!state->stars[i].collected) {
            draw_star(state->stars[i].x,
                      state->stars[i].y);
        }
    }

    /* Player feet */
    ellipse(x + 10, y + 34, 9, 6, 215, 91, 147);
    ellipse(x + 30, y + 34, 9, 6, 215, 91, 147);

    /* Player body */
    ellipse(x + 20, y + 19, 19, 18, 201, 111, 160);
    ellipse(x + 20, y + 18, 17, 16, 249, 166, 207);

    /* Eyes */
    ellipse(x + 14, y + 14, 3, 6, 66, 42, 68);
    ellipse(x + 26, y + 14, 3, 6, 66, 42, 68);

    ellipse(x + 14, y + 12, 1, 2, 255, 255, 255);
    ellipse(x + 26, y + 12, 1, 2, 255, 255, 255);

    /* Cheeks and mouth */
    ellipse(x + 8, y + 23, 4, 2, 235, 105, 156);
    ellipse(x + 32, y + 23, 4, 2, 235, 105, 156);
    ellipse(x + 20, y + 24, 3, 2, 133, 65, 103);

    SDL_SetRenderDrawColor(renderer, 125, 75, 120, 255);

    SDL_RenderDebugText(renderer, 20, 20,
                        "SWEET DREAM LAND");

    SDL_RenderDebugText(renderer, 20, 455,
                        "LEFT / RIGHT - MOVE    SPACE - JUMP / GLIDE");

    char score_text[64];

    SDL_snprintf(score_text, sizeof(score_text),
                 "SCORE: %d / %d",
                 state->score, state->star_count * 10);

    SDL_RenderDebugText(renderer, 620, 20, score_text);

    return SDL_RenderPresent(renderer);
}

void platform_close(void)
{
    if (renderer)
        SDL_DestroyRenderer(renderer);

    if (window)
        SDL_DestroyWindow(window);

    SDL_Quit();
}

SDL_AppResult SDL_AppInit(void **appstate,
                          int argc, char **argv)
{
    (void)appstate;
    (void)argc;
    (void)argv;

    if (!core_init())
        return SDL_APP_FAILURE;

    if (!platform_open()) {
        SDL_Log("Platform error: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    (void)appstate;

    Uint64 now = SDL_GetTicks();

    double dt = (double)(now - previous_time) / 1000.0;

    previous_time = now;

    const bool *keys = SDL_GetKeyboardState(NULL);

    bool left = keys[SDL_SCANCODE_LEFT] ||
                keys[SDL_SCANCODE_A];

    bool right = keys[SDL_SCANCODE_RIGHT] ||
                 keys[SDL_SCANCODE_D];

    bool jump = keys[SDL_SCANCODE_SPACE] ||
                keys[SDL_SCANCODE_UP];

    if (!core_update(dt, left, right, jump,
                     &game))
        return SDL_APP_FAILURE;

    return platform_draw(&game)
        ? SDL_APP_CONTINUE
        : SDL_APP_FAILURE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    (void)appstate;

    if (event->type == SDL_EVENT_QUIT)
        return SDL_APP_SUCCESS;

    if (event->type == SDL_EVENT_KEY_DOWN &&
        event->key.key == SDLK_ESCAPE)
        return SDL_APP_SUCCESS;

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)appstate;
    (void)result;

    core_shutdown();
    platform_close();
}
