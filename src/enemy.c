#include "enemy.h"

void enemy_grid_init(EnemyGrid *grid, int level, int screen_width, Texture2D sprite_squid, Texture2D sprite_crab, Texture2D sprite_octopus) {
    grid->direction = 1;
    grid->movement_state = ENEMY_MOVE_RIGHT;
    grid->speed = ENEMY_SPEED + (level - 1) * 20.0f; 
    if (grid->speed > 240.0f) {
        grid->speed = 240.0f;
    }
    grid->alive_count = ENEMY_ROWS * ENEMY_COLS;

    const int width = ENEMY_COLS * ENEMY_WIDTH + (ENEMY_COLS - 1) * ENEMY_GAP_X;
    const float left = (screen_width - width) / 2.0f;
    const float start_y = ENEMY_TOP_MARGIN + (level - 1) * 10.0f;
    const EnemyType row_types[ENEMY_ROWS] = {ENEMY_SQUID, ENEMY_CRAB, ENEMY_CRAB, ENEMY_OCTOPUS};
    const Texture2D sprites[] = {
        [ENEMY_SQUID] = sprite_squid,
        [ENEMY_CRAB] = sprite_crab,
        [ENEMY_OCTOPUS] = sprite_octopus
    };

    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            Enemy *e = &grid->enemies[row][col];
            e->position.x = left + col * (ENEMY_WIDTH + ENEMY_GAP_X);
            e->position.y = start_y + row * (ENEMY_HEIGHT + ENEMY_GAP_Y);
            e->alive = true;
            e->type = row_types[row];
            e->sprite = sprites[e->type];
        }
    }
}

int enemy_score_for_type(EnemyType type) {
    static const int score[] = {[ENEMY_SQUID] = 30, [ENEMY_CRAB] = 20, [ENEMY_OCTOPUS] = 10};
    return score[type];
}

int enemy_shot_weight(EnemyType type) {
    static const int weight[] = {[ENEMY_SQUID] = 3, [ENEMY_CRAB] = 2, [ENEMY_OCTOPUS] = 1};
    return weight[type];
}

static void enemy_grid_bounds(const EnemyGrid *grid, float *min_x, float *max_x) {
    float min = 1e9f;
    float max = -1e9f;
    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            const Enemy *e = &grid->enemies[row][col];
            if (!e->alive) continue;
            if (e->position.x < min) min = e->position.x;
            float right = e->position.x + ENEMY_WIDTH;
            if (right > max) max = right;
        }
    }
    *min_x = min;
    *max_x = max;
}


void enemy_grid_update(EnemyGrid *grid, float dt, int screen_width) {
    if (grid->alive_count == 0) return;
    switch (grid->movement_state) {
        case ENEMY_MOVE_RIGHT:
        case ENEMY_MOVE_LEFT: {
            const int total = ENEMY_ROWS * ENEMY_COLS;
            float speed = grid->speed * (1.0f + (total - grid->alive_count) / (float)(total - 1));

            float min_x, max_x;
            enemy_grid_bounds(grid, &min_x, &max_x);
            float dx = speed * grid->direction * dt;
            bool hit_edge = false;
            if (grid->direction > 0 && max_x + dx >= screen_width) {
                dx = screen_width - max_x;
                hit_edge = true;
            } else if (grid->direction < 0 && min_x + dx <= 0.0f) {
                dx = -min_x;
                hit_edge = true;
            }
            for (int row = 0; row < ENEMY_ROWS; row++) {
                for (int col = 0; col < ENEMY_COLS; col++) {
                    Enemy *e = &grid->enemies[row][col];

                    if (!e->alive) continue;

                    e->position.x += dx;
                }
            }
            if (hit_edge) {
                grid->direction = -grid->direction;
                grid->movement_state = ENEMY_MOVE_DROP;
            }
            break;
        }
        case ENEMY_MOVE_DROP: {
            for (int row = 0; row < ENEMY_ROWS; row++) {
                for (int col = 0; col < ENEMY_COLS; col++) {
                    Enemy *e = &grid->enemies[row][col];

                    if (!e->alive) continue;

                    e->position.y += ENEMY_DROP;
                }
            }
            grid->speed += 5.0f;
            if (grid->speed > 260.0f) {
                grid->speed = 260.0f;
            }
            if (grid->direction > 0) {
                grid->movement_state = ENEMY_MOVE_RIGHT;
            } else {
                grid->movement_state = ENEMY_MOVE_LEFT;
            }
            break;
        }
    }
}


void enemy_grid_draw(const EnemyGrid *grid) {
    for (int row = 0; row < ENEMY_ROWS; row++) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            const Enemy *e = &grid->enemies[row][col];
            if (!e->alive) continue;
            DrawTextureEx(e->sprite, e->position, 0.0f, 3.0f, WHITE);
        }
    }
}

bool enemy_grid_is_empty(const EnemyGrid *grid) {
    return grid->alive_count == 0;
}

bool enemy_grid_reached_bottom(const EnemyGrid *grid, int y_threshold) {
    for (int row = ENEMY_ROWS - 1; row >= 0; row--) {
        for (int col = 0; col < ENEMY_COLS; col++) {
            const Enemy *e = &grid->enemies[row][col];
            if (!e->alive) continue;
            if (e->position.y + ENEMY_HEIGHT >= y_threshold) return true;
        }
    }
    return false;
}
