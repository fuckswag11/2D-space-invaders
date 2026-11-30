#include "player.h"

void player_init(Player *player, Texture2D sprite) {
    player->sprite = sprite;
    player->speed = PLAYER_SPEED;
    player->alive = true;
    player->hp = PLAYER_MAX_HP;
    player->max_hp = PLAYER_MAX_HP;
}

void player_place(Player *player, int screen_width, int screen_height) {
    player->position.x = (screen_width - PLAYER_WIDTH) / 2.0f;
    player->position.y = screen_height - PLAYER_HEIGHT - PLAYER_BOTTOM_MARGIN;
}

void player_update(Player *player, float dt, int screen_width, int movement) {
    player->position.x += movement * player->speed * dt;

    if (player->position.x < 0) player->position.x = 0;
    if (player->position.x + PLAYER_WIDTH > screen_width) player->position.x = screen_width - PLAYER_WIDTH;
}

void player_draw(const Player *player) {
    DrawTextureEx(player->sprite, player->position, 0.0f, 3.0f, WHITE);
}

void player_take_damage(Player *player) {
    player->hp--;
    if (player->hp <= 0) {
        player->alive = false;
    }
}
