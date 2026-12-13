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

static void draw_enemy(float x, float y)
{
    ellipse(x + 7, y + 7, 5, 7, 165, 126, 201);
    ellipse(x + 25, y + 7, 5, 7, 165, 126, 201);

    ellipse(x + 7, y + 28, 7, 4, 137, 101, 178);
    ellipse(x + 25, y + 28, 7, 4, 137, 101, 178);

    ellipse(x + 16, y + 18, 15, 13, 165, 126, 201);
    ellipse(x + 16, y + 17, 13, 11, 198, 165, 226);

    ellipse(x + 10, y + 15, 3, 4, 66, 42, 68);
    ellipse(x + 22, y + 15, 3, 4, 66, 42, 68);

    ellipse(x + 16, y + 23, 3, 2, 100, 65, 130);
}

static void draw_heart(float x, float y, bool active)
{
    static const char *pixels[] = {
        ".XX.XX.",
        "XXXXXXX",
        "XXXXXXX",
        ".XXXXX.",
        "..XXX..",
        "...X..."
    };

    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 7; col++) {
            if (pixels[row][col] == 'X') {
                rectangle(x + col * 3,
                          y + row * 3,
                          3, 3,
                          active ? 231 : 190,
                          active ? 85 : 180,
                          active ? 139 : 190);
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

enum {
    INPUT_LEFT = 1,
    INPUT_RIGHT = 2,
    INPUT_JUMP = 4
};

static unsigned screen_controls = 0;
static bool show_menu = true;

static const SDL_FRect control_buttons[] = {
    {20, 432, 76, 40},
    {104, 432, 76, 40},
    {620, 432, 160, 40}
};

static unsigned control_at(float x, float y)
{
    for (int i = 0; i < 3; ++i) {
        const SDL_FRect *r = &control_buttons[i];

        if (x >= r->x && x < r->x + r->w &&
            y >= r->y && y < r->y + r->h)
            return 1u << i;
    }

    return 0;
}

static unsigned read_screen_controls(void)
{
    unsigned result = 0;
    float x, y, rx, ry;

    SDL_MouseButtonFlags mouse =
        SDL_GetMouseState(&x, &y);

    if (SDL_GetMouseFocus() == window) {
        if ((mouse & SDL_BUTTON_LMASK) &&
            SDL_RenderCoordinatesFromWindow(
                renderer, x, y, &rx, &ry)) {
            result |= control_at(rx, ry);
        }

        if (mouse & SDL_BUTTON_RMASK)
            result |= INPUT_JUMP;
    }

    int width = 0;
    int height = 0;

    if (!SDL_GetWindowSize(window, &width, &height))
        return result;

    int device_count = 0;

    SDL_TouchID *devices =
        SDL_GetTouchDevices(&device_count);

    if (devices != NULL) {
        for (int i = 0; i < device_count; ++i) {
            int finger_count = 0;

            SDL_Finger **fingers =
                SDL_GetTouchFingers(
                    devices[i], &finger_count);

            if (fingers != NULL) {
                for (int j = 0; j < finger_count; ++j) {
                    x = fingers[j]->x * width;
                    y = fingers[j]->y * height;

                    if (SDL_RenderCoordinatesFromWindow(
                        renderer, x, y, &rx, &ry)) {
                        result |= control_at(rx, ry);
                    }
                }

                SDL_free(fingers);
            }
        }

        SDL_free(devices);
    }

    return result;
}

static void draw_controls(void)
{
    const char *labels[] = {
        "< LEFT", "RIGHT >", "JUMP / GLIDE"
    };

    for (int i = 0; i < 3; ++i) {
        const SDL_FRect *r = &control_buttons[i];

        bool pressed =
            (screen_controls & (1u << i)) != 0;

        rectangle(r->x, r->y, r->w, r->h,
                  125, 75, 120);

        rectangle(r->x + 2, r->y + 2,
                  r->w - 4, r->h - 4,
                  pressed ? 145 : 190,
                  pressed ? 95 : 145,
                  pressed ? 160 : 200);

        SDL_SetRenderDrawColor(
            renderer, 255, 255, 255, 255);

        float text_x = r->x +
            (r->w - SDL_strlen(labels[i]) * 8) / 2;

        SDL_RenderDebugText(
            renderer, text_x, r->y + 16,
            labels[i]);
    }

    SDL_SetRenderDrawColor(
        renderer, 125, 75, 120, 255);

    SDL_RenderDebugText(renderer,
        235, 444, "KEYBOARD / MOUSE / TOUCH");
}

static void menu_text(const char *text, float y,
                      float scale, Uint8 r,
                      Uint8 g, Uint8 b)
{
    float x = (800.0f -
        SDL_strlen(text) * 8.0f * scale) / 2.0f;

    SDL_SetRenderScale(renderer, scale, scale);
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);

    SDL_RenderDebugText(renderer,
                        x / scale, y / scale, text);

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

static void menu_cloud(float x, float y)
{
    rectangle(x + 16, y, 56, 12, 255, 249, 253);
    rectangle(x + 4, y + 12, 84, 16, 255, 249, 253);
    rectangle(x + 16, y + 28, 60, 8, 255, 249, 253);
}

static void menu_sparkle(float x, float y)
{
    rectangle(x + 6, y, 6, 18, 255, 211, 105);
    rectangle(x, y + 6, 18, 6, 255, 211, 105);
}

static bool draw_menu(void)
{
    rectangle(0, 0, 800, 480, 255, 219, 235);
    rectangle(0, 380, 800, 100, 177, 218, 183);
    rectangle(0, 380, 800, 8, 137, 190, 149);

    menu_cloud(35, 40);
    menu_cloud(650, 65);
    menu_cloud(75, 295);
    menu_cloud(620, 310);

    menu_sparkle(85, 145);
    menu_sparkle(690, 170);
    menu_sparkle(125, 225);
    menu_sparkle(655, 245);
    menu_sparkle(390, 35);

    rectangle(164, 84, 480, 290, 207, 159, 200);
    rectangle(156, 76, 480, 290, 167, 112, 165);
    rectangle(160, 80, 472, 282, 255, 246, 252);

    menu_text("SWEET DREAM", 103, 4,
              164, 91, 145);

    menu_text("L A N D", 145, 3,
              184, 116, 172);

    menu_text("A little star adventure", 190, 2,
              125, 75, 120);

    rectangle(280, 228, 240, 56, 145, 93, 150);
    rectangle(284, 232, 232, 48, 190, 140, 199);

    menu_text("PLAY", 244, 3, 255, 255, 255);

    menu_text("ENTER or click PLAY", 300, 2,
              125, 75, 120);

    menu_text("Collect 6 stars and avoid enemies!", 338, 1,
              125, 75, 120);

    menu_text("ARROWS / A D - MOVE", 402, 2,
              79, 116, 89);

    menu_text("SPACE - JUMP / GLIDE", 426, 2,
              79, 116, 89);

    menu_text("KEYBOARD / MOUSE / TOUCH", 458, 1,
              79, 116, 89);

    return SDL_RenderPresent(renderer);
}

static void landscape_hill(float cx, int width,
                           int height, Uint8 r,
                           Uint8 g, Uint8 b)
{
    for (int i = 0; i < height; i += 4) {
        float t = (float)(i + 1) / height;
        float half = width * 0.5f *
                     (2.0f * t - t * t);

        rectangle(cx - half,
                  400 - height + i,
                  half * 2, 4, r, g, b);
    }
}

static void candy_tree(float x, float y)
{
    rectangle(x - 5, y + 34, 10, 48,
              189, 154, 168);

    rectangle(x - 20, y, 40, 12,
              237, 177, 205);

    rectangle(x - 34, y + 12, 68, 28,
              242, 188, 214);

    rectangle(x - 24, y + 40, 48, 12,
              228, 163, 199);

    rectangle(x - 20, y + 15, 8, 8,
              255, 224, 238);

    rectangle(x + 13, y + 29, 6, 6,
              255, 224, 238);
}

static void draw_scenery(void)
{
    landscape_hill(100, 320, 155,
                   231, 207, 235);

    landscape_hill(435, 400, 175,
                   232, 210, 239);

    landscape_hill(750, 300, 135,
                   228, 202, 232);

    landscape_hill(230, 340, 80,
                   202, 225, 209);

    landscape_hill(620, 420, 95,
                   197, 221, 204);

    candy_tree(50, 318);
    candy_tree(365, 318);
    candy_tree(785, 318);

    for (int i = 0; i < 12; ++i) {
        float x = 25 + i * 68;
        float y = 410 + (i % 3) * 5;

        rectangle(x, y, 5, 5,
                  250, 229, 160);

        rectangle(x + 6, y + 5, 4, 4,
                  245, 204, 222);
    }

    rectangle(0, 426, 800, 3,
              143, 191, 157);

    rectangle(0, 476, 800, 4,
              143, 191, 157);
}

bool platform_draw(const GameState *state)
{
    if (show_menu)
        return draw_menu();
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
    draw_scenery();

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

    /* Enemies */
    for (int i = 0; i < state->enemy_count; i++) {
        draw_enemy(state->enemies[i].x,
                   state->enemies[i].y);
    }

    /* Player blinking during invincibility */
    if (state->status != GAME_PLAYING ||
        state->invincible <= 0 ||
        ((int)(state->invincible * 10) % 2 == 0)) {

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
    }

    /* Health indicator */
    for (int i = 0; i < 3; i++) {
        draw_heart(350 + i * 30, 18,
                   i < state->lives);
    }

    SDL_SetRenderDrawColor(renderer, 125, 75, 120, 255);

    SDL_RenderDebugText(renderer, 20, 20,
                        "SWEET DREAM LAND");

    if (state->status == GAME_PLAYING)
        draw_controls();

    char score_text[64];

    SDL_snprintf(score_text, sizeof(score_text),
                 "SCORE: %d / %d",
                 state->score, state->star_count * 10);

    SDL_RenderDebugText(renderer, 620, 20, score_text);

    /* End game screen */
    if (state->status != GAME_PLAYING) {

        rectangle(235, 155, 330, 170,
                  189, 145, 197);

        rectangle(240, 160, 320, 160,
                  255, 248, 252);

        SDL_SetRenderDrawColor(renderer,
                              125, 75, 120, 255);

        if (state->status == GAME_WON) {
            SDL_RenderDebugText(renderer,
                                370, 185, "YOU WIN!");

            SDL_RenderDebugText(renderer,
                                300, 220,
                                "All stars collected!");
        } else {
            SDL_RenderDebugText(renderer,
                                364, 185, "GAME OVER");

            SDL_RenderDebugText(renderer,
                                312, 220,
                                "No lives remaining");
        }

        SDL_RenderDebugText(renderer,
                            340, 255, score_text);

        rectangle(270, 274, 125, 24,
                  189, 145, 197);

        rectangle(405, 274, 125, 24,
                  189, 145, 197);

        SDL_SetRenderDrawColor(renderer,
                              255, 255, 255, 255);

        SDL_RenderDebugText(renderer,
                            304, 282,
                            "RESTART");

        SDL_RenderDebugText(renderer,
                            451, 282,
                            "MENU");

        SDL_SetRenderDrawColor(renderer,
                              125, 75, 120, 255);

        SDL_RenderDebugText(renderer,
                            296, 306,
                            "R - RESTART / M - MENU");
    }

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

    if (show_menu)
        return platform_draw(&game)
            ? SDL_APP_CONTINUE
            : SDL_APP_FAILURE;

    screen_controls = read_screen_controls();

    if (left)
        screen_controls |= INPUT_LEFT;
    if (right)
        screen_controls |= INPUT_RIGHT;
    if (jump)
        screen_controls |= INPUT_JUMP;

    if (!core_update(dt,
                     (screen_controls & INPUT_LEFT) != 0,
                     (screen_controls & INPUT_RIGHT) != 0,
                     (screen_controls & INPUT_JUMP) != 0,
                     &game))
        return SDL_APP_FAILURE;

    return platform_draw(&game)
        ? SDL_APP_CONTINUE
        : SDL_APP_FAILURE;
}

static SDL_AppResult restart_game(void)
{
    if (!core_reset())
        return SDL_APP_FAILURE;

    if (!core_update(0, false, false, false, &game))
        return SDL_APP_FAILURE;

    previous_time = SDL_GetTicks();

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    (void)appstate;

    if (event->type == SDL_EVENT_QUIT)
        return SDL_APP_SUCCESS;

    if (event->type == SDL_EVENT_KEY_DOWN &&
        event->key.key == SDLK_ESCAPE)
        return SDL_APP_SUCCESS;

    if (show_menu) {

        bool start = false;

        if (event->type == SDL_EVENT_KEY_DOWN &&
            event->key.key == SDLK_RETURN &&
            !event->key.repeat)
            start = true;

        if ((event->type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
             event->button.button == SDL_BUTTON_LEFT) ||
             event->type == SDL_EVENT_FINGER_DOWN) {

            SDL_Event converted = *event;

            if (SDL_ConvertEventToRenderCoordinates(
                renderer, &converted)) {

                float x;
                float y;

                if (event->type == SDL_EVENT_FINGER_DOWN) {
                    x = converted.tfinger.x;
                    y = converted.tfinger.y;
                } else {
                    x = converted.button.x;
                    y = converted.button.y;
                }

                if (x >= 280 && x <= 520 &&
                    y >= 228 && y <= 284)
                    start = true;
            }
        }

        if (start) {
            show_menu = false;
            return restart_game();
        }

        return SDL_APP_CONTINUE;
    }

    if (game.status != GAME_PLAYING) {

        if (event->type == SDL_EVENT_KEY_DOWN &&
            event->key.key == SDLK_M &&
            !event->key.repeat) {
            show_menu = true;
            screen_controls = 0;
            return SDL_APP_CONTINUE;
        }

        if (event->type == SDL_EVENT_KEY_DOWN &&
            event->key.key == SDLK_R &&
            !event->key.repeat)
            return restart_game();

        if ((event->type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
             event->button.button == SDL_BUTTON_LEFT) ||
             event->type == SDL_EVENT_FINGER_DOWN) {

            SDL_Event converted = *event;

            if (SDL_ConvertEventToRenderCoordinates(
                renderer, &converted)) {

                float x;
                float y;

                if (event->type == SDL_EVENT_FINGER_DOWN) {
                    x = converted.tfinger.x;
                    y = converted.tfinger.y;
                } else {
                    x = converted.button.x;
                    y = converted.button.y;
                }

                if (y >= 274 && y <= 298) {

                    if (x >= 270 && x <= 395)
                        return restart_game();

                    if (x >= 405 && x <= 530) {
                        show_menu = true;
                        screen_controls = 0;
                        return SDL_APP_CONTINUE;
                    }
                }
            }
        }
    }

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)appstate;
    (void)result;

    core_shutdown();
    platform_close();
}
