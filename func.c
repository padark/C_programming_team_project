#include "func.h"
#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SCREEN_W 1000
#define SCREEN_H 620
#define START_CHIPS 100

typedef enum { SCREEN_LOGIN, SCREEN_HOME, SCREEN_GAMES, SCREEN_PLAY, SCREEN_RESULT,
               SCREEN_INFO, SCREEN_EXIT } Screen;
typedef enum { GAME_BLACKJACK, GAME_ROULETTE, GAME_SLOTS, GAME_HIGHLOW } Game;

static Screen screen = SCREEN_LOGIN;
static Screen infoReturnScreen = SCREEN_HOME;
static Game selectedGame = GAME_BLACKJACK;
static Font koreanFont;
static AppState appState;
static char accountPath[512];
static char loginId[ID_LENGTH];
static char loginPassword[PASSWORD_LENGTH];
static char loginNickname[NICKNAME_LENGTH];
static char loginMessage[128] = "아이디와 비밀번호를 입력하세요.";
static int loginField = 0;
static int createAccountMode = 0;
static Texture2D suitTextures[4] = { 0 };
static Texture2D slotTextures[4] = { 0 };
static char nickname[NICKNAME_LENGTH] = "Lucky";
static int chips = START_CHIPS;
static int gamesPlayed = 0, wins = 0, losses = 0, draws = 0;
static int bet = 10;
static int lastChange = 0;
static const char *lastResult = "게임을 선택하고 플레이하세요.";
static int rouletteChoice = 0;
static int rouletteNumber = -1;
static int slotValues[3] = { -1, -1, -1 };
static int highLowChoice = 0;
static int dieResult = 0;
static int deck[52], nextCard = 0;
static int playerCards[12], dealerCards[12];
static int playerCardCount = 0, dealerCardCount = 0;
static bool blackjackActive = false;

static const Color BG = { 10, 7, 25, 255 };
static const Color PANEL = { 23, 15, 48, 255 };
static const Color UI_PURPLE = { 190, 91, 255, 255 };
static const Color UI_PINK = { 255, 109, 239, 255 };
static const Color PALE = { 237, 218, 255, 255 };
static const Color UI_GOLD = { 255, 211, 64, 255 };

static void StartSelectedGame(void);
static void PlayRoulette(void);
static void PlaySlots(void);
static void PlayHighLow(void);
static void BlackjackHit(void);
static void BlackjackStand(void);
static void DrawLogin(void);
static void LoadPlayerIntoGame(int playerIndex);

static void Text(const char *text, float x, float y, float size, Color color) {
    DrawTextEx(koreanFont, text, (Vector2){ x, y }, size, 1.0f, color);
}

static bool Button(const char *label, Rectangle r, float size) {
    Vector2 mouse = GetMousePosition();
    bool hover = CheckCollisionPointRec(mouse, r);
    Color fill = hover ? (Color){ 74, 34, 112, 255 } : PANEL;
    DrawRectangleRounded(r, 0.18f, 8, fill);
    DrawRectangleRoundedLinesEx(r, 0.18f, 8, 2.0f, hover ? UI_PINK : UI_PURPLE);
    float textWidth = MeasureTextEx(koreanFont, label, size, 1.0f).x;
    Text(label, r.x + (r.width - textWidth) / 2, r.y + (r.height - size) / 2, size, PALE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void DrawFrame(const char *title) {
    ClearBackground(BG);
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 23, 8, 43, 255 }, BG);
    DrawRectangleLinesEx((Rectangle){ 8, 8, SCREEN_W - 16, SCREEN_H - 16 }, 3, UI_PURPLE);
    DrawRectangleLinesEx((Rectangle){ 15, 15, SCREEN_W - 30, SCREEN_H - 30 }, 1, UI_PINK);
    Text("LUCKY ARCADE", 35, 23, 28, PALE);
    DrawLineEx((Vector2){ 35, 60 }, (Vector2){ 280, 60 }, 2, UI_PURPLE);
    if (title != NULL) Text(title, 320, 24, 24, PALE);
    DrawRectangleRounded((Rectangle){ 790, 18, 175, 43 }, 0.3f, 8, PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ 790, 18, 175, 43 }, 0.3f, 8, 2, UI_PURPLE);
    Text(TextFormat("보유 칩: %d", chips), 810, 27, 18, UI_GOLD);
}

static const char *GameName(Game game) {
    switch (game) {
        case GAME_BLACKJACK: return "블랙잭 (Blackjack)";
        case GAME_ROULETTE: return "레드 / 블랙 룰렛";
        case GAME_SLOTS: return "슬롯머신";
        default: return "주사위 하이로우";
    }
}

/* Draw a supplied transparent PNG suit icon, preserving its aspect ratio. */
static void DrawSuitSymbol(int suit, float x, float y, float scale) {
    if (suit < 0 || suit >= 4 || suitTextures[suit].id == 0) return;
    Texture2D texture = suitTextures[suit];
    float maxDimension = texture.width > texture.height ?
                         (float)texture.width : (float)texture.height;
    float drawScale = (36.0f * scale) / maxDimension;
    Vector2 position = {
        x - texture.width * drawScale / 2.0f,
        y - texture.height * drawScale / 2.0f
    };
    DrawTextureEx(texture, position, 0.0f, drawScale, WHITE);
}

static void DrawContainedTexture(Texture2D texture, Rectangle area) {
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0) return;
    float scaleX = area.width / (float)texture.width;
    float scaleY = area.height / (float)texture.height;
    float scale = scaleX < scaleY ? scaleX : scaleY;
    Rectangle source = { 0, 0, (float)texture.width, (float)texture.height };
    Rectangle destination = {
        area.x + (area.width - texture.width * scale) / 2.0f,
        area.y + (area.height - texture.height * scale) / 2.0f,
        texture.width * scale,
        texture.height * scale
    };
    DrawTexturePro(texture, source, destination, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

static void DrawCardIcon(float x, float y) {
    DrawRectangleRounded((Rectangle){ x, y, 62, 82 }, 0.12f, 8, PALE);
    Text("A", x + 10, y + 7, 28, (Color){ 49, 20, 65, 255 });
    DrawSuitSymbol(0, x + 31, y + 52, 1.0f);
}

static void DrawRouletteIcon(float x, float y) {
    DrawCircle((int)x, (int)y, 38, UI_PURPLE);
    DrawCircle((int)x, (int)y, 29, (Color){ 26, 17, 48, 255 });
    for (int i = 0; i < 8; i++) {
        float a = i * 0.785398f;
        DrawCircle((int)(x + 22 * cosf(a)), (int)(y + 22 * sinf(a)), 6,
                   i % 2 ? UI_PINK : (Color){ 235, 65, 85, 255 });
    }
    DrawCircle((int)x, (int)y, 9, UI_GOLD);
}

static void DrawSlotIcon(float x, float y) {
    DrawRectangleRounded((Rectangle){ x - 48, y - 31, 96, 62 }, 0.12f, 8, UI_PURPLE);
    DrawRectangle((int)x - 41, (int)y - 22, 25, 44, PALE);
    DrawRectangle((int)x - 12, (int)y - 22, 25, 44, PALE);
    DrawRectangle((int)x + 17, (int)y - 22, 25, 44, PALE);
    Text("7", x - 37, y - 19, 31, UI_PINK); Text("7", x - 8, y - 19, 31, UI_PINK);
    Text("7", x + 21, y - 19, 31, UI_PINK);
}

static void DrawDiceIcon(float x, float y) {
    DrawRectangleRounded((Rectangle){ x - 42, y - 28, 52, 52 }, 0.16f, 6, PALE);
    DrawRectangleRounded((Rectangle){ x + 5, y - 13, 52, 52 }, 0.16f, 6, (Color){ 220, 189, 255, 255 });
    DrawCircle((int)x - 27, (int)y - 13, 4, UI_PURPLE); DrawCircle((int)x - 5, (int)y + 7, 4, UI_PURPLE);
    DrawCircle((int)x + 22, (int)y + 2, 4, UI_PURPLE); DrawCircle((int)x + 42, (int)y + 23, 4, UI_PURPLE);
}


static void CopyText(char *destination, size_t capacity, const char *source) {
    size_t length;
    if (capacity == 0) return;
    if (source == NULL) { destination[0] = '\0'; return; }
    length = strlen(source);
    if (length >= capacity) length = capacity - 1;
    memcpy(destination, source, length);
    destination[length] = '\0';
}

static void DrawLoginInput(const char *label, const char *value, int x, int y,
                           int width, int focused, int masked) {
    char display[NICKNAME_LENGTH];
    size_t i, length = strlen(value);
    if (masked) {
        if (length >= sizeof(display)) length = sizeof(display) - 1;
        for (i = 0; i < length; ++i) display[i] = '*';
        display[length] = '\0';
    } else CopyText(display, sizeof(display), value);
    Text(label, (float)x, (float)y, 18, PALE);
    DrawRectangleRounded((Rectangle){ (float)x, (float)(y + 25), (float)width, 42 }, 0.15f, 8, PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ (float)x, (float)(y + 25), (float)width, 42 },
                                0.15f, 8, 2, focused ? UI_PINK : UI_PURPLE);
    Text(display, (float)(x + 12), (float)(y + 34), 20, PALE);
}

static void LoadPlayerIntoGame(int playerIndex) {
    Player *player;
    if (playerIndex < 0 || (size_t)playerIndex >= appState.player_count) return;
    appState.current_player_index = playerIndex;
    player = &appState.players[playerIndex];
    CopyText(nickname, sizeof(nickname), player->nickname);
    chips = player->chip_balance;
    gamesPlayed = player->games_played;
    wins = player->total_wins;
    losses = player->total_losses;
    draws = player->total_draws;
    screen = SCREEN_HOME;
}

static void SubmitLogin(void) {
    int playerIndex;
    if (createAccountMode) {
        const char *name = loginNickname[0] ? loginNickname : loginId;
        playerIndex = register_player(&appState, loginId, loginPassword, name);
        if (playerIndex == -2) {
            CopyText(loginMessage, sizeof(loginMessage), "이미 사용 중인 아이디입니다.");
            return;
        }
        if (playerIndex < 0) {
            CopyText(loginMessage, sizeof(loginMessage), "입력값을 확인하거나 계정 공간을 확인하세요.");
            return;
        }
    } else {
        playerIndex = login_player(&appState, loginId, loginPassword);
        if (playerIndex < 0) {
            CopyText(loginMessage, sizeof(loginMessage), "아이디 또는 비밀번호가 올바르지 않습니다.");
            return;
        }
    }
    LoadPlayerIntoGame(playerIndex);
    if (createAccountMode && save_players(&appState, accountPath) != 0)
        CopyText(loginMessage, sizeof(loginMessage), "계정 저장에 실패했습니다.");
    else
        CopyText(loginMessage, sizeof(loginMessage), "로그인되었습니다.");
}

static void DrawLogin(void) {
    Vector2 mouse = GetMousePosition();
    int key;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (mouse.y >= 235 && mouse.y <= 302) loginField = 0;
        else if (mouse.y >= 320 && mouse.y <= 387) loginField = 1;
        else if (createAccountMode && mouse.y >= 405 && mouse.y <= 472) loginField = 2;
    }
    if (IsKeyPressed(KEY_TAB)) loginField = (loginField + 1) % (createAccountMode ? 3 : 2);
    while ((key = GetCharPressed()) > 0) {
        char *target = loginField == 0 ? loginId : loginField == 1 ? loginPassword : loginNickname;
        size_t capacity = loginField == 0 ? sizeof(loginId) :
                          loginField == 1 ? sizeof(loginPassword) : sizeof(loginNickname);
        size_t length = strlen(target);
        if (key >= 32 && key <= 126 && length + 1 < capacity) {
            target[length] = (char)key;
            target[length + 1] = '\0';
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        char *target = loginField == 0 ? loginId : loginField == 1 ? loginPassword : loginNickname;
        size_t length = strlen(target);
        if (length > 0) target[length - 1] = '\0';
    }
    if (IsKeyPressed(KEY_F2)) {
        createAccountMode = !createAccountMode;
        loginField = 0;
        CopyText(loginMessage, sizeof(loginMessage), createAccountMode ? "새 계정을 입력하세요." : "아이디와 비밀번호를 입력하세요.");
    }
    if (IsKeyPressed(KEY_ENTER)) SubmitLogin();

    DrawFrame(NULL);
    Text(createAccountMode ? "계정 만들기" : "로그인", 430, 115, 28, PALE);
    DrawLoginInput("아이디", loginId, 350, 185, 300, loginField == 0, 0);
    DrawLoginInput("비밀번호", loginPassword, 350, 270, 300, loginField == 1, 1);
    if (createAccountMode)
        DrawLoginInput("닉네임 (선택 입력)", loginNickname, 350, 355, 300, loginField == 2, 0);
    Text(createAccountMode ? "Enter: 계정 생성" : "Enter: 로그인", 407, 445, 18, PALE);
    Text("Tab: 입력 칸 이동   F2: 회원가입/로그인 전환", 323, 478, 16, PALE);
    Text(loginMessage, 320, 525, 17, UI_GOLD);
}

int register_player(AppState *state, const char *id,
                    const char *password, const char *playerNickname) {
    size_t i;
    Player *player;
    if (state == NULL || id == NULL || password == NULL || playerNickname == NULL ||
        id[0] == '\0' || password[0] == '\0' || playerNickname[0] == '\0') return -1;
    if (strlen(id) >= ID_LENGTH || strlen(password) >= PASSWORD_LENGTH ||
        strlen(playerNickname) >= NICKNAME_LENGTH || strchr(id, '|') != NULL ||
        strchr(password, '|') != NULL || strchr(playerNickname, '|') != NULL) return -1;
    for (i = 0; i < state->player_count; ++i)
        if (strcmp(state->players[i].id, id) == 0) return -2;
    if (state->player_count >= MAX_USERS) return -3;
    player = &state->players[state->player_count];
    memset(player, 0, sizeof(*player));
    CopyText(player->id, sizeof(player->id), id);
    CopyText(player->password, sizeof(player->password), password);
    CopyText(player->nickname, sizeof(player->nickname), playerNickname);
    player->chip_balance = START_CHIPS;
    state->current_player_index = (int)state->player_count;
    ++state->player_count;
    return state->current_player_index;
}

int login_player(const AppState *state, const char *id, const char *password) {
    size_t i;
    if (state == NULL || id == NULL || password == NULL) return -1;
    for (i = 0; i < state->player_count; ++i)
        if (strcmp(state->players[i].id, id) == 0 &&
            strcmp(state->players[i].password, password) == 0) return (int)i;
    return -1;
}

static int ParseNonnegativeInt(const char *text, int *valueOut) {
    char *end;
    long value;
    if (text == NULL || text[0] == '\0' || valueOut == NULL) return 0;
    value = strtol(text, &end, 10);
    if (*end != '\0' || value < 0 || value > INT_MAX) return 0;
    *valueOut = (int)value;
    return 1;
}

int load_players(AppState *state, const char *file_path) {
    FILE *file = NULL;
    char line[512];
    int loaded = 0;
    if (state == NULL || file_path == NULL) return -1;
    if (fopen_s(&file, file_path, "r") != 0 || file == NULL) return -1;
    state->player_count = 0;
    while (state->player_count < MAX_USERS && fgets(line, sizeof(line), file) != NULL) {
        char *fields[8];
        char *cursor;
        char *separator;
        Player player;
        int values[5];
        int valid = 1;
        int i;
        line[strcspn(line, "\r\n")] = '\0';
        fields[0] = line;
        cursor = line;
        for (i = 0; i < 7; ++i) {
            separator = strchr(cursor, '|');
            if (separator == NULL) { valid = 0; break; }
            *separator = '\0';
            fields[i + 1] = separator + 1;
            cursor = separator + 1;
        }
        if (!valid || strchr(fields[7], '|') != NULL) continue;
        if (strlen(fields[0]) >= ID_LENGTH || strlen(fields[1]) >= PASSWORD_LENGTH ||
            strlen(fields[2]) >= NICKNAME_LENGTH || fields[0][0] == '\0' ||
            fields[1][0] == '\0' || fields[2][0] == '\0') continue;
        for (i = 0; i < 5; ++i) {
            if (!ParseNonnegativeInt(fields[i + 3], &values[i])) { valid = 0; break; }
        }
        if (!valid) continue;
        memset(&player, 0, sizeof(player));
        CopyText(player.id, sizeof(player.id), fields[0]);
        CopyText(player.password, sizeof(player.password), fields[1]);
        CopyText(player.nickname, sizeof(player.nickname), fields[2]);
        player.chip_balance = values[0];
        player.games_played = values[1];
        player.total_wins = values[2];
        player.total_losses = values[3];
        player.total_draws = values[4];
        state->players[state->player_count++] = player;
        ++loaded;
    }
    fclose(file);
    return loaded;
}

int save_players(const AppState *state, const char *file_path) {
    FILE *file = NULL;
    size_t i;
    if (state == NULL || file_path == NULL) return -1;
    if (fopen_s(&file, file_path, "w") != 0 || file == NULL) return -1;
    for (i = 0; i < state->player_count; ++i) {
        const Player *player = &state->players[i];
        if (fprintf(file, "%s|%s|%s|%d|%d|%d|%d|%d\n",
                    player->id, player->password, player->nickname,
                    player->chip_balance, player->games_played, player->total_wins,
                    player->total_losses, player->total_draws) < 0) {
            fclose(file);
            return -1;
        }
    }
    return fclose(file) == 0 ? 0 : -1;
}
static void DrawHome(void) {
    DrawFrame(NULL);
    /* Decorative corner lights and casino chips */
    DrawLineEx((Vector2){ 40, 140 }, (Vector2){ 40, 95 }, 5, UI_PINK);
    DrawLineEx((Vector2){ 40, 95 }, (Vector2){ 120, 95 }, 5, UI_PINK);
    DrawLineEx((Vector2){ 960, 140 }, (Vector2){ 960, 95 }, 5, UI_PURPLE);
    DrawLineEx((Vector2){ 960, 95 }, (Vector2){ 880, 95 }, 5, UI_PURPLE);
    DrawCardIcon(190, 147); DrawDiceIcon(795, 185);
    Text(TextFormat("플레이어: %s", nickname), 42, 78, 18, UI_GOLD);
    if (Button("로그아웃", (Rectangle){ 810, 78, 135, 38 }, 16)) {
        screen = SCREEN_LOGIN;
        loginPassword[0] = '\0';
        appState.current_player_index = -1;
    }
    Text("LUCKY", 340, 94, 72, UI_PINK);
    Text("ARCADE", 310, 162, 72, UI_PURPLE);
    Text("럭키 아케이드", 390, 242, 30, PALE);
    DrawLineEx((Vector2){ 335, 260 }, (Vector2){ 375, 260 }, 3, UI_PURPLE);
    DrawLineEx((Vector2){ 620, 260 }, (Vector2){ 660, 260 }, 3, UI_PURPLE);
    DrawRectangleRounded((Rectangle){ 265, 304, 470, 252 }, 0.06f, 10, (Color){ 15, 10, 30, 255 });
    DrawRectangleRoundedLinesEx((Rectangle){ 265, 304, 470, 252 }, 0.06f, 10, 2, UI_PURPLE);
    if (Button("▶   게임 시작", (Rectangle){ 300, 325, 400, 50 }, 22)) screen = SCREEN_GAMES;
    if (Button("▤   게임 설명", (Rectangle){ 300, 387, 400, 45 }, 20)) {
        infoReturnScreen = SCREEN_HOME;
        screen = SCREEN_INFO;
    }
    if (Button("♟   제작진", (Rectangle){ 300, 444, 400, 45 }, 20)) {
        infoReturnScreen = SCREEN_HOME;
        screen = SCREEN_INFO;
    }
    if (Button("⏻   프로그램 종료", (Rectangle){ 300, 501, 400, 42 }, 20)) screen = SCREEN_EXIT;
}

static void DrawGameChoice(Game game, Rectangle card, const char *subtitle, int index) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), card);
    DrawRectangleRounded(card, 0.12f, 10, hover ? (Color){ 48, 24, 75, 255 } : PANEL);
    DrawRectangleRoundedLinesEx(card, 0.12f, 10, hover ? 3 : 2, hover ? UI_PINK : UI_PURPLE);
    float cx = card.x + card.width / 2;
    float cy = card.y + 88;
    if (index == 0) DrawCardIcon(cx - 30, cy - 40);
    else if (index == 1) DrawRouletteIcon(cx, cy);
    else if (index == 2) DrawSlotIcon(cx, cy);
    else DrawDiceIcon(cx, cy);
    const char *name = GameName(game);
    float w = MeasureTextEx(koreanFont, name, 20, 1).x;
    Text(name, cx - w / 2, card.y + 150, 20, PALE);
    w = MeasureTextEx(koreanFont, subtitle, 16, 1).x;
    Text(subtitle, cx - w / 2, card.y + 181, 16, (Color){ 206, 180, 233, 255 });
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        selectedGame = game;
        bet = chips < 10 ? chips : 10;
        StartSelectedGame();
        screen = SCREEN_PLAY;
    }
}

static void DrawGames(void) {
    DrawFrame("게임 선택");
    Text("플레이어", 40, 75, 17, PALE);
    Text(nickname, 132, 75, 17, UI_GOLD);
    Text(TextFormat("플레이 횟수: %d", gamesPlayed), 770, 75, 17, PALE);
    Text("게임을 선택하세요!", 375, 110, 30, PALE);
    DrawGameChoice(GAME_BLACKJACK, (Rectangle){ 48, 178, 207, 260 }, "카드 게임", 0);
    DrawGameChoice(GAME_ROULETTE, (Rectangle){ 278, 178, 207, 260 }, "색상을 맞혀보세요", 1);
    DrawGameChoice(GAME_SLOTS, (Rectangle){ 508, 178, 207, 260 }, "같은 그림을 맞춰보세요", 2);
    DrawGameChoice(GAME_HIGHLOW, (Rectangle){ 738, 178, 207, 260 }, "주사위 숫자를 예측하세요", 3);
    if (Button("게임 기록 보기", (Rectangle){ 175, 492, 220, 48 }, 18)) screen = SCREEN_RESULT;
    if (Button("설정", (Rectangle){ 420, 492, 160, 48 }, 18)) {
        infoReturnScreen = SCREEN_GAMES;
        screen = SCREEN_INFO;
    }
    if (Button("메인 메뉴", (Rectangle){ 605, 492, 190, 48 }, 18)) screen = SCREEN_HOME;
}

static void SettleRound(int payoutMultiplier, const char *message) {
    Player *player = NULL;
    GameRecord record;
    lastChange = (payoutMultiplier - 1) * bet;
    chips += lastChange;
    gamesPlayed++;
    if (payoutMultiplier > 1) wins++;
    else if (payoutMultiplier == 0) losses++;
    else draws++;
    lastResult = message;

    if (appState.current_player_index >= 0 &&
        (size_t)appState.current_player_index < appState.player_count) {
        player = &appState.players[appState.current_player_index];
        player->chip_balance = chips;
        player->games_played = gamesPlayed;
        player->total_wins = wins;
        player->total_losses = losses;
        player->total_draws = draws;

        memset(&record, 0, sizeof(record));
        CopyText(record.game_name, sizeof(record.game_name), GameName(selectedGame));
        record.bet = bet;
        record.result = payoutMultiplier > 1 ? GAME_WIN :
                        payoutMultiplier == 1 ? GAME_DRAW : GAME_LOSS;
        record.payout = payoutMultiplier * bet;
        record.balance_after = chips;
        if (appState.record_count < MAX_RECORDS)
            appState.records[appState.record_count++] = record;
        if (save_players(&appState, accountPath) != 0)
            lastResult = "계정 파일 저장에 실패했습니다.";
    }
    if (chips <= 0) screen = SCREEN_RESULT;
}

static int DrawCard(void) {
    if (nextCard >= 52) return 1;
    return deck[nextCard++];
}

static int CardValue(int card) {
    int rank = card % 13 + 1;
    if (rank == 1) return 11;
    return rank >= 10 ? 10 : rank;
}

static int HandScore(const int cards[], int count) {
    int score = 0, aces = 0;
    for (int i = 0; i < count; i++) {
        int rank = cards[i] % 13 + 1;
        score += CardValue(cards[i]);
        if (rank == 1) aces++;
    }
    while (score > 21 && aces > 0) { score -= 10; aces--; }
    return score;
}

static void FinishBlackjack(int multiplier, const char *message) {
    if (!blackjackActive) return;
    blackjackActive = false;
    SettleRound(multiplier, message);
}

static void StartSelectedGame(void) {
    rouletteChoice = 0;
    rouletteNumber = -1;
    slotValues[0] = slotValues[1] = slotValues[2] = -1;
    highLowChoice = 0;
    dieResult = 0;
    lastChange = 0;
    lastResult = "베팅을 정하고 게임을 시작하세요.";
    blackjackActive = false;

    if (selectedGame != GAME_BLACKJACK || bet < 1 || bet > chips) return;

    for (int i = 0; i < 52; i++) deck[i] = i;
    for (int i = 51; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = deck[i]; deck[i] = deck[j]; deck[j] = temp;
    }
    nextCard = 0;
    playerCardCount = dealerCardCount = 0;
    playerCards[playerCardCount++] = DrawCard();
    dealerCards[dealerCardCount++] = DrawCard();
    playerCards[playerCardCount++] = DrawCard();
    dealerCards[dealerCardCount++] = DrawCard();
    blackjackActive = true;

    int playerScore = HandScore(playerCards, playerCardCount);
    int dealerScore = HandScore(dealerCards, dealerCardCount);
    if (playerScore == 21 && dealerScore == 21) FinishBlackjack(1, "양쪽 모두 블랙잭입니다. 무승부!");
    else if (playerScore == 21) FinishBlackjack(2, "블랙잭! 승리했습니다.");
    else if (dealerScore == 21) FinishBlackjack(0, "딜러가 블랙잭입니다. 패배했습니다.");
}

static void BlackjackHit(void) {
    if (!blackjackActive || playerCardCount >= 12) return;
    playerCards[playerCardCount++] = DrawCard();
    int score = HandScore(playerCards, playerCardCount);
    if (score > 21) FinishBlackjack(0, "21점을 넘었습니다. 버스트로 패배했습니다.");
    else lastResult = "카드를 한 장 더 받았습니다.";
}

static void BlackjackStand(void) {
    if (!blackjackActive) return;
    while (HandScore(dealerCards, dealerCardCount) < 17 && dealerCardCount < 12)
        dealerCards[dealerCardCount++] = DrawCard();
    int playerScore = HandScore(playerCards, playerCardCount);
    int dealerScore = HandScore(dealerCards, dealerCardCount);
    if (dealerScore > 21 || playerScore > dealerScore) FinishBlackjack(2, "플레이어 승리!");
    else if (playerScore == dealerScore) FinishBlackjack(1, "점수가 같습니다. 무승부!");
    else FinishBlackjack(0, "딜러 승리. 패배했습니다.");
}

static bool IsRedNumber(int number) {
    return number == 1 || number == 3 || number == 5 || number == 7 ||
           number == 9 || number == 12 || number == 14 || number == 16 ||
           number == 18 || number == 19 || number == 21 || number == 23 ||
           number == 25 || number == 27 || number == 30 || number == 32 ||
           number == 34 || number == 36;
}

static void PlayRoulette(void) {
    if (rouletteChoice == 0 || bet < 1 || bet > chips) return;
    rouletteNumber = rand() % 37;
    if (rouletteNumber == 0) {
        SettleRound(0, "초록 0이 나왔습니다. 베팅에 실패했습니다.");
    } else if ((rouletteChoice == 1 && IsRedNumber(rouletteNumber)) ||
               (rouletteChoice == 2 && !IsRedNumber(rouletteNumber))) {
        SettleRound(2, "선택한 색이 나왔습니다. 승리!");
    } else {
        SettleRound(0, "다른 색이 나왔습니다. 패배했습니다.");
    }
}

static void PlaySlots(void) {
    if (bet < 1 || bet > chips) return;
    for (int i = 0; i < 3; i++) slotValues[i] = rand() % 4;
    if (slotValues[0] == slotValues[1] && slotValues[1] == slotValues[2])
        SettleRound(5, "잭팟! 세 그림이 모두 같습니다.");
    else if (slotValues[0] == slotValues[1] || slotValues[1] == slotValues[2] ||
             slotValues[0] == slotValues[2])
        SettleRound(2, "그림 두 개가 일치했습니다. 승리!");
    else SettleRound(0, "일치하는 그림이 없습니다. 패배했습니다.");
}

static void PlayHighLow(void) {
    if (highLowChoice == 0 || bet < 1 || bet > chips) return;
    dieResult = 1 + rand() % 6;
    bool correct = (highLowChoice == 1 && dieResult <= 3) ||
                   (highLowChoice == 2 && dieResult >= 4);
    if (correct) SettleRound(2, "예측이 맞았습니다. 승리!");
    else SettleRound(0, "예측이 틀렸습니다. 패배했습니다.");
}

static void DrawPlayingCard(int card, float x, float y, bool hidden) {
    DrawRectangleRounded((Rectangle){ x, y, 48, 66 }, 0.10f, 6,
                         hidden ? UI_PURPLE : RAYWHITE);
    DrawRectangleRoundedLinesEx((Rectangle){ x, y, 48, 66 }, 0.10f, 6, 2, UI_PINK);
    if (hidden) { Text("?", x + 15, y + 17, 28, PALE); return; }
    int rank = card % 13 + 1;
    const char *rankText = rank == 1 ? "A" : rank == 11 ? "J" : rank == 12 ? "Q" :
                           rank == 13 ? "K" : TextFormat("%d", rank);
    Color ink = card / 13 == 1 || card / 13 == 2 ? (Color){ 220, 40, 90, 255 } : BG;
    Text(rankText, x + 5, y + 3, 19, ink);
    DrawSuitSymbol(card / 13, x + 24, y + 41, 0.65f);
}

static void DrawPlay(void) {
    DrawFrame(GameName(selectedGame));
    DrawRectangleRounded((Rectangle){ 35, 92, 930, 440 }, 0.04f, 10, PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ 35, 92, 930, 440 }, 0.04f, 10, 2, UI_PURPLE);
    Text(GameName(selectedGame), 370, 112, 28, PALE);
    Text("베팅 칩", 75, 190, 21, PALE);
    if (!blackjackActive && Button("−", (Rectangle){ 80, 232, 55, 50 }, 28) && bet > 1) bet--;
    DrawRectangleRounded((Rectangle){ 143, 232, 130, 50 }, 0.15f, 8, BG);
    DrawRectangleRoundedLinesEx((Rectangle){ 143, 232, 130, 50 }, 0.15f, 8, 2, UI_PURPLE);
    Text(TextFormat("%d", bet), 190, 243, 24, UI_GOLD);
    if (!blackjackActive && Button("+", (Rectangle){ 281, 232, 55, 50 }, 28) && bet < chips) bet++;
    Text(TextFormat("현재 칩: %d", chips), 82, 310, 20, PALE);
    Text("가상 칩으로 진행되는 미니게임입니다.", 80, 354, 17, (Color){ 202, 178, 229, 255 });
    DrawRectangleRounded((Rectangle){ 390, 180, 500, 260 }, 0.06f, 10, (Color){ 8, 20, 26, 255 });
    DrawRectangleRoundedLinesEx((Rectangle){ 390, 180, 500, 260 }, 0.06f, 10, 2, (Color){ 46, 209, 155, 255 });
    if (selectedGame == GAME_BLACKJACK) {
        Text("딜러", 425, 200, 19, PALE);
        for (int i = 0; i < dealerCardCount; i++)
            DrawPlayingCard(dealerCards[i], 420 + i * 52, 228,
                            blackjackActive && i == 1);
        Text(blackjackActive ? "점수: ?" : TextFormat("점수: %d", HandScore(dealerCards, dealerCardCount)),
             785, 245, 18, PALE);

        Text("플레이어", 425, 320, 19, PALE);
        for (int i = 0; i < playerCardCount; i++)
            DrawPlayingCard(playerCards[i], 420 + i * 52, 348, false);
        Text(TextFormat("점수: %d", HandScore(playerCards, playerCardCount)),
             785, 365, 18, PALE);
        if (blackjackActive) {
            if (Button("카드 받기", (Rectangle){ 65, 397, 125, 48 }, 17)) BlackjackHit();
            if (Button("멈추기", (Rectangle){ 205, 397, 125, 48 }, 17)) BlackjackStand();
        } else if (Button("새 판 시작", (Rectangle){ 125, 397, 205, 48 }, 18)) {
            if (bet > chips) bet = chips;
            StartSelectedGame();
        }
    } else if (selectedGame == GAME_ROULETTE) {
        DrawRouletteIcon(640, 278);
        if (rouletteNumber >= 0) {
            const char *colorName = rouletteNumber == 0 ? "초록" :
                                    (IsRedNumber(rouletteNumber) ? "빨강" : "검정");
            Text(TextFormat("결과: %d (%s)", rouletteNumber, colorName), 555, 337, 21,
                 rouletteNumber == 0 ? UI_GOLD : (IsRedNumber(rouletteNumber) ? UI_PINK : PALE));
        } else Text("빨강 또는 검정을 선택하세요", 505, 337, 18, PALE);
        if (Button(rouletteChoice == 1 ? "선택됨: 빨강" : "빨강 선택",
                   (Rectangle){ 65, 397, 125, 48 }, 16)) rouletteChoice = 1;
        if (Button(rouletteChoice == 2 ? "선택됨: 검정" : "검정 선택",
                   (Rectangle){ 205, 397, 125, 48 }, 16)) rouletteChoice = 2;
        if (Button("돌리기", (Rectangle){ 65, 454, 125, 48 }, 18)) PlayRoulette();
    } else if (selectedGame == GAME_SLOTS) {
        for (int i = 0; i < 3; i++) {
            float x = 520 + i * 82;
            DrawRectangleRounded((Rectangle){ x, 245, 70, 82 }, 0.12f, 8, RAYWHITE);
            DrawRectangleRoundedLinesEx((Rectangle){ x, 245, 70, 82 }, 0.12f, 8, 2, UI_PURPLE);
            if (slotValues[i] < 0) Text("?", x + 25, 269, 26, UI_PURPLE);
            else DrawContainedTexture(slotTextures[slotValues[i]],
                                      (Rectangle){ x + 7, 252, 56, 68 });
        }
        Text("세 그림을 맞춰 보세요", 535, 350, 20, PALE);
        if (Button("슬롯 돌리기", (Rectangle){ 125, 397, 205, 48 }, 18)) PlaySlots();
    } else {
        DrawDiceIcon(640, 278);
        Text(dieResult == 0 ? "1~3 또는 4~6을 예측하세요." :
             TextFormat("주사위 결과: %d", dieResult), 535, 350, 19, PALE);
        if (Button(highLowChoice == 1 ? "선택됨: 낮은 수" : "낮은 수 선택",
                   (Rectangle){ 65, 397, 125, 48 }, 15)) highLowChoice = 1;
        if (Button(highLowChoice == 2 ? "선택됨: 높은 수" : "높은 수 선택",
                   (Rectangle){ 205, 397, 125, 48 }, 15)) highLowChoice = 2;
        if (Button("주사위 굴리기", (Rectangle){ 65, 454, 265, 48 }, 17)) PlayHighLow();
    }
    if (Button("게임 선택으로", (Rectangle){ 125, 510, 205, 40 }, 16)) screen = SCREEN_GAMES;
    Text(lastResult, 395, 470, 18, lastChange >= 0 ? UI_GOLD : UI_PINK);
}

static void DrawResult(void) {
    DrawFrame("게임 종료");
    Text("게임 종료", 430, 90, 36, UI_GOLD);
    DrawRectangleRounded((Rectangle){ 115, 155, 770, 300 }, 0.07f, 10, PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ 115, 155, 770, 300 }, 0.07f, 10, 3, UI_PINK);
    const char *labels[] = { "닉네임", "최종 보유 칩", "총 플레이 횟수", "승리 횟수", "패배 횟수", "무승부 횟수" };
    char chipText[24], gamesText[24], winsText[24], lossesText[24], drawsText[24];
    snprintf(chipText, sizeof(chipText), "%d", chips);
    snprintf(gamesText, sizeof(gamesText), "%d", gamesPlayed);
    snprintf(winsText, sizeof(winsText), "%d", wins);
    snprintf(lossesText, sizeof(lossesText), "%d", losses);
    snprintf(drawsText, sizeof(drawsText), "%d", draws);
    const char *values[] = { nickname, chipText, gamesText, winsText, lossesText, drawsText };
    for (int i = 0; i < 6; i++) {
        float y = 180 + i * 43;
        Text(labels[i], 195, y, 22, PALE);
        Text(values[i], 535, y, 22, i == 1 ? UI_GOLD : PALE);
        if (i < 5) DrawLine(180, (int)y + 33, 645, (int)y + 33, (Color){ 72, 48, 102, 255 });
    }
    DrawCircle(770, 300, 68, UI_PURPLE); DrawCircle(770, 300, 48, (Color){ 74, 22, 130, 255 });
    Text("★", 751, 276, 38, UI_GOLD);
    if (Button("게임 기록 저장", (Rectangle){ 190, 490, 250, 52 }, 19))
        lastResult = "기록 저장 기능은 다음 단계에서 연결할 수 있어요.";
    if (Button("메인 메뉴로", (Rectangle){ 535, 490, 250, 52 }, 19)) screen = SCREEN_HOME;
}

static void DrawInfo(void) {
    DrawFrame("안내");
    DrawRectangleRounded((Rectangle){ 130, 135, 740, 330 }, 0.06f, 10, PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ 130, 135, 740, 330 }, 0.06f, 10, 2, UI_PURPLE);
    Text("럭키 아케이드 안내", 350, 175, 30, PALE);
    Text("게임을 선택하고 가상 칩으로 미니게임을 즐겨보세요.", 205, 250, 20, PALE);
    Text("블랙잭, 룰렛, 슬롯머신, 주사위 하이로우를 즐겨보세요.", 185, 292, 18, PALE);
    Text("제작진: C 프로그래밍 프로젝트 팀", 300, 345, 18, (Color){ 205, 174, 235, 255 });
    if (Button("돌아가기", (Rectangle){ 390, 420, 220, 48 }, 20))
        screen = infoReturnScreen;
}

int run_app(void) {
    const char *applicationDirectory = GetApplicationDirectory();
    size_t directoryLength = strlen(applicationDirectory);
    const char *separator = (directoryLength > 0 &&
        (applicationDirectory[directoryLength - 1] == '\\' ||
         applicationDirectory[directoryLength - 1] == '/')) ? "" : "/";
    snprintf(accountPath, sizeof(accountPath), "%s%splayers.dat", applicationDirectory, separator);
    appState.player_count = 0;
    appState.record_count = 0;
    appState.current_player_index = -1;
    load_players(&appState, accountPath);
    srand((unsigned int)time(NULL));
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Lucky Arcade - C / raylib");
    SetTargetFPS(60);

    const char *suitPaths[4] = {
        "assets/spade.png", "assets/heart.png",
        "assets/diamond.png", "assets/club.png"
    };
    for (int i = 0; i < 4; i++) suitTextures[i] = LoadTexture(suitPaths[i]);
    const char *slotPaths[4] = {
        "assets/slot_cherry.png", "assets/slot_lemon.png",
        "assets/slot_diamond.png", "assets/slot_seven.png"
    };
    for (int i = 0; i < 4; i++) slotTextures[i] = LoadTexture(slotPaths[i]);

    /* Load only the glyphs used by this prototype, including Korean UI text. */
    int codepoints[512];
    int codepointCount = 0;
    for (int cp = 32; cp <= 126; cp++) codepoints[codepointCount++] = cp;
    const char *uiText = "아이디 비밀번호 입력하세요 계정 만들기 닉네임 선택 계정 생성 회원가입 전환 로그인되었습니다 새 계정을 입력하세요 이미 사용 중인 아이디입니다 입력값을 확인하거나 계정 공간을 확인하세요 아이디 또는 비밀번호가 올바르지 않습니다 플레이어 로그아웃 럭키 아케이드 게임 시작 게임 설명 제작진 프로그램 종료 보유 칩 플레이어 게임을 선택하세요 블랙잭 레드 블랙 룰렛 슬롯머신 주사위 하이로우 카드 게임 색상을 맞혀보세요 같은 그림을 맞춰보세요 다음 주사위 결과를 예측하세요 게임 기록 보기 설정 메인 메뉴 베팅 칩 현재 칩 가상 칩으로 진행되는 미니게임입니다 딜러 플레이어 빨강 또는 검정을 선택하세요 릴을 돌려 조합을 확인하세요 게임 진행 게임 선택으로 게임 종료 닉네임 최종 총 플레이 횟수 승리 횟수 패배 횟수 기록 저장 기능은 다음 단계에서 연결할 수 있어요 돌아가기 안내 게임을 선택하고 가상 칩으로 미니게임을 즐겨보세요 블랙잭 룰렛 슬롯머신 주사위 제작진 C 프로그래밍 프로젝트 팀 승리 패배 무승부 체리 레몬 별 종 낮은 수 높은 수 종료 횟수: "
                           "승리! 베팅한 칩을 획득했습니다 패배! 베팅한 칩을 잃었습니다 양쪽 모두 블랙잭입니다 무승부 블랙잭 딜러가 버스트로 패배 플레이어 승리 점수가 같습니다 딜러 승리 초록이 나왔습니다 베팅에 실패 선택한 색이 나왔습니다 다른 색이 나왔습니다 잭팟 세 그림이 모두 같습니다 그림 두 개가 일치했습니다 일치하는 그림이 없습니다 예측이 맞았습니다 예측이 틀렸습니다 카드를 한 장 더 받았습니다 베팅을 정하고 게임을 시작하세요 양쪽 모두 블랙잭입니다 블랙잭! 승리했습니다 딜러가 블랙잭입니다 패배했습니다 21점을 넘었습니다 버스트로 패배했습니다 점수가 같습니다 무승부 딜러 승리 패배했습니다 초록 0이 나왔습니다 베팅에 실패했습니다 선택한 색이 나왔습니다 다른 색이 나왔습니다 패배했습니다 잭팟! 세 그림이 모두 같습니다 그림 두 개가 일치했습니다 승리! 일치하는 그림이 없습니다 패배했습니다 예측이 맞았습니다 예측이 틀렸습니다 카드 받기 멈추기 새 판 시작 슬롯 돌리기 주사위 굴리기 선택됨: 선택 빨강 검정 "
                           "돌리기 ▶▤♟⏻★−+()/:-";
    int offset = 0;
    while (uiText[offset] != '\0' && codepointCount < 512) {
        int bytes = 0;
        int cp = GetCodepointNext(uiText + offset, &bytes);
        if (bytes <= 0) break;
        offset += bytes;
        bool found = false;
        for (int i = 0; i < codepointCount; i++) {
            if (codepoints[i] == cp) { found = true; break; }
        }
        if (!found) codepoints[codepointCount++] = cp;
    }
    koreanFont = LoadFontEx("C:/Windows/Fonts/malgun.ttf", 48, codepoints, codepointCount);
    if (koreanFont.texture.id == 0) koreanFont = GetFontDefault();

    while (!WindowShouldClose() && screen != SCREEN_EXIT) {
        BeginDrawing();
        switch (screen) {
            case SCREEN_LOGIN: DrawLogin(); break;
            case SCREEN_HOME: DrawHome(); break;
            case SCREEN_GAMES: DrawGames(); break;
            case SCREEN_PLAY: DrawPlay(); break;
            case SCREEN_RESULT: DrawResult(); break;
            case SCREEN_INFO: DrawInfo(); break;
            default: DrawHome(); break;
        }
        EndDrawing();
    }

    if (koreanFont.texture.id != 0 && koreanFont.texture.id != GetFontDefault().texture.id)
        UnloadFont(koreanFont);
    for (int i = 0; i < 4; i++) {
        if (suitTextures[i].id != 0) UnloadTexture(suitTextures[i]);
        if (slotTextures[i].id != 0) UnloadTexture(slotTextures[i]);
    }
    CloseWindow();
    return 0;
}













