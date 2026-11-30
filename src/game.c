#include "game.h"
#include <stddef.h>
#include "high_score.h"

static void game_add_score(Game *game, int points) {
    if (points <= 0) {
        return;
    }

    game->score += points;

    if (game->score > game->high_score) {
        game->high_score = game->score;
        game->high_score_dirty = true;
    }
}

void game_save_record(Game *game) {
    if (!game->high_score_dirty) return;

    if (high_score_save(game->high_score)) {
        game->high_score_dirty = false;
    } else {
        TraceLog(LOG_WARNING, "Failed to save high score");
    }
}

void game_emit(Game *game, GameEventType event) {
    if (!game_events_push(&game->events, event)) {
        TraceLog(LOG_WARNING, "Game event queue full, dropped event %d", (int)event);
    }
}

static void game_start_level(Game *game) {
    game->state = GAME_STATE_PLAYING;
    game->win_timer = 0.0f;
    game->enemy_shoot_timer = 0.0f;
    game->player_shot_requested = false;
    bonus_ship_init(&game->bonus_ship);
    player_place(&game->player, game->screen_width, game->screen_height);
    bullet_pool_init(&game->bullets, game->sprites.bullet);
    eb_pool_init(&game->enemy_bullets);
    shields_init(&game->shields, game->screen_width, game->screen_height);

    game->is_boss_level = game->level == GAME_LEVEL_COUNT;
    if (game->is_boss_level) {
        game->enemies = (EnemyGrid){0};
        boss_init(&game->boss, game->screen_width);
    } else {
        game->boss = (Boss){0};
        enemy_grid_init(&game->enemies, game->level, game->screen_width,
                        game->sprites.enemy_squid, game->sprites.enemy_crab,
                        game->sprites.enemy_octopus);
    }
}

void game_reset(Game *game) {
    game_save_record(game);
    game_events_clear(&game->events);
    game->score = 0;
    game->level = 1;
    game->lives = GAME_STARTING_LIVES;
    game->player_shoot_cooldown = 0.0f;
    player_init(&game->player, game->sprites.player);
    game_start_level(game);
}

void game_next_level(Game *game) {
    if (game->level >= GAME_LEVEL_COUNT) return;

    game->level++;
    game_start_level(game);
}

static void game_finish(Game *game, GameState state, GameEventType event) {
    game->state = state;
    game_emit(game, event);
    game_save_record(game);
}

static void handle_bullet_collisions(Game *game) {
    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            Enemy *e = &game->enemies.enemies[row][col];
            if (!e->alive) continue;

            Rectangle enemy_rect = {
                e->position.x,
                e->position.y,
                (float)ENEMY_WIDTH,
                (float)ENEMY_HEIGHT
            };

            if (bullet_pool_check_hit(&game->bullets, enemy_rect)) {
                e->alive = false;
                game->enemies.alive_count--;
                game_add_score(
                    game,
                    enemy_score_for_type(e->type)
                );
                game_emit(game, GAME_EVENT_ENEMY_HIT);
            }
        }
    }
}

static void enemy_formation_shoot(Game *game) {
    const Enemy *shooters[ENEMY_COLS];
    int total_weight = 0;
    for (int col = 0; col < ENEMY_COLS; col++) {
        shooters[col] = NULL;
        for (int row = ENEMY_ROWS - 1; row >= 0; row--) {
            const Enemy *enemy = &game->enemies.enemies[row][col];
            if (!enemy->alive) continue;

            shooters[col] = enemy;
            total_weight += enemy_shot_weight(enemy->type);
            break;
        }
    }

    if (total_weight == 0) return;

    int roll = GetRandomValue(1, total_weight);
    for (int col = 0; col < ENEMY_COLS; col++) {
        const Enemy *enemy = shooters[col];
        if (!enemy) continue;

        roll -= enemy_shot_weight(enemy->type);
        if (roll > 0) continue;

        Vector2 origin = {
            enemy->position.x + (ENEMY_WIDTH - EB_WIDTH) / 2.0f,
            enemy->position.y + ENEMY_HEIGHT
        };
        if (eb_pool_spawn(&game->enemy_bullets, origin)) {
            game_emit(game, GAME_EVENT_ENEMY_SHOOT);
        }
        return;
    }
}

static float enemy_shot_interval(int level) {
    float interval = 1.2f - (level - 1) * 0.08f;

    if (interval < 0.45f) {
        interval = 0.45f;
    }

    return interval;
}

static void handle_shield_collisions(Game *game) {
    for (int i = 0; i < BULLET_POOL_SIZE; i++) {
        Bullet *b = &game->bullets.bullets[i];
        if (!b->alive) continue;
        Rectangle rect = {
            b->position.x,
            b->position.y,
            (float)BULLET_WIDTH,
            (float)BULLET_HEIGHT
        };
        if (shields_hit(&game->shields, rect)) {
            b->alive = false;
            game->bullets.alive_count--;
            game_emit(game, GAME_EVENT_SHIELD_HIT);
        }
    }
    for (int i = 0; i < EB_POOL_SIZE; i++) {
        EnemyBullet *b = &game->enemy_bullets.bullets[i];
        if (!b->alive) continue;
        Rectangle rect = {
            b->position.x,
            b->position.y,
            (float)EB_WIDTH,
            (float)EB_HEIGHT
        };
        if (shields_hit(&game->shields, rect)) {
            b->alive = false;
            game_emit(game, GAME_EVENT_SHIELD_HIT);
        }
    }
}

static void crush_shields(Game *game) {
    bool crushed = false;
    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            const Enemy *enemy = &game->enemies.enemies[row][col];
            if (!enemy->alive) continue;

            Rectangle rect = {enemy->position.x, enemy->position.y, ENEMY_WIDTH, ENEMY_HEIGHT};
            if (shields_crush(&game->shields, rect)) crushed = true;
        }
    }
    if (crushed) game_emit(game, GAME_EVENT_SHIELD_HIT);
}

static void update_player_shot(Game *game, float dt) {
    game->player_shoot_cooldown -= dt;
    if (game->player_shoot_cooldown < 0.00001f) game->player_shoot_cooldown = 0.0f;
    if (!game->player_shot_requested) return;

    game->player_shot_requested = false;
    if (game->player_shoot_cooldown > 0.0f) return;

    Vector2 muzzle = {
        game->player.position.x + PLAYER_WIDTH / 2.0f,
        game->player.position.y
    };
    if (bullet_pool_spawn(&game->bullets, muzzle)) {
        game->player_shoot_cooldown = PLAYER_SHOT_INTERVAL;
        game_emit(game, GAME_EVENT_PLAYER_SHOOT);
    }
}

void game_update(Game *game, float dt, int movement) {
    if (game->state != GAME_STATE_PAUSED) sprites_update_stars(&game->sprites, dt);
    if (game->state == GAME_STATE_LEVEL_CLEARED) {
        game->win_timer += dt;
        if (game->win_timer >= 2.0f) {
            game_next_level(game);
        }
        return;
    }
    if (game->state != GAME_STATE_PLAYING) return;

    update_player_shot(game, dt);
    player_update(&game->player, dt, game->screen_width, movement);
    bullet_pool_update(&game->bullets, dt);
    eb_pool_update(&game->enemy_bullets, dt, game->screen_height);
    handle_shield_collisions(game);

    if (game->is_boss_level) {
        boss_update(&game->boss, dt, game->screen_width);

        const float boss_interval = 1.5f;
        if (game->boss.shoot_timer >= boss_interval) {
            if (eb_pool_spawn(&game->enemy_bullets, game->boss.position)) {
                game_emit(game, GAME_EVENT_ENEMY_SHOOT);
            }
            game->boss.shoot_timer -= boss_interval;
        }

        Rectangle boss_rect = {game->boss.position.x, game->boss.position.y, BOSS_WIDTH, BOSS_HEIGHT};
        if (bullet_pool_check_hit(&game->bullets, boss_rect)) {
            game->boss.hp--;
            game_emit(game, GAME_EVENT_ENEMY_HIT);
            if (game->boss.hp == 0) {
                game->boss.alive = false;
                game_add_score(game, BOSS_SCORE);
                game_finish(game, GAME_STATE_VICTORY, GAME_EVENT_WIN);
                return;
            }
        }
    } else {
        enemy_grid_update(
            &game->enemies,
            dt,
            game->screen_width
        );
        crush_shields(game);
        bonus_ship_update(
            &game->bonus_ship,
            dt,
            game->screen_width
        );
        if (game->bonus_ship.active) {
            Rectangle bonus_rect = {
                game->bonus_ship.position.x,
                game->bonus_ship.position.y,
                BONUS_SHIP_WIDTH,
                BONUS_SHIP_HEIGHT
            };
            if (bullet_pool_check_hit(&game->bullets, bonus_rect)) {
                game->bonus_ship.active = false;
                game->bonus_ship.spawn_timer = 0.0f;
                game_add_score(game, BONUS_SHIP_SCORE);
                game_emit(game, GAME_EVENT_UFO_HIT);
            }
        }
        handle_bullet_collisions(game);
        if (enemy_grid_is_empty(&game->enemies)) {
            game_emit(game, GAME_EVENT_WIN);
            game->state = GAME_STATE_LEVEL_CLEARED;
            return;
        }
        game->enemy_shoot_timer += dt;
        float shot_interval = enemy_shot_interval(game->level);
        if (game->enemy_shoot_timer >= shot_interval) {
            game->enemy_shoot_timer -= shot_interval;
            enemy_formation_shoot(game);
        }
    }

    Rectangle player_rect = { game->player.position.x, game->player.position.y, PLAYER_WIDTH, PLAYER_HEIGHT };
    if (eb_pool_check_hit_player(&game->enemy_bullets, player_rect)) {
        player_take_damage(&game->player);
        game_emit(game, GAME_EVENT_PLAYER_HIT);
        if (!game->player.alive) {
            game->lives--;
            if (game->lives == 0) {
                game_finish(game, GAME_STATE_LOSE, GAME_EVENT_LOSE);
                return;
            }

            player_init(&game->player, game->sprites.player);
            player_place(&game->player, game->screen_width, game->screen_height);
            eb_pool_init(&game->enemy_bullets);
        }
    }

    if (!game->is_boss_level &&
        enemy_grid_reached_bottom(&game->enemies, (int)game->player.position.y)) {
        game_finish(game, GAME_STATE_LOSE, GAME_EVENT_LOSE);
    }
}
