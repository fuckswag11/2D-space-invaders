#include "controller.h"
#include "menu_layout.h"

static bool clicked(Rectangle rect) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(GetMousePosition(), rect);
}

bool controller_handle_input(Game *game) {
    switch (game->state) {
        case GAME_STATE_MENU:
            if (IsKeyPressed(KEY_ENTER) || clicked(menu_start_rect(game))) {
                game_reset(game);
            } else if (clicked(menu_exit_rect(game))) {
                return true;
            }
            break;
        case GAME_STATE_LOSE:
        case GAME_STATE_VICTORY:
            if (IsKeyPressed(KEY_R) || clicked(game_over_restart_rect(game))) {
                game_reset(game);
            } else if (IsKeyPressed(KEY_M) || clicked(game_over_menu_rect(game))) {
                game_save_record(game);
                game->state = GAME_STATE_MENU;
            }
            break;
        case GAME_STATE_PAUSED:
            if (IsKeyPressed(KEY_ESCAPE)) game->state = GAME_STATE_PLAYING;
            break;
        case GAME_STATE_PLAYING:
            if (IsKeyPressed(KEY_ESCAPE)) {
                game->player_shot_requested = false;
                game->state = GAME_STATE_PAUSED;
            } else if (IsKeyPressed(KEY_R)) {
                game_reset(game);
            } else if (IsKeyPressed(KEY_N) && !game->is_boss_level) {
                game_next_level(game);
            } else if (IsKeyPressed(KEY_SPACE)) {
                game->player_shot_requested = true;
            }
            break;
        case GAME_STATE_LEVEL_CLEARED:
            break;
    }
    return false;
}

int controller_movement(void) {
    bool left = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
    bool right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
    return right - left;
}
