#include "render.h"
#include "menu_layout.h"

static void draw_centered_text(const char *text, int y, int size, Color color, int screen_width) {
    int width = MeasureText(text, size);
    DrawText(text, (screen_width - width) / 2, y, size, color);
}


static void draw_menu_button(
    const char *text,
    Rectangle rect,
    Color color
) {
    bool hovered = CheckCollisionPointRec(
        GetMousePosition(), rect
    );

    DrawRectangleRec(rect, color);

    DrawRectangleLinesEx(
        rect,
        hovered ? 3.0f : 1.0f,
        hovered ? WHITE : GRAY
    );

    int font_size = 24;
    int text_width = MeasureText(text, font_size);

    DrawText(
        text,
        (int)(rect.x + (rect.width - text_width) / 2),
        (int)(rect.y + (rect.height - font_size) / 2),
        font_size,
        WHITE
    );
}

static void draw_menu(const Game *game) {
    const char *title = "SPACE INVADERS";
    int title_size = 48;

    DrawText(
        title,
        (game->screen_width -
         MeasureText(title, title_size)) / 2,
        95,
        title_size,
        GREEN
    );

    const char *subtitle = "DEFEND THE GALAXY";

    DrawText(
        subtitle,
        (game->screen_width -
         MeasureText(subtitle, 20)) / 2,
        165,
        20,
        LIGHTGRAY
    );

    draw_menu_button(
        "START GAME",
        menu_start_rect(game),
        (Color){35, 110, 75, 255}
    );

    draw_menu_button(
        "EXIT",
        menu_exit_rect(game),
        (Color){40, 50, 80, 255}
    );

    const char *hint = "ENTER - Start | Mouse - Select";

    DrawText(
        hint,
        (game->screen_width - MeasureText(hint, 16)) / 2,
        370,
        16,
        GRAY
    );
    const char *record = TextFormat(
        "HIGH SCORE: %d",
        game->high_score
    );

    DrawText(
        record,
        (game->screen_width - MeasureText(record, 20)) / 2,
        410,
        20,
        GOLD
    );
}

static void draw_game_over(const Game *game) {
    draw_centered_text(
        game->state == GAME_STATE_VICTORY ? "YOU WIN!" : "GAME OVER",
        90,
        52,
        game->state == GAME_STATE_VICTORY ? GREEN : RED,
        game->screen_width
    );

    draw_centered_text(
        TextFormat("FINAL SCORE: %d", game->score),
        165,
        28,
        YELLOW,
        game->screen_width
    );

    draw_centered_text(
        TextFormat("LEVEL REACHED: %d", game->level),
        205,
        22,
        LIGHTGRAY,
        game->screen_width
    );
    draw_centered_text(
        TextFormat("HIGH SCORE: %d", game->high_score),
        232,
        18,
        GOLD,
        game->screen_width
    );
    draw_menu_button(
        "RESTART",
        game_over_restart_rect(game),
        (Color){35, 110, 75, 255}
    );

    draw_menu_button(
        "MAIN MENU",
        game_over_menu_rect(game),
        (Color){40, 50, 80, 255}
    );

    draw_centered_text(
        "R - Restart  |  M - Main Menu",
        397,
        16,
        GRAY,
        game->screen_width
    );
}

static void draw_hud(const Game *game) {
    const int hud_height = 28;
    const int y = game->screen_height - hud_height;

    DrawRectangle(
        0, y,
        game->screen_width,
        hud_height,
        (Color){23, 37, 61, 255}
    );

    DrawLine(
        0, y,
        game->screen_width, y,
        (Color){100, 135, 170, 255}
    );

    DrawText(
    TextFormat("SCORE %d", game->score),
    12, y + 6, 14, RAYWHITE
    );

    DrawText(
        TextFormat("BEST %d", game->high_score),
        150, y + 6, 14, GOLD
    );

    DrawText(
        TextFormat("LVL %d/%d", game->level, GAME_LEVEL_COUNT),
        310, y + 6, 14, RAYWHITE
    );

    DrawText(
        TextFormat("HP %d/%d", game->player.hp, game->player.max_hp),
        385, y + 6, 14, RAYWHITE
    );

    DrawText(TextFormat("LIVES %d", game->lives), 443, y + 6, 12, RAYWHITE);

    if (game->is_boss_level) {
        DrawText(
            TextFormat(
                "BOSS %d/%d",
                game->boss.hp,
                BOSS_MAX_HP
            ),
            520, y + 6, 15, RAYWHITE
        );

        // Полоса здоровья босса
        int bar_width = 150;
        int filled = (int)(
            (float)game->boss.hp /
            BOSS_MAX_HP * bar_width
        );

        if (filled < 0) filled = 0;
        if (filled > bar_width) filled = bar_width;

        DrawRectangle(
            626, y + 10,
            bar_width, 9, DARKGRAY
        );

        DrawRectangle(
            626, y + 10,
            filled, 9, RED
        );
    } else {
        DrawText(
            TextFormat(
                "ENEMIES %d",
                game->enemies.alive_count
            ),
            580, y + 6, 16, LIGHTGRAY
        );
    }
}

void game_draw(const Game *game) {
    ClearBackground((Color){ 10, 10, 25, 255 });

    sprites_draw_stars(&game->sprites);
    if (game->state == GAME_STATE_MENU) {
        draw_menu(game);
        return;
    }
    if (game->state == GAME_STATE_LOSE || game->state == GAME_STATE_VICTORY) {
        draw_game_over(game);
        return;
    }
    shields_draw(&game->shields);

    if (!game->is_boss_level) {
        bonus_ship_draw(&game->bonus_ship);
    }   
    player_draw(&game->player);
    bullet_pool_draw(&game->bullets);
    eb_pool_draw(&game->enemy_bullets);
    if (game->state == GAME_STATE_LEVEL_CLEARED) {
        draw_centered_text("LEVEL CLEARED!", 180, 50, GREEN, game->screen_width);
        draw_centered_text("Get ready for the next level...", 250, 20, LIME, game->screen_width);
    }
    if (game->is_boss_level) {
        boss_draw(&game->boss);
    } else {
        enemy_grid_draw(&game->enemies);
    }
    if (game->state == GAME_STATE_PAUSED) {
        DrawRectangle(
            0,
            0,
            game->screen_width,
            game->screen_height,
            Fade(BLACK, 0.70f)
        );
        draw_centered_text(
            "PAUSED",
            game->screen_height / 2 - 55,
            54,
            WHITE,
            game->screen_width
        );
        draw_centered_text(
            "ESC - Continue",
            game->screen_height / 2 + 20,
            22,
            LIGHTGRAY,
            game->screen_width
        );
    }
    draw_hud(game);
}
