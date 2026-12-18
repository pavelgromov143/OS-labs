#ifndef GAME_H
#define GAME_H

#include <stddef.h>

#define BOARD_SIZE 10
#define GAME_LIMIT 32
#define GAME_NAME_SIZE 32

typedef struct Client Client;

typedef enum {
    GAME_SHOT_INVALID = -1,
    GAME_SHOT_NOT_YOUR_TURN,
    GAME_SHOT_ALREADY_USED,
    GAME_SHOT_MISS,
    GAME_SHOT_HIT,
    GAME_SHOT_WIN
} GameShotResult;

typedef struct Game {
    int used;
    char name[GAME_NAME_SIZE];
    char invitee[GAME_NAME_SIZE];
    Client *player[2];
    int invited_only;
    char board[2][BOARD_SIZE][BOARD_SIZE];
    int ships_left[2];
    int turn;
    int started;
    int finished;
} Game;

Game *game_find(const char *name);
Game *game_create(const char *name);
void game_remove(Game *game);
void game_set_invitee(Game *game, const char *name);
int game_is_invited(const Game *game, const char *name);
void game_init(Game *game);
GameShotResult game_shoot(Game *game, int player, int row, int column);
GameShotResult game_shoot_at(Game *game, int player, const char *coordinate,
                             int *row, int *column);
void game_format_board(const Game *game, int player, char *buffer, size_t size);

#endif
