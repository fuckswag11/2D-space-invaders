#ifndef MENU_LAYOUT_H
#define MENU_LAYOUT_H

#include "game.h"

static inline Rectangle menu_start_rect(const Game *game) {
    return (Rectangle){
        (game->screen_width - 240) / 2.0f,
        222.0f,
        240.0f,
        50.0f
    };
}

static inline Rectangle menu_exit_rect(const Game *game) {
    return (Rectangle){
        (game->screen_width - 240) / 2.0f,
        288.0f,
        240.0f,
        50.0f
    };
}

static inline Rectangle game_over_restart_rect(const Game *game) {
    return (Rectangle){
        (game->screen_width - 240) / 2.0f,
        255.0f,
        240.0f,
        50.0f
    };
}

static inline Rectangle game_over_menu_rect(const Game *game) {
    return (Rectangle){
        (game->screen_width - 240) / 2.0f,
        316.0f,
        240.0f,
        50.0f
    };
}

#endif
