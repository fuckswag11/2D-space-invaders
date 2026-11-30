#include <raylib.h>
#include "game.h"
#include "controller.h"
#include "render.h"
#include "audio_system.h"
#include "high_score.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 450

#define FIXED_DT (1.0f / 60.0f)
#define MAX_FRAME_TIME 0.25f

typedef struct {
    float  accumulator;
    double lastTime;
} GameClock;

static void clock_init(GameClock *clock) {
    clock->accumulator = 0.0f;
    clock->lastTime = GetTime();
}

static int clock_tick(GameClock *clock) {
    double now = GetTime();
    float frameTime = (float)(now - clock->lastTime);
    clock->lastTime = now;

    if (frameTime > MAX_FRAME_TIME) frameTime = MAX_FRAME_TIME;

    clock->accumulator += frameTime;

    int steps = 0;
    while (clock->accumulator >= FIXED_DT) {
        clock->accumulator -= FIXED_DT;
        steps++;
    }
    return steps;
}

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Space Invaders");
    SetExitKey(KEY_NULL);
    if (!IsWindowReady()) return 1;

    Game game = {
        .screen_width = SCREEN_WIDTH,
        .screen_height = SCREEN_HEIGHT,
        .state = GAME_STATE_MENU,
        .high_score = high_score_load()
    };
    if (!sprites_load(&game.sprites)) {
        CloseWindow();
        return 1;
    }

    InitAudioDevice();
    AudioSystem audio;
    audio_system_init(&audio);
    SetTargetFPS(60);

    GameClock clock;
    clock_init(&clock);
    while (!WindowShouldClose()) {
        if (controller_handle_input(&game)) break;

        audio_system_process(&audio, &game.events);
        int movement = controller_movement();
        int steps = clock_tick(&clock);
        for (int i = 0; i < steps; i++) {
            game_update(&game, FIXED_DT, movement);
            audio_system_process(&audio, &game.events);
        }

        BeginDrawing();
        game_draw(&game);
        EndDrawing();
    }

    game_save_record(&game);
    sprites_unload(&game.sprites);
    audio_system_unload(&audio);
    if (IsAudioDeviceReady()) CloseAudioDevice();
    CloseWindow();
    return 0;
}
