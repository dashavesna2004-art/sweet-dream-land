#define SDL_MAIN_USE_CALLBACKS 1

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "platform.h"
#include "core.h"

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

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

    return true;
}

bool platform_draw(void)
{
    SDL_FRect ground = {0, 400, 800, 80};

    SDL_SetRenderDrawColor(renderer, 255, 220, 235, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 167, 216, 173, 255);
    SDL_RenderFillRect(renderer, &ground);

    SDL_SetRenderDrawColor(renderer, 125, 75, 120, 255);
    SDL_RenderDebugText(renderer, 320, 100, "SWEET DREAM LAND");
    SDL_RenderDebugText(renderer, 280, 130, "C + Lua + SDL3");
    SDL_RenderDebugText(renderer, 280, 160, "Platform test");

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

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    (void)appstate;
    (void)argc;
    (void)argv;

    if (core_check() != 0)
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

    return platform_draw()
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

    platform_close();
}
