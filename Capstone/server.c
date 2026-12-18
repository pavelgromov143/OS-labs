#define _GNU_SOURCE
#include "game.h"
#include "io.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define PORT 5050
#define MAX_CLIENTS 32
#define NAME_SIZE 32
#define LINE_SIZE 256
#define INPUT_SIZE 1024

typedef struct Client {
    int fd;
    int active;
    char name[NAME_SIZE];
    char input[INPUT_SIZE];
    size_t input_length;
    Game *game;
} Client;

static Client clients[MAX_CLIENTS];

static void send_message(Client *client, const char *message) {
    if (client == NULL || !client->active) return;
    io_write_text(client->fd, message);
}

static void send_format(Client *client, const char *format, const char *name) {
    char message[LINE_SIZE];
    snprintf(message, sizeof(message), format, name);
    send_message(client, message);
}

static Client *find_client(const char *name) {
    int i;
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].name, name) == 0)
            return &clients[i];
    }
    return NULL;
}

static void finish_game(Client *client, const char *reason) {
    Game *game = client->game;
    Client *other;

    if (game == NULL) return;
    if (game->player[0] == client) other = game->player[1];
    else other = game->player[0];

    client->game = NULL;
    if (other != NULL) {
        other->game = NULL;
        send_message(other, reason);
    }
    game_remove(game);
}

static void start_game(Game *game) {
    game_init(game);
    game->started = 1;
    send_message(game->player[0], "Игра началась. Ваш ход. Используйте FIRE A5.\n");
    send_message(game->player[1], "Игра началась. Ожидайте ход соперника.\n");
}

static void show_board(Client *client) {
    char board[256];
    int player = (client->game->player[0] == client) ? 0 : 1;

    game_format_board(client->game, player, board, sizeof(board));
    send_message(client, "Ваше поле (S — корабль, X — попадание, O — промах):\n");
    send_message(client, board);
    send_message(client, "  1 2 3 4 5 6 7 8 9 10\n");
}

static void fire(Client *client, const char *coordinate) {
    Game *game = client->game;
    int row;
    int column;
    int player;
    GameShotResult result;
    Client *other;
    char message[LINE_SIZE];

    if (game == NULL || !game->started || game->finished) {
        send_message(client, "Вы не в активной игре.\n");
        return;
    }

    player = (game->player[0] == client) ? 0 : 1;
    result = game_shoot_at(game, player, coordinate, &row, &column);
    other = game->player[1 - player];

    if (result == GAME_SHOT_INVALID) {
        send_message(client, "Координата должна быть вида A5.\n");
    } else if (result == GAME_SHOT_NOT_YOUR_TURN) {
        send_message(client, "Сейчас ход соперника.\n");
    } else if (result == GAME_SHOT_ALREADY_USED) {
        send_message(client, "Вы уже стреляли сюда.\n");
    } else if (result == GAME_SHOT_HIT) {
        snprintf(message, sizeof(message), "Попадание %c%d. Стреляйте ещё.\n", 'A' + row, column + 1);
        send_message(client, message);
        snprintf(message, sizeof(message), "Соперник попал по вашему кораблю: %c%d.\n", 'A' + row, column + 1);
        send_message(other, message);
    } else if (result == GAME_SHOT_MISS) {
        snprintf(message, sizeof(message), "Промах %c%d. Ход соперника.\n", 'A' + row, column + 1);
        send_message(client, message);
        snprintf(message, sizeof(message), "Соперник промахнулся %c%d. Ваш ход.\n", 'A' + row, column + 1);
        send_message(other, message);
    } else if (result == GAME_SHOT_WIN) {
        game->finished = 1;
        send_message(client, "Вы победили!\n");
        send_message(other, "Все ваши корабли уничтожены. Вы проиграли.\n");
    }
}

static void command(Client *client, char *line) {
    char cmd[16] = {0};
    char first[NAME_SIZE] = {0};
    char second[NAME_SIZE] = {0};
    int count = sscanf(line, "%15s %31s %31s", cmd, first, second);

    if (count < 1) return;

    if (strcmp(cmd, "CREATE") == 0 && count == 2) {
        Game *game;
        if (client->game != NULL) {
            send_message(client, "Сначала выйдите из игры.\n");
            return;
        }
        game = game_create(first);
        if (game == NULL) {
            send_message(client, "Имя занято или список игр заполнен.\n");
            return;
        }
        game->player[0] = client;
        client->game = game;
        send_format(client, "Игра %s создана. Ожидаем соперника.\n", first);
    } else if (strcmp(cmd, "JOIN") == 0 && count == 2) {
        Game *game = game_find(first);
        if (client->game != NULL || game == NULL || game->started ||
            game->player[1] != NULL || game->invited_only) {
            send_message(client, "Открытая игра недоступна.\n");
            return;
        }
        game->player[1] = client;
        client->game = game;
        start_game(game);
    } else if (strcmp(cmd, "INVITE") == 0 && count == 3) {
        Client *target = find_client(first);
        Game *game;
        if (client->game != NULL || target == NULL || target == client || target->game != NULL) {
            send_message(client, "Игрок недоступен для приглашения.\n");
            return;
        }
        game = game_create(second);
        if (game == NULL) {
            send_message(client, "Имя игры занято.\n");
            return;
        }
        game->player[0] = client;
        game->invited_only = 1;
        game_set_invitee(game, target->name);
        client->game = game;
        snprintf(line, LINE_SIZE, "Приглашение от %s: ACCEPT %s\n", client->name, second);
        send_message(target, line);
    } else if (strcmp(cmd, "ACCEPT") == 0 && count == 2) {
        Game *game = game_find(first);
        if (client->game != NULL || game == NULL || !game->invited_only ||
            game->player[1] != NULL || !game_is_invited(game, client->name)) {
            send_message(client, "Приглашение не найдено.\n");
            return;
        }
        game->player[1] = client;
        client->game = game;
        game->invited_only = 0;
        start_game(game);
    } else if (strcmp(cmd, "FIRE") == 0 && count == 2) {
        fire(client, first);
    } else if (strcmp(cmd, "BOARD") == 0) {
        if (client->game == NULL || !client->game->started)
            send_message(client, "Игра ещё не началась.\n");
        else show_board(client);
    } else if (strcmp(cmd, "LEAVE") == 0) {
        finish_game(client, "Соперник покинул игру.\n");
    } else if (strcmp(cmd, "HELP") == 0) {
        send_message(client, "CREATE имя | JOIN имя | INVITE логин игра | ACCEPT игра | BOARD | FIRE A5 | LEAVE | QUIT\n");
    } else if (strcmp(cmd, "QUIT") == 0) {
        finish_game(client, "Соперник отключился.\n");
        send_message(client, "До свидания.\n");
        client->active = 0;
        syscall(SYS_close, client->fd);
        client->fd = -1;
    } else {
        send_message(client, "Неизвестная команда. Введите HELP.\n");
    }
}

static void disconnect_client(Client *client) {
    if (client->game != NULL)
        finish_game(client, "Соперник отключился.\n");
    if (client->fd >= 0) syscall(SYS_close, client->fd);
    client->fd = -1;
    client->active = 0;
    client->input_length = 0;
}

static void read_client(Client *client) {
    char data[256];
    ssize_t count = syscall(SYS_read, client->fd, data, sizeof(data));
    size_t i;

    if (count <= 0) {
        disconnect_client(client);
        return;
    }

    for (i = 0; i < (size_t)count; i++) {
        char ch = data[i];
        if (ch == '\r') continue;
        if (ch == '\n') {
            client->input[client->input_length] = '\0';
            if (strncmp(client->input, "LOGIN ", 6) == 0) {
                char login[NAME_SIZE];
                if (sscanf(client->input, "LOGIN %31s", login) != 1 || find_client(login) != NULL) {
                    send_message(client, "ERROR: логин уже занят или неверен.\n");
                    disconnect_client(client);
                    return;
                }
                strcpy(client->name, login);
                send_message(client, "LOGIN_OK\nДобро пожаловать. Введите HELP.\n");
            } else if (client->name[0] == '\0') {
                send_message(client, "Сначала выполните LOGIN имя.\n");
            } else {
                command(client, client->input);
                if (!client->active) return;
            }
            client->input_length = 0;
        } else if (client->input_length + 1 < sizeof(client->input)) {
            client->input[client->input_length++] = ch;
        } else {
            client->input_length = 0;
            send_message(client, "Слишком длинная команда.\n");
        }
    }
}

int main(void) {
    struct sockaddr_in address;
    struct pollfd poll_fds[MAX_CLIENTS + 1];
    int server_fd;
    int reuse = 1;
    int i;

    signal(SIGPIPE, SIG_IGN);
    srand((unsigned int)time(NULL));

    server_fd = (int)syscall(SYS_socket, AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return 1;

    syscall(SYS_setsockopt, server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (syscall(SYS_bind, server_fd, &address, sizeof(address)) < 0 ||
        syscall(SYS_listen, server_fd, 16) < 0) {
        syscall(SYS_close, server_fd);
        return 1;
    }

    io_write_text(STDOUT_FILENO, "Сервер запущен. Порт 5050.\n");

    while (1) {
        poll_fds[0].fd = server_fd;
        poll_fds[0].events = POLLIN;
        poll_fds[0].revents = 0;

        for (i = 0; i < MAX_CLIENTS; i++) {
            poll_fds[i + 1].fd = clients[i].active ? clients[i].fd : -1;
            poll_fds[i + 1].events = POLLIN;
            poll_fds[i + 1].revents = 0;
        }

        if (syscall(SYS_poll, poll_fds, MAX_CLIENTS + 1, -1) < 0) {
            if (errno == EINTR) continue;
            break;
        }

        if (poll_fds[0].revents & POLLIN) {
            int fd = (int)syscall(SYS_accept, server_fd, NULL, NULL);
            if (fd >= 0) {
                int slot = -1;
                for (i = 0; i < MAX_CLIENTS; i++) {
                    if (!clients[i].active) { slot = i; break; }
                }
                if (slot < 0) {
                    io_write_text(fd, "Сервер занят.\n");
                    syscall(SYS_close, fd);
                } else {
                    memset(&clients[slot], 0, sizeof(clients[slot]));
                    clients[slot].fd = fd;
                    clients[slot].active = 1;
                    send_message(&clients[slot], "Введите LOGIN имя\n");
                }
            }
        }

        for (i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].active &&
                (poll_fds[i + 1].revents & (POLLIN | POLLHUP | POLLERR))) {
                if (poll_fds[i + 1].revents & POLLIN) read_client(&clients[i]);
                else disconnect_client(&clients[i]);
            }
        }
    }

    syscall(SYS_close, server_fd);
    return 0;
}
