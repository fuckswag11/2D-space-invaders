#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "enemy.h"
#include "bullet.h"
#include "sprites.h"
#include "boss.h"           
#include "enemy_bullet.h"
#include "bonus_ship.h"
#include "shields.h"
#include "game_events.h"

#define GAME_LEVEL_COUNT 5
#define GAME_STARTING_LIVES 3
#define PLAYER_SHOT_INTERVAL 0.20f

typedef enum {
    GAME_STATE_PLAYING,
    GAME_STATE_LEVEL_CLEARED,
    GAME_STATE_VICTORY,
    GAME_STATE_PAUSED,
    GAME_STATE_LOSE,
    GAME_STATE_MENU
} GameState;

typedef struct {
    Player          player;
    EnemyGrid       enemies;
    BulletPool      bullets;
    EnemyBulletPool enemy_bullets;
    Boss            boss;
    Shields         shields;
    BonusShip       bonus_ship;      
    bool            is_boss_level; 
    GameSprites     sprites;
    GameState       state;
    int             score;
    int             high_score;
    bool            high_score_dirty;
    int             lives;
    float           player_shoot_cooldown;
    bool            player_shot_requested;
    int             level;
    float           win_timer;
    float           enemy_shoot_timer;
    int             screen_width;
    int             screen_height;
    GameEventQueue  events;
} Game;

void game_reset(Game *game);
void game_update(Game *game, float dt, int movement);
void game_next_level(Game *game);
void game_emit(Game *game, GameEventType event);
void game_save_record(Game *game);

#endif
