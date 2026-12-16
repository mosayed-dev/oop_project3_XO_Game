#include "Diamond_Game.h"
#include <cstdlib>
#include <limits>

DiamondBoard::DiamondBoard() : bgf::Board<char>(7, 7, '.') {
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (!is_inside(r, c)) {
                board[r][c] = '#';
            }
        }
    }
}

bool DiamondBoard::is_inside(int r, int c) const {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!in_bounds(r, c)) {
        return false;
    }
    if (board[r][c] != '.') {
        return false;
    }

    board[r][c] = move.get_symbol();
    last_row = r;
    last_col = c;
    n_moves++;
    return true;
}

int DiamondBoard::count_line(int dr, int dc, char s) const {
    int count = 1;

    int r = last_row + dr;
    int c = last_col + dc;
    while (in_bounds(r, c) && board[r][c] == s) {
        count++;
        r += dr;
        c += dc;
    }

    r = last_row - dr;
    c = last_col - dc;
    while (in_bounds(r, c) && board[r][c] == s) {
        count++;
        r -= dr;
        c -= dc;
    }

    return count;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    int max_len[4] = {0, 0, 0, 0};

    for (int d = 0; d < 4; d++) {
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                if (!is_inside(r, c) || board[r][c] != s) continue;

                int pr = r - dr[d];
                int pc = c - dc[d];
                if (in_bounds(pr, pc) && board[pr][pc] == s) continue;

                int len = 0;
                int cr = r, cc = c;
                while (in_bounds(cr, cc) && is_inside(cr, cc) && board[cr][cc] == s) {
                    len++;
                    cr += dr[d];
                    cc += dc[d];
                }

                if (len > max_len[d]) {
                    max_len[d] = len;
                }
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        if (max_len[i] >= 4) {
            for (int j = 0; j < 4; j++) {
                if (i != j && max_len[j] >= 3) {
                    return true;
                }
            }
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (board[r][c] == '.') {
                moves.push_back(bgf::Move<char>(r, c, symbol));
            }
        }
    }
    return moves;
}

std::shared_ptr<bgf::Player<char>>
DiamondConsoleUI::create_player(std::string label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    return { create_player("Player 1 (X)", 'X'),
             create_player("Player 2 (O)", 'O') };
}

std::optional<bgf::Move<char>>
DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-6): ";

    int r, c;
    if (std::cin >> r >> c) {
        return bgf::Move<char>(r, c, player.get_symbol());
    }

    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return std::nullopt;
}