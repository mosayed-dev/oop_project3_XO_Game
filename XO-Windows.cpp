#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Unchanged framework and game headers
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "FiveByFive.h"
#include "WordGame.h"
#include "Numerical.h"
#include "Memory.h"
#include "Infinity_Game.h"
#include "Obstacles_Game.h"
#include "SUS_game.h"
#include "FourRaw.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour.h"
#include "Pyramid.h"

namespace {

enum class GameKind {
    XO,
    SUS,
    FOUR_IN_A_ROW,
    FIVE_BY_FIVE,
    WORD_GAME,
    MISERE,
    DIAMOND,
    FOUR_BY_FOUR,
    PYRAMID,
    NUMERICAL,
    OBSTACLES,
    INFINITY_GAME,
    MEMORY_GAME
};

struct GameInfo {
    GameKind kind;
    std::string title;
    bool usesInt;
    bool supportsAI;
    std::string p1Default;
    std::string p2Default;
};

struct WinSegment {
    int r1, c1;
    int r2, c2;
    COLORREF color;
};

// Control IDs
constexpr int ID_GAME_COMBO  = 10;
constexpr int ID_P1_NAME     = 11;
constexpr int ID_P2_NAME     = 12;
constexpr int ID_P1_TYPE     = 13;
constexpr int ID_P2_TYPE     = 14;
constexpr int ID_START_BTN   = 15;
constexpr int ID_LETTER_EDIT = 16;
constexpr int ID_NUM_BASE    = 50;  // 51..59 for Numerical XO
constexpr int ID_CELL_BASE   = 200; // 200 + r * 10 + c

// Neon Colors
constexpr COLORREF COL_BG_DARK    = RGB(7, 9, 15);
constexpr COLORREF COL_PANEL      = RGB(14, 19, 32);
constexpr COLORREF COL_CELL_BG    = RGB(17, 24, 39);
constexpr COLORREF COL_CELL_OBS   = RGB(30, 41, 59);
constexpr COLORREF COL_CELL_SEL   = RGB(253, 224, 71);
constexpr COLORREF COL_BORDER     = RGB(35, 48, 72);
constexpr COLORREF COL_NEON_RED   = RGB(255, 42, 109);
constexpr COLORREF COL_NEON_CYAN  = RGB(5, 217, 232);
constexpr COLORREF COL_TEXT_LIGHT = RGB(226, 232, 240);
constexpr COLORREF COL_TEXT_MUTED = RGB(148, 163, 184);

// Global UI & Game State
HWND g_hwndMain = nullptr;
HWND g_gameLbl = nullptr;
HWND g_gameCombo = nullptr;
HWND g_p1Lbl = nullptr;
HWND g_p1Name = nullptr;
HWND g_p1Type = nullptr;
HWND g_p2Lbl = nullptr;
HWND g_p2Name = nullptr;
HWND g_p2Type = nullptr;
HWND g_startBtn = nullptr;
HWND g_statusLbl = nullptr;
HWND g_hintLbl = nullptr;
HWND g_letterLbl = nullptr;
HWND g_letterEdit = nullptr;
HWND g_numLbl = nullptr;
HWND g_numBtns[10] = {};
HWND g_cells[7][7] = {};

HBRUSH g_hBrushBg = nullptr;
HBRUSH g_hBrushPanel = nullptr;
HFONT g_uiFont = nullptr;
HFONT g_boldFont = nullptr;
HFONT g_cellFont = nullptr;

double g_dpiScale = 1.0;
std::vector<GameInfo> g_games;
GameInfo g_currentGame;
int g_rows = 3;
int g_cols = 3;
RECT g_cellRects[7][7] = {};

std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>> g_intEngine;

bool g_hasOrigin = false;
int g_originR = 0;
int g_originC = 0;
std::optional<int> g_selectedNum;
bool g_announcedOver = false;
std::vector<WinSegment> g_winSegments;

int S(int px) {
    return static_cast<int>(px * g_dpiScale + (px >= 0 ? 0.5 : -0.5));
}

double QueryWindowScale(HWND hwnd) {
    UINT dpi = 96;
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32) {
        using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
        auto fn = reinterpret_cast<GetDpiForWindowFn>(GetProcAddress(user32, "GetDpiForWindow"));
        if (fn && hwnd) {
            dpi = fn(hwnd);
        }
    }
    if (dpi == 0) {
        HDC hdc = GetDC(hwnd);
        if (hdc) {
            dpi = static_cast<UINT>(GetDeviceCaps(hdc, LOGPIXELSX));
            ReleaseDC(hwnd, hdc);
        } else {
            dpi = 96;
        }
    }
    return static_cast<double>(dpi) / 96.0;
}

void EnablePerMonitorDpiAwareness() {
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = ((HANDLE)-4)
            if (fn(reinterpret_cast<HANDLE>(-4))) return;
        }
    }
    SetProcessDPIAware();
}

std::vector<GameInfo> BuildGameList() {
    return {
        {GameKind::XO,            "Classic X-O (3x3)",            false, true,  "Player X", "Player O"},
        {GameKind::SUS,           "1. SUS Game (3x3)",            false, true,  "Player S", "Player U"},
        {GameKind::FOUR_IN_A_ROW, "2. Four-in-a-row (6x7)",       false, true,  "Player X", "Player O"},
        {GameKind::FIVE_BY_FIVE,  "3. 5x5 Tic-Tac-Toe (5x5)",     false, false, "Player X", "Player O"},
        {GameKind::WORD_GAME,     "4. Word Tic-Tac-Toe (3x3)",    false, false, "Player 1", "Player 2"},
        {GameKind::MISERE,        "5. Misere Tic-Tac-Toe (3x3)",  false, false, "Player X", "Player O"},
        {GameKind::DIAMOND,       "6. Diamond Tic-Tac-Toe (7x7)", false, false, "Player 1 (X)", "Player 2 (O)"},
        {GameKind::FOUR_BY_FOUR,  "7. 4x4 Tic-Tac-Toe (4x4)",     false, true,  "Player X", "Player O"},
        {GameKind::PYRAMID,       "8. Pyramid Tic-Tac-Toe (3x5)", false, true,  "Player X", "Player O"},
        {GameKind::NUMERICAL,     "9. Numerical XO (3x3)",        true,  true,  "Player 1 (Odd)", "Player 2 (Even)"},
        {GameKind::OBSTACLES,     "10. Obstacles XO (6x6)",       false, false, "Player X", "Player O"},
        {GameKind::INFINITY_GAME, "11. Infinity XO (3x3)",        false, false, "Player X", "Player O"},
        {GameKind::MEMORY_GAME,   "13. Memory XO (3x3)",          false, true,  "Player X", "Player O"}
    };
}

std::string GetControlText(HWND h) {
    int len = GetWindowTextLengthA(h);
    if (len <= 0) return "";
    std::string buf(len + 1, '\0');
    GetWindowTextA(h, buf.data(), len + 1);
    buf.resize(len);
    return buf;
}

std::shared_ptr<bgf::Player<char>> MakeCharPlayer(GameKind kind, const std::string& name, char sym, int modeIdx) {
    if (modeIdx == 1) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    if (modeIdx == 2) {
        if (kind == GameKind::XO) return std::make_shared<XOMinimaxPlayer>(name, sym);
        if (kind == GameKind::SUS) return std::make_shared<SUSMinimaxPlayer>(name, sym);
        if (kind == GameKind::FOUR_IN_A_ROW) return std::make_shared<FourRawMinimaxPlayer>(name, sym);
        if (kind == GameKind::FOUR_BY_FOUR) return std::make_shared<FourByFourAIPlayer>(name, sym);
        if (kind == GameKind::PYRAMID) return std::make_shared<PyramidAIPlayer>(name, sym);
        if (kind == GameKind::MEMORY_GAME) return std::make_shared<MemoryAIPlayer>(name, sym);
        return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
    }
    return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

std::shared_ptr<bgf::Player<int>> MakeIntPlayer(const std::string& name, int sym, int modeIdx) {
    if (modeIdx == 1) return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
    if (modeIdx == 2) return std::make_shared<NumericalAIPlayer>(name, sym);
    return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
}

void RefreshPlayerTypeCombos(int gameIdx) {
    if (gameIdx < 0 || gameIdx >= static_cast<int>(g_games.size())) return;
    const auto& info = g_games[gameIdx];

    SendMessageA(g_p1Type, CB_RESETCONTENT, 0, 0);
    SendMessageA(g_p2Type, CB_RESETCONTENT, 0, 0);

    SendMessageA(g_p1Type, CB_ADDSTRING, 0, (LPARAM)"Human");
    SendMessageA(g_p1Type, CB_ADDSTRING, 0, (LPARAM)"Random");
    SendMessageA(g_p2Type, CB_ADDSTRING, 0, (LPARAM)"Human");
    SendMessageA(g_p2Type, CB_ADDSTRING, 0, (LPARAM)"Random");

    if (info.supportsAI) {
        SendMessageA(g_p1Type, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        SendMessageA(g_p2Type, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        SendMessageA(g_p2Type, CB_SETCURSEL, 2, 0);
    } else {
        SendMessageA(g_p2Type, CB_SETCURSEL, 1, 0);
    }
    SendMessageA(g_p1Type, CB_SETCURSEL, 0, 0);
}

void LayoutBoardGrid(int rows, int cols) {
    g_rows = rows;
    g_cols = cols;

    RECT rcClient;
    GetClientRect(g_hwndMain, &rcClient);
    int winW = rcClient.right - rcClient.left;
    int winH = rcClient.bottom - rcClient.top;
    if (winW <= 0 || winH <= 0) return;

    int marginX = S(16);
    int panelLeft = marginX;
    int panelRight = winW - marginX;
    int panelW = std::max(S(240), panelRight - panelLeft);

    // Row 1 inside top panel: Game combo + Start button
    int startBtnW = std::min(S(145), std::max(S(105), panelW / 5));
    int gameLblW = S(46);
    int gap = S(8);
    int comboX = panelLeft + S(10) + gameLblW + gap;
    int comboW = std::max(S(120), panelW - S(20) - gameLblW - gap - startBtnW - gap);
    int startBtnX = comboX + comboW + gap;

    MoveWindow(g_gameLbl, panelLeft + S(10), S(19), gameLblW, S(22), TRUE);
    MoveWindow(g_gameCombo, comboX, S(15), comboW, S(240), TRUE);
    MoveWindow(g_startBtn, startBtnX, S(14), startBtnW, S(28), TRUE);

    // Row 2 inside top panel: P1 (name + type) and P2 (name + type) evenly split
    int innerW = panelW - S(20);
    int halfW = (innerW - S(14)) / 2;
    int lblW = S(26);
    int typeW = std::min(S(96), std::max(S(76), halfW / 3));
    int nameW = std::max(S(70), halfW - lblW - typeW - S(10));

    int p1StartX = panelLeft + S(10);
    MoveWindow(g_p1Lbl, p1StartX, S(55), lblW, S(22), TRUE);
    MoveWindow(g_p1Name, p1StartX + lblW + S(4), S(52), nameW, S(25), TRUE);
    MoveWindow(g_p1Type, p1StartX + lblW + S(4) + nameW + S(6), S(52), typeW, S(150), TRUE);

    int p2StartX = p1StartX + halfW + S(14);
    MoveWindow(g_p2Lbl, p2StartX, S(55), lblW, S(22), TRUE);
    MoveWindow(g_p2Name, p2StartX + lblW + S(4), S(52), nameW, S(25), TRUE);
    MoveWindow(g_p2Type, p2StartX + lblW + S(4) + nameW + S(6), S(52), typeW, S(150), TRUE);

    // Status & Hint centered across full width
    MoveWindow(g_statusLbl, marginX, S(102), panelW, S(24), TRUE);
    MoveWindow(g_hintLbl, marginX, S(128), panelW, S(20), TRUE);

    // Extra bar for Numerical or Word Game
    int numTotalW = S(92) + S(6) + 9 * S(36) + 8 * S(5);
    int numStartX = (winW - numTotalW) / 2;
    MoveWindow(g_numLbl, numStartX, S(158), S(92), S(24), TRUE);
    for (int n = 1; n <= 9; ++n) {
        int bx = numStartX + S(98) + (n - 1) * S(41);
        MoveWindow(g_numBtns[n], bx, S(154), S(36), S(32), TRUE);
    }

    int wordTotalW = S(105) + S(8) + S(48);
    int wordStartX = (winW - wordTotalW) / 2;
    MoveWindow(g_letterLbl, wordStartX, S(158), S(105), S(24), TRUE);
    MoveWindow(g_letterEdit, wordStartX + S(113), S(154), S(48), S(30), TRUE);

    bool hasExtraBar = (g_currentGame.kind == GameKind::NUMERICAL || g_currentGame.kind == GameKind::WORD_GAME);
    int topOffset = hasExtraBar ? S(196) : S(158);
    int availW = std::max(S(120), winW - S(36));
    int availH = std::max(S(120), winH - topOffset - S(20));

    int cellGap = S(6);
    int cellW = std::max(S(24), (availW - (cols - 1) * cellGap) / cols);
    int cellH = std::max(S(24), (availH - (rows - 1) * cellGap) / rows);

    int side = std::min(cellW, cellH);
    if (cols > 5 || rows > 5) {
        cellW = std::min(cellW, static_cast<int>(side * 1.15));
        cellH = std::min(cellH, static_cast<int>(side * 1.15));
    } else {
        cellW = side;
        cellH = side;
    }

    int totalW = cols * cellW + (cols - 1) * cellGap;
    int startX = (winW - totalW) / 2;
    int startY = topOffset;

    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            if (r < rows && c < cols) {
                int x = startX + c * (cellW + cellGap);
                int y = startY + r * (cellH + cellGap);
                g_cellRects[r][c] = {x, y, x + cellW, y + cellH};
                MoveWindow(g_cells[r][c], x, y, cellW, cellH, TRUE);
            } else {
                ShowWindow(g_cells[r][c], SW_HIDE);
            }
        }
    }

    int showNum = (g_currentGame.kind == GameKind::NUMERICAL) ? SW_SHOW : SW_HIDE;
    ShowWindow(g_numLbl, showNum);
    for (int n = 1; n <= 9; ++n) {
        ShowWindow(g_numBtns[n], showNum);
    }

    int showLetter = (g_currentGame.kind == GameKind::WORD_GAME) ? SW_SHOW : SW_HIDE;
    ShowWindow(g_letterLbl, showLetter);
    ShowWindow(g_letterEdit, showLetter);
}

void ComputeWinSegments() {
    g_winSegments.clear();
    if (g_currentGame.usesInt || !g_charEngine) return;
    if (g_charEngine->get_status() != bgf::GameStatus::WIN) return;

    const auto& b = g_charEngine->get_board();
    const char syms[] = {'X', 'O', 'S', 'U'};
    char winSym = 0;

    for (char s : syms) {
        bgf::Player<char> probe("Probe", s, bgf::PlayerType::HUMAN);
        if (b.is_win(probe)) {
            winSym = s;
            break;
        }
    }
    if (winSym == 0) return;

    COLORREF col = (winSym == 'X' || winSym == 'S') ? COL_NEON_RED : COL_NEON_CYAN;
    int streak = (g_currentGame.kind == GameKind::FOUR_IN_A_ROW || g_currentGame.kind == GameKind::OBSTACLES) ? 4 : 3;

    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int r = 0; r < g_rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            if (b.get_cell(r, c) != winSym) continue;
            for (const auto& d : dirs) {
                int er = r + (streak - 1) * d[0];
                int ec = c + (streak - 1) * d[1];
                if (!b.in_bounds(er, ec)) continue;
                bool ok = true;
                for (int k = 1; k < streak; ++k) {
                    if (b.get_cell(r + k * d[0], c + k * d[1]) != winSym) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    g_winSegments.push_back({r, c, er, ec, col});
                }
            }
        }
    }
}

void SyncScreen() {
    if (!g_currentGame.usesInt) {
        if (!g_charEngine) return;
        const auto& b = g_charEngine->get_board();
        auto disp = b.get_display_matrix();
        bool inProgress = (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                char ch = disp[r][c];

                if (g_currentGame.kind == GameKind::DIAMOND && ch == '#') {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                    continue;
                }
                if (g_currentGame.kind == GameKind::PYRAMID) {
                    bool inside = (r == 0 && c == 2) ||
                                  (r == 1 && c >= 1 && c <= 3) ||
                                  (r == 2 && c >= 0 && c <= 4);
                    ShowWindow(g_cells[r][c], inside ? SW_SHOW : SW_HIDE);
                    if (!inside) continue;
                } else {
                    ShowWindow(g_cells[r][c], SW_SHOW);
                }

                char label[2] = {ch, '\0'};
                SetWindowTextA(g_cells[r][c], label);
                InvalidateRect(g_cells[r][c], nullptr, TRUE);
            }
        }

        ComputeWinSegments();
        InvalidateRect(g_hwndMain, nullptr, TRUE);

        if (inProgress) {
            const auto& cur = g_charEngine->get_current_player();
            std::string status = "Turn: " + cur.get_name();
            if (g_currentGame.kind != GameKind::WORD_GAME) {
                status += " (" + std::string(1, cur.get_symbol()) + ")";
            }
            SetWindowTextA(g_statusLbl, status.c_str());
        } else {
            std::string msg = g_charEngine->get_status_message();
            SetWindowTextA(g_statusLbl, ("Game Over: " + msg).c_str());
            if (!g_announcedOver) {
                g_announcedOver = true;
                MessageBoxA(g_hwndMain, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
            }
        }
    } else {
        if (!g_intEngine) return;
        const auto& b = g_intEngine->get_board();
        auto disp = b.get_display_matrix();
        bool inProgress = (g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int val = disp[r][c];
                std::string txt = (val == 0) ? " " : std::to_string(val);
                SetWindowTextA(g_cells[r][c], txt.c_str());
                InvalidateRect(g_cells[r][c], nullptr, TRUE);
            }
        }

        for (int n = 1; n <= 9; ++n) {
            InvalidateRect(g_numBtns[n], nullptr, TRUE);
        }

        g_winSegments.clear();
        InvalidateRect(g_hwndMain, nullptr, TRUE);

        if (inProgress) {
            const auto& cur = g_intEngine->get_current_player();
            std::string pool = (cur.get_symbol() == 1) ? " [Odd: 1,3,5,7,9]" : " [Even: 2,4,6,8]";
            std::string status = "Turn: " + cur.get_name() + pool;
            SetWindowTextA(g_statusLbl, status.c_str());
        } else {
            std::string msg = g_intEngine->get_status_message();
            SetWindowTextA(g_statusLbl, ("Game Over: " + msg).c_str());
            if (!g_announcedOver) {
                g_announcedOver = true;
                MessageBoxA(g_hwndMain, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
            }
        }
    }
}

void StartSelectedGame() {
    int idx = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
    if (idx < 0 || idx >= static_cast<int>(g_games.size())) idx = 0;
    g_currentGame = g_games[idx];

    g_charEngine.reset();
    g_intEngine.reset();
    g_hasOrigin = false;
    g_selectedNum = std::nullopt;
    g_announcedOver = false;
    g_winSegments.clear();

    std::string n1 = GetControlText(g_p1Name);
    if (n1.empty()) n1 = g_currentGame.p1Default;
    std::string n2 = GetControlText(g_p2Name);
    if (n2.empty()) n2 = g_currentGame.p2Default;

    int t1 = static_cast<int>(SendMessageA(g_p1Type, CB_GETCURSEL, 0, 0));
    int t2 = static_cast<int>(SendMessageA(g_p2Type, CB_GETCURSEL, 0, 0));

    if (!g_currentGame.usesInt) {
        std::shared_ptr<bgf::Board<char>> board;
        char s1 = 'X', s2 = 'O';
        int rows = 3, cols = 3;

        switch (g_currentGame.kind) {
        case GameKind::XO:
            board = std::make_shared<XOBoard>();
            rows = 3; cols = 3;
            SetWindowTextA(g_hintLbl, "Click an empty cell to place X or O.");
            break;
        case GameKind::SUS:
            board = std::make_shared<SUSBoard>();
            rows = 3; cols = 3; s1 = 'S'; s2 = 'U';
            SetWindowTextA(g_hintLbl, "Player S places 'S', Player U places 'U'. Most S-U-S sequences wins.");
            break;
        case GameKind::FOUR_IN_A_ROW:
            board = std::make_shared<FourRawBoard>();
            rows = 6; cols = 7;
            SetWindowTextA(g_hintLbl, "Click any column to drop your piece to the lowest empty row.");
            break;
        case GameKind::FIVE_BY_FIVE:
            board = std::make_shared<FiveByFiveBoard>();
            rows = 5; cols = 5;
            SetWindowTextA(g_hintLbl, "24 moves total. Most 3-in-a-row lines wins.");
            break;
        case GameKind::WORD_GAME:
            board = std::make_shared<WordBoard>();
            rows = 3; cols = 3; s1 = '1'; s2 = '2';
            SetWindowTextA(g_hintLbl, "Type a letter (A-Z) above, then click a cell to form a valid 3-letter word.");
            break;
        case GameKind::MISERE:
            board = std::make_shared<MisereBoard>();
            rows = 3; cols = 3;
            SetWindowTextA(g_hintLbl, "Avoid making 3 in a row! Making 3 in a row loses.");
            break;
        case GameKind::DIAMOND:
            board = std::make_shared<DiamondBoard>();
            rows = 7; cols = 7;
            SetWindowTextA(g_hintLbl, "Complete a line of 3 AND a line of 4 in different directions to win.");
            break;
        case GameKind::FOUR_BY_FOUR:
            board = std::make_shared<FourByFourBoard>();
            rows = 4; cols = 4;
            SetWindowTextA(g_hintLbl, "Click your piece first, then click an adjacent empty cell.");
            break;
        case GameKind::PYRAMID:
            board = std::make_shared<PyramidBoard>();
            rows = 3; cols = 5;
            SetWindowTextA(g_hintLbl, "Align 3 marks horizontally, vertically, or diagonally on the pyramid.");
            break;
        case GameKind::OBSTACLES:
            board = std::make_shared<ObstaclesBoard>();
            rows = 6; cols = 6;
            SetWindowTextA(g_hintLbl, "Align 4 in a row. After every 2 moves, 2 random '#' obstacles appear.");
            break;
        case GameKind::INFINITY_GAME:
            board = std::make_shared<InfinityBoard>();
            rows = 3; cols = 3;
            SetWindowTextA(g_hintLbl, "After 6 total moves, the oldest move disappears after each turn.");
            break;
        case GameKind::MEMORY_GAME:
            board = std::make_shared<MemoryBoard>();
            rows = 3; cols = 3;
            SetWindowTextA(g_hintLbl, "Placed marks show as '?' on screen - remember their positions!");
            break;
        default:
            break;
        }

        LayoutBoardGrid(rows, cols);
        auto p1 = MakeCharPlayer(g_currentGame.kind, n1, s1, t1);
        auto p2 = MakeCharPlayer(g_currentGame.kind, n2, s2, t2);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(board, std::array{p1, p2}, nullptr);
        g_charEngine->step_ai();
    } else {
        LayoutBoardGrid(3, 3);
        SetWindowTextA(g_hintLbl, "Pick a number (1..9), then click an empty cell to sum 15.");
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = MakeIntPlayer(n1, 1, t1);
        auto p2 = MakeIntPlayer(n2, 2, t2);
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(board, std::array{p1, p2}, nullptr);
        g_intEngine->step_ai();
    }

    SyncScreen();
}

void HandleCellClick(int r, int c) {
    if (!g_currentGame.usesInt) {
        if (!g_charEngine || g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        char sym = g_charEngine->get_current_player().get_symbol();
        std::optional<bgf::Move<char>> move;

        if (g_currentGame.kind == GameKind::WORD_GAME) {
            std::string ltxt = GetControlText(g_letterEdit);
            char chosen = '\0';
            for (unsigned char ch : ltxt) {
                if (std::isalpha(ch)) {
                    chosen = static_cast<char>(std::toupper(ch));
                    break;
                }
            }
            if (chosen == '\0') {
                SetWindowTextA(g_hintLbl, "Enter a valid letter (A-Z) first!");
                return;
            }
            move = bgf::Move<char>(r, c, chosen);
        } else if (g_currentGame.kind == GameKind::FOUR_BY_FOUR) {
            if (!g_hasOrigin) {
                if (g_charEngine->get_board().get_cell(r, c) == sym) {
                    g_originR = r;
                    g_originC = c;
                    g_hasOrigin = true;
                    SetWindowTextA(g_hintLbl, "Piece selected! Now click an adjacent empty cell.");
                    SyncScreen();
                } else {
                    SetWindowTextA(g_hintLbl, "Select one of your own pieces first.");
                }
                return;
            } else {
                move = bgf::Move<char>(g_originR * 4 + g_originC, r * 4 + c, sym);
                g_hasOrigin = false;
            }
        } else if (g_currentGame.kind == GameKind::FOUR_IN_A_ROW) {
            move = bgf::Move<char>(5, c, sym);
        } else {
            move = bgf::Move<char>(r, c, sym);
        }

        if (move && g_charEngine->submit_move(*move)) {
            while (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
                   g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                if (!g_charEngine->step_ai()) break;
            }
        } else {
            SetWindowTextA(g_hintLbl, "Invalid move! Try another cell.");
        }
    } else {
        if (!g_intEngine || g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        if (!g_selectedNum.has_value()) {
            SetWindowTextA(g_hintLbl, "Pick a number (1..9) first!");
            return;
        }

        int sym = g_intEngine->get_current_player().get_symbol();
        int num = *g_selectedNum;
        bgf::Move<int> move(r, c, num, std::make_pair(num, sym));

        if (g_intEngine->submit_move(move)) {
            g_selectedNum = std::nullopt;
            while (g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
                   g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
                if (!g_intEngine->step_ai()) break;
            }
        } else {
            SetWindowTextA(g_hintLbl, "Invalid move or number already used / wrong parity!");
        }
    }

    SyncScreen();
}

void DrawOwnerButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int id = static_cast<int>(dis->CtlID);

    COLORREF bg = COL_CELL_BG;
    COLORREF fg = COL_TEXT_LIGHT;
    COLORREF border = COL_BORDER;
    HFONT font = g_boldFont;

    if (id == ID_START_BTN) {
        bg = (dis->itemState & ODS_SELECTED) ? RGB(2, 184, 198) : COL_NEON_CYAN;
        fg = COL_BG_DARK;
        border = COL_NEON_CYAN;
    } else if (id > ID_NUM_BASE && id <= ID_NUM_BASE + 9) {
        int n = id - ID_NUM_BASE;
        bool selected = (g_selectedNum.has_value() && *g_selectedNum == n);
        bg = selected ? COL_NEON_RED : COL_CELL_BG;
        fg = selected ? RGB(255, 255, 255) : ((n % 2 == 1) ? COL_NEON_RED : COL_NEON_CYAN);
        border = selected ? RGB(255, 130, 170) : COL_BORDER;
    } else if (id >= ID_CELL_BASE) {
        int idx = id - ID_CELL_BASE;
        int r = idx / 10;
        int c = idx % 10;
        font = g_cellFont;

        std::string txt = GetControlText(dis->hwndItem);
        char ch = txt.empty() ? ' ' : txt[0];

        if (g_hasOrigin && r == g_originR && c == g_originC) {
            bg = COL_CELL_SEL;
            fg = COL_BG_DARK;
            border = RGB(254, 240, 138);
        } else if (g_currentGame.kind == GameKind::OBSTACLES && ch == '#') {
            bg = COL_CELL_OBS;
            fg = COL_TEXT_MUTED;
        } else if (!g_currentGame.usesInt) {
            if (ch == 'X' || ch == 'S') fg = COL_NEON_RED;
            else if (ch == 'O' || ch == 'U') fg = COL_NEON_CYAN;
            else if (g_currentGame.kind == GameKind::WORD_GAME && std::isalpha(static_cast<unsigned char>(ch))) {
                fg = COL_NEON_CYAN;
            }
        } else {
            int val = (ch >= '1' && ch <= '9') ? (ch - '0') : 0;
            if (val > 0) fg = (val % 2 == 1) ? COL_NEON_RED : COL_NEON_CYAN;
        }
    }

    HBRUSH hBrush = CreateSolidBrush(bg);
    HPEN hPen = CreatePen(PS_SOLID, S(2), border);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, S(10), S(10));

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    std::string text = GetControlText(dis->hwndItem);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, fg);
    HGDIOBJ oldFont = SelectObject(hdc, font);
    DrawTextA(hdc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

void DrawWinLines(HDC hdc) {
    if (g_winSegments.empty()) return;

    for (const auto& seg : g_winSegments) {
        const RECT& rStart = g_cellRects[seg.r1][seg.c1];
        const RECT& rEnd   = g_cellRects[seg.r2][seg.c2];

        int x1 = (rStart.left + rStart.right) / 2;
        int y1 = (rStart.top + rStart.bottom) / 2;
        int x2 = (rEnd.left + rEnd.right) / 2;
        int y2 = (rEnd.top + rEnd.bottom) / 2;

        HPEN glowPen = CreatePen(PS_SOLID, S(10), RGB(
            GetRValue(seg.color) / 2,
            GetGValue(seg.color) / 2,
            GetBValue(seg.color) / 2));
        HGDIOBJ oldPen = SelectObject(hdc, glowPen);
        MoveToEx(hdc, x1, y1, nullptr);
        LineTo(hdc, x2, y2);
        SelectObject(hdc, oldPen);
        DeleteObject(glowPen);

        HPEN corePen = CreatePen(PS_SOLID, S(4), seg.color);
        oldPen = SelectObject(hdc, corePen);
        MoveToEx(hdc, x1, y1, nullptr);
        LineTo(hdc, x2, y2);
        SelectObject(hdc, oldPen);
        DeleteObject(corePen);
    }
}

void CreateScaledFonts() {
    if (g_uiFont) DeleteObject(g_uiFont);
    if (g_boldFont) DeleteObject(g_boldFont);
    if (g_cellFont) DeleteObject(g_cellFont);

    g_uiFont = CreateFontA(S(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_boldFont = CreateFontA(S(15), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    g_cellFont = CreateFontA(S(28), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

void ApplyFontsToControls() {
    SendMessageA(g_gameLbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_gameCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p1Lbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p1Name, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p1Type, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p2Lbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p2Name, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_p2Type, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_statusLbl, WM_SETFONT, (WPARAM)g_boldFont, TRUE);
    SendMessageA(g_hintLbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_numLbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_letterLbl, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_letterEdit, WM_SETFONT, (WPARAM)g_boldFont, TRUE);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_hwndMain = hwnd;
        g_dpiScale = QueryWindowScale(hwnd);
        g_games = BuildGameList();
        g_hBrushBg = CreateSolidBrush(COL_BG_DARK);
        g_hBrushPanel = CreateSolidBrush(COL_PANEL);
        CreateScaledFonts();

        auto makeLabel = [&](const char* txt, DWORD style = 0) {
            return CreateWindowA("STATIC", txt, WS_VISIBLE | WS_CHILD | style,
                0, 0, S(50), S(22), hwnd, nullptr, nullptr, nullptr);
        };

        g_gameLbl = makeLabel("Game:");
        g_gameCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, S(200), S(240), hwnd, (HMENU)ID_GAME_COMBO, nullptr, nullptr);
        for (const auto& g : g_games) {
            SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)g.title.c_str());
        }
        SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);

        g_startBtn = CreateWindowA("BUTTON", "Start / Restart",
            WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            0, 0, S(130), S(28), hwnd, (HMENU)ID_START_BTN, nullptr, nullptr);

        g_p1Lbl = makeLabel("P1:");
        g_p1Name = CreateWindowA("EDIT", "Player 1",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            0, 0, S(110), S(25), hwnd, (HMENU)ID_P1_NAME, nullptr, nullptr);
        g_p1Type = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            0, 0, S(90), S(150), hwnd, (HMENU)ID_P1_TYPE, nullptr, nullptr);

        g_p2Lbl = makeLabel("P2:");
        g_p2Name = CreateWindowA("EDIT", "Player 2",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            0, 0, S(110), S(25), hwnd, (HMENU)ID_P2_NAME, nullptr, nullptr);
        g_p2Type = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            0, 0, S(90), S(150), hwnd, (HMENU)ID_P2_TYPE, nullptr, nullptr);

        g_statusLbl = makeLabel("Turn: Player X", SS_CENTER);
        g_hintLbl = makeLabel("", SS_CENTER);

        g_numLbl = CreateWindowA("STATIC", "Pick Number:", WS_CHILD,
            0, 0, S(92), S(24), hwnd, nullptr, nullptr, nullptr);
        for (int n = 1; n <= 9; ++n) {
            std::string s = std::to_string(n);
            g_numBtns[n] = CreateWindowA("BUTTON", s.c_str(),
                WS_CHILD | BS_OWNERDRAW,
                0, 0, S(36), S(32), hwnd, (HMENU)(INT_PTR)(ID_NUM_BASE + n), nullptr, nullptr);
        }

        g_letterLbl = CreateWindowA("STATIC", "Letter (A-Z):", WS_CHILD,
            0, 0, S(105), S(24), hwnd, nullptr, nullptr, nullptr);
        g_letterEdit = CreateWindowA("EDIT", "A",
            WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
            0, 0, S(48), S(30), hwnd, (HMENU)ID_LETTER_EDIT, nullptr, nullptr);
        SendMessageA(g_letterEdit, EM_SETLIMITTEXT, 1, 0);

        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                int id = ID_CELL_BASE + r * 10 + c;
                g_cells[r][c] = CreateWindowA("BUTTON", " ",
                    WS_CHILD | BS_OWNERDRAW,
                    0, 0, S(60), S(60), hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            }
        }

        ApplyFontsToControls();
        RefreshPlayerTypeCombos(0);
        StartSelectedGame();
        return 0;
    }

    case WM_SIZE: {
        LayoutBoardGrid(g_rows, g_cols);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    case WM_DPICHANGED: {
        g_dpiScale = static_cast<double>(HIWORD(wParam)) / 96.0;
        CreateScaledFonts();
        ApplyFontsToControls();

        const RECT* prc = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(hwnd, nullptr, prc->left, prc->top,
            prc->right - prc->left, prc->bottom - prc->top,
            SWP_NOZORDER | SWP_NOACTIVATE);
        LayoutBoardGrid(g_rows, g_cols);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtrl = (HWND)lParam;
        SetBkMode(hdc, TRANSPARENT);
        if (hCtrl == g_statusLbl) SetTextColor(hdc, COL_NEON_CYAN);
        else if (hCtrl == g_hintLbl) SetTextColor(hdc, COL_TEXT_MUTED);
        else SetTextColor(hdc, COL_TEXT_LIGHT);
        return (LRESULT)g_hBrushBg;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, COL_TEXT_LIGHT);
        SetBkColor(hdc, COL_PANEL);
        return (LRESULT)g_hBrushPanel;
    }

    case WM_DRAWITEM: {
        DrawOwnerButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
        return TRUE;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        FillRect(hdc, &ps.rcPaint, g_hBrushBg);

        RECT rcClient;
        GetClientRect(hwnd, &rcClient);
        int winW = rcClient.right - rcClient.left;

        HPEN pen = CreatePen(PS_SOLID, S(1), COL_BORDER);
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        HGDIOBJ oldBrush = SelectObject(hdc, g_hBrushPanel);
        RoundRect(hdc, S(16), S(8), winW - S(16), S(88), S(10), S(10));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);

        DrawWinLines(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_GAME_COMBO && code == CBN_SELCHANGE) {
            int sel = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
            RefreshPlayerTypeCombos(sel);
            return 0;
        }

        if (id == ID_START_BTN) {
            StartSelectedGame();
            return 0;
        }

        if (id > ID_NUM_BASE && id <= ID_NUM_BASE + 9) {
            g_selectedNum = id - ID_NUM_BASE;
            for (int n = 1; n <= 9; ++n) {
                InvalidateRect(g_numBtns[n], nullptr, TRUE);
            }
            return 0;
        }

        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 70) {
            int idx = id - ID_CELL_BASE;
            HandleCellClick(idx / 10, idx % 10);
            return 0;
        }
        return 0;
    }

    case WM_DESTROY: {
        if (g_hBrushBg) DeleteObject(g_hBrushBg);
        if (g_hBrushPanel) DeleteObject(g_hBrushPanel);
        if (g_uiFont) DeleteObject(g_uiFont);
        if (g_boldFont) DeleteObject(g_boldFont);
        if (g_cellFont) DeleteObject(g_cellFont);
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    EnablePerMonitorDpiAwareness();
    g_dpiScale = QueryWindowScale(nullptr);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesNeonWin";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(COL_BG_DARK);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "FCAIBoardGamesNeonWin",
        "FCAI Board Games Suite - Neon Edition (Win32)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, S(640), S(620),
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
