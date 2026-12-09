#ifndef FUNC_H
#define FUNC_H

#include <stddef.h>

#define MAX_USERS 20
#define MAX_RECORDS 200
#define ID_LENGTH 32
#define PASSWORD_LENGTH 32
#define NICKNAME_LENGTH 64
#define GAME_NAME_LENGTH 48
#define GAME_TYPE_COUNT 4

typedef struct {
    char id[ID_LENGTH];
    char password[PASSWORD_LENGTH];
    char nickname[NICKNAME_LENGTH];
    int chip_balance;
    int games_played;
    int total_wins;
    int total_losses;
    int total_draws;
    unsigned int achievement_flags;
    int games_played_by_game[GAME_TYPE_COUNT];
    int games_won_by_game[GAME_TYPE_COUNT];
} Player;

typedef enum {
    GAME_LOSS,
    GAME_DRAW,
    GAME_WIN
} GameResult;

typedef struct {
    char game_name[GAME_NAME_LENGTH];
    int bet;
    GameResult result;
    int payout;
    int balance_after;
} GameRecord;

typedef struct {
    Player players[MAX_USERS];
    size_t player_count;
    GameRecord records[MAX_RECORDS];
    size_t record_count;
    int current_player_index;
} AppState;

/* 프로그램 진입 및 메뉴 */
int initialize_app(void);
void run_app_loop(void);
void shutdown_app(void);
int show_menu(void);

/* 계정 관리: 배열에 계정을 등록하고 로그인 대상을 찾는다. */
int register_player(AppState *state, const char *id,
                    const char *password, const char *nickname);
int login_player(const AppState *state, const char *id, const char *password);

/* 파일 입출력 */
int load_players(AppState *state, const char *file_path);
int save_players(const AppState *state, const char *file_path);
int append_game_record(AppState *state, const GameRecord *record);
int save_game_records(const AppState *state, const char *file_path);

/* 게임 기능: 다음 단계에서 각 함수의 본문을 구현한다. */
int play_blackjack(Player *player, GameRecord *record);
int play_roulette(Player *player, GameRecord *record);
int play_slot(Player *player, GameRecord *record);
int play_high_low(Player *player, GameRecord *record);
void settle_round(Player *player, GameRecord *record);

#endif
