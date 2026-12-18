#include "game.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define SHIP_COUNT 5
#define TOTAL_SHIP_CELLS 17

static const int ship_lengths[SHIP_COUNT] = {5, 4, 3, 3, 2};

static Game games[GAME_LIMIT];

Game *game_find(const char *name) {
    for (int i = 0; i < GAME_LIMIT; ++i)
        if (games[i].used && strcmp(games[i].name, name) == 0) return &games[i];
    return NULL;
}

Game *game_create(const char *name) {
    if (game_find(name)) return NULL;
    for (int i = 0; i < GAME_LIMIT; ++i) {
        if (!games[i].used) {
            memset(&games[i], 0, sizeof(games[i]));
            games[i].used = 1;
            snprintf(games[i].name, sizeof(games[i].name), "%s", name);
            return &games[i];
        }
    }
    return NULL;
}

void game_remove(Game *game) {
    if (game) memset(game, 0, sizeof(*game));
}

void game_set_invitee(Game *game, const char *name) {
    if (game) snprintf(game->invitee, sizeof(game->invitee), "%s", name);
}

int game_is_invited(const Game *game, const char *name) {
    return game && strcmp(game->invitee, name) == 0;
}

static int can_place_ship(char board[BOARD_SIZE][BOARD_SIZE],
                          int row, int column, int length, int horizontal) {
    if (horizontal && column + length > BOARD_SIZE) return 0;
    if (!horizontal && row + length > BOARD_SIZE) return 0;

    for (int i = 0; i < length; ++i) {
        int r = row + (horizontal ? 0 : i);
        int c = column + (horizontal ? i : 0);

        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                int nr = r + dr;
                int nc = c + dc;
                if (nr >= 0 && nr < BOARD_SIZE &&
                    nc >= 0 && nc < BOARD_SIZE && board[nr][nc] == 'S')
                    return 0;
            }
        }
    }
    return 1;
}

static void place_fleet(char board[BOARD_SIZE][BOARD_SIZE]) {
    memset(board, '.', BOARD_SIZE * BOARD_SIZE);

    for (int ship = 0; ship < SHIP_COUNT; ++ship) {
        int length = ship_lengths[ship];
        int placed = 0;

        while (!placed) {
            int horizontal = rand() % 2;
            int row = rand() % BOARD_SIZE;
            int column = rand() % BOARD_SIZE;

            if (!can_place_ship(board, row, column, length, horizontal))
                continue;

            for (int i = 0; i < length; ++i) {
                int r = row + (horizontal ? 0 : i);
                int c = column + (horizontal ? i : 0);
                board[r][c] = 'S';
            }
            placed = 1;
        }
    }
}

void game_init(Game *game) {
    if (game == NULL) return;

    place_fleet(game->board[0]);
    place_fleet(game->board[1]);
    game->ships_left[0] = TOTAL_SHIP_CELLS;
    game->ships_left[1] = TOTAL_SHIP_CELLS;
    game->turn = 0;
    game->finished = 0;
}

GameShotResult game_shoot(Game *game, int player_index, int row, int column) {
    if (game == NULL || player_index < 0 || player_index > 1 ||
        row < 0 || row >= BOARD_SIZE ||
        column < 0 || column >= BOARD_SIZE ||
        !game->started || game->finished)
        return GAME_SHOT_INVALID;

    if (game->turn != player_index)
        return GAME_SHOT_NOT_YOUR_TURN;

    int enemy = 1 - player_index;
    char *cell = &game->board[enemy][row][column];

    if (*cell == 'X' || *cell == 'O')
        return GAME_SHOT_ALREADY_USED;

    if (*cell == 'S') {
        *cell = 'X';
        --game->ships_left[enemy];
        if (game->ships_left[enemy] == 0)
            return GAME_SHOT_WIN;
        return GAME_SHOT_HIT;
    }

    *cell = 'O';
    game->turn = enemy;
    return GAME_SHOT_MISS;
}

GameShotResult game_shoot_at(Game *game, int player, const char *coordinate,
                             int *row, int *column) {
    char letter = coordinate[0], *end;
    long number = strtol(coordinate + 1, &end, 10);
    if (letter >= 'a' && letter <= 'j') letter -= 'a' - 'A';
    if (letter < 'A' || letter > 'J' || end == coordinate + 1 || *end ||
        number < 1 || number > 10) return GAME_SHOT_INVALID;
    *row = letter - 'A';
    *column = (int)number - 1;
    return game_shoot(game, player, *row, *column);
}

void game_format_board(const Game *game, int player, char *buffer, size_t size) {
    size_t used = 0;
    for (int row = 0; row < BOARD_SIZE && used < size; ++row) {
        int n = snprintf(buffer + used, size - used, "%c ", 'A' + row);
        if (n < 0 || (size_t)n >= size - used) return;
        used += (size_t)n;
        for (int col = 0; col < BOARD_SIZE && used < size; ++col) {
            n = snprintf(buffer + used, size - used, "%c ", game->board[player][row][col]);
            if (n < 0 || (size_t)n >= size - used) return;
            used += (size_t)n;
        }
        n = snprintf(buffer + used, size - used, "\n");
        if (n < 0 || (size_t)n >= size - used) return;
        used += (size_t)n;
    }
}
