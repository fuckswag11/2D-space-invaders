#undef NDEBUG
#include <assert.h>
#include <math.h>

#include "game.h"
#include "high_score.h"

static int save_count;
static int saved_score;

bool high_score_save(int score) {
    save_count++;
    saved_score = score;
    return true;
}

static const float dt = 1.0f / 60.0f;

static Game new_game(void) {
    Game game = {.screen_width = 800, .screen_height = 450};
    game_reset(&game);
    return game;
}

static bool has_event(const Game *game, GameEventType event) {
    for (int i = 0; i < game->events.count; i++) {
        if (game->events.items[i] == event) return true;
    }
    return false;
}

static void test_formation(void) {
    Game game = new_game();
    Enemy *first = &game.enemies.enemies[0][0];
    Enemy *last = &game.enemies.enemies[0][ENEMY_COLS - 1];
    assert(first->position.x == 800 - last->position.x - ENEMY_WIDTH);
    assert(game.enemies.enemies[1][0].type == game.enemies.enemies[2][0].type);
    assert(enemy_score_for_type(ENEMY_CRAB) == 20);
    assert(enemy_shot_weight(ENEMY_SQUID) > enemy_shot_weight(ENEMY_CRAB));
    assert(enemy_shot_weight(ENEMY_CRAB) > enemy_shot_weight(ENEMY_OCTOPUS));

    float initial_x = first->position.x;
    game_update(&game, dt, 0);
    assert(fabsf(first->position.x - initial_x - ENEMY_SPEED * dt) < 0.001f);

    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            game.enemies.enemies[row][col].alive = false;
        }
    }
    first->alive = true;
    game.enemies.alive_count = 1;
    initial_x = first->position.x;
    game_update(&game, dt, 0);
    assert(fabsf(first->position.x - initial_x - 2 * ENEMY_SPEED * dt) < 0.001f);

    first->alive = false;
    game.enemies.alive_count = 0;
    game_update(&game, dt, 0);
    assert(game.state == GAME_STATE_LEVEL_CLEARED && has_event(&game, GAME_EVENT_WIN));
    for (int i = 0; i < 121; i++) game_update(&game, dt, 0);
    assert(game.level == 2 && game.state == GAME_STATE_PLAYING);
}

static void test_shields_and_enemy_fire(void) {
    Game game = new_game();
    ShieldTile *tile = &game.shields.tiles[0][0][1];
    Vector2 origin = {tile->rect.x, tile->rect.y};
    assert(eb_pool_spawn(&game.enemy_bullets, origin));
    game_update(&game, 0.0f, 0);
    assert(tile->hp == SHIELD_MAX_HP - 1);
    assert(has_event(&game, GAME_EVENT_SHIELD_HIT));

    game_events_clear(&game.events);
    Enemy *enemy = &game.enemies.enemies[0][0];
    enemy->position = origin;
    game_update(&game, 0.0f, 0);
    assert(tile->hp == 0 && has_event(&game, GAME_EVENT_SHIELD_HIT));

    game_events_clear(&game.events);
    for (int i = 0; i < EB_POOL_SIZE; i++) {
        assert(eb_pool_spawn(&game.enemy_bullets, (Vector2){0, 0}));
    }
    assert(!eb_pool_spawn(&game.enemy_bullets, origin));
    game.enemy_shoot_timer = 2.0f;
    game_update(&game, dt, 0);
    assert(!has_event(&game, GAME_EVENT_ENEMY_SHOOT));
    game.enemy_bullets.bullets[0].alive = false;
    game.enemy_shoot_timer = 2.0f;
    game_update(&game, dt, 0);
    assert(has_event(&game, GAME_EVENT_ENEMY_SHOOT));
}

static void hit_player(Game *game) {
    assert(eb_pool_spawn(&game->enemy_bullets, game->player.position));
    game_update(game, 0.0f, 0);
}

static void test_health_and_loss(void) {
    Game game = new_game();
    hit_player(&game);
    assert(game.player.hp == PLAYER_MAX_HP - 1);
    game_next_level(&game);
    assert(game.player.hp == PLAYER_MAX_HP - 1 && game.lives == GAME_STARTING_LIVES);

    for (int i = 0; i < PLAYER_MAX_HP - 1; i++) hit_player(&game);
    assert(game.player.hp == PLAYER_MAX_HP && game.lives == GAME_STARTING_LIVES - 1);
    assert(game.state == GAME_STATE_PLAYING && has_event(&game, GAME_EVENT_PLAYER_HIT));

    int hits_left = game.lives * PLAYER_MAX_HP;
    for (int hit = 0; hit < hits_left; hit++) hit_player(&game);
    assert(game.state == GAME_STATE_LOSE && game.lives == 0);
    assert(has_event(&game, GAME_EVENT_LOSE));
}

static void test_player_shot_and_pause(void) {
    Game game = new_game();
    game.player_shot_requested = true;
    game_update(&game, dt, 0);
    assert(game.bullets.alive_count == 1 && has_event(&game, GAME_EVENT_PLAYER_SHOOT));

    game_events_clear(&game.events);
    game.state = GAME_STATE_PAUSED;
    game.sprites.stars[0] = (Star){.brightness = 0.5f, .speed = 0.25f};
    game_update(&game, dt, 1);
    assert(game.sprites.stars[0].brightness == 0.5f);
    assert(game.player_shoot_cooldown == PLAYER_SHOT_INTERVAL);

    game.state = GAME_STATE_PLAYING;
    for (int i = 0; i < 11; i++) {
        game.player_shot_requested = true;
        game_update(&game, dt, 0);
        assert(!has_event(&game, GAME_EVENT_PLAYER_SHOOT));
    }

    game.player_shot_requested = true;
    game_update(&game, dt, 0);
    assert(game.bullets.alive_count == 2 && has_event(&game, GAME_EVENT_PLAYER_SHOOT));
    assert(game.sprites.stars[0].brightness > 0.5f);
}

static void test_invasion(void) {
    Game game = new_game();
    Enemy *enemy = &game.enemies.enemies[0][ENEMY_COLS - 1];
    enemy->position.y = game.player.position.y - ENEMY_HEIGHT;
    game_update(&game, 0.0f, 0);
    assert(game.state == GAME_STATE_LOSE && has_event(&game, GAME_EVENT_LOSE));
}

static void test_bonus_boss_and_record(void) {
    Game game = new_game();
    game.bonus_ship.active = true;
    game.bonus_ship.position = (Vector2){100, BONUS_SHIP_Y};
    assert(bullet_pool_spawn(&game.bullets, (Vector2){120, BONUS_SHIP_Y + BULLET_HEIGHT}));
    game_update(&game, 0.0f, 0);
    assert(!game.bonus_ship.active && has_event(&game, GAME_EVENT_UFO_HIT));
    assert(game.score == BONUS_SHIP_SCORE && game.high_score_dirty && save_count == 0);

    for (int level = 1; level < GAME_LEVEL_COUNT; level++) game_next_level(&game);
    assert(game.is_boss_level && game.enemies.alive_count == 0);
    game_next_level(&game);
    assert(game.level == GAME_LEVEL_COUNT);

    game_events_clear(&game.events);
    game.boss.hp = 1;
    float x = game.screen_width / 2.0f + 200.0f;
    assert(bullet_pool_spawn(&game.bullets, (Vector2){x + 15, 100 + BULLET_HEIGHT}));
    game_update(&game, 0.0f, 0);
    assert(!game.boss.alive && game.state == GAME_STATE_VICTORY);
    assert(game.score == BONUS_SHIP_SCORE + BOSS_SCORE);
    assert(has_event(&game, GAME_EVENT_ENEMY_HIT) && has_event(&game, GAME_EVENT_WIN));
    game_save_record(&game);
    assert(save_count == 1 && saved_score == game.score && !game.high_score_dirty);
    game_update(&game, 3.0f, 0);
    assert(game.level == GAME_LEVEL_COUNT && game.state == GAME_STATE_VICTORY);
}

int main(void) {
    test_formation();
    test_shields_and_enemy_fire();
    test_health_and_loss();
    test_player_shot_and_pause();
    test_invasion();
    test_bonus_boss_and_record();
    return 0;
}
