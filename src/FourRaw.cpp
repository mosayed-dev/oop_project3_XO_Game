#include "FourRaw.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourRawBoard ====================

FourRawBoard::FourRawBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourRawBoard::update_board(const bgf::Move<char>& move) {
    int y = move.get_y();
    char sym = move.get_symbol();

    if (y < 0 || y >= columns) {
        return false;
    }

    int target_row = rows - 1;
    while (target_row >= 0 && board[target_row][y] != BLANK) {
        --target_row;
    }

    if (target_row < 0) {
        return false; // Column is full
    }

    board[target_row][y] = sym;
    ++n_moves;
    return true;
}

bool FourRawBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourRawBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // 1. Horizontal (4 in a row): all rows (0..5), cols (0..3)
    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y <= columns - 4; ++y) {
            if (board[x][y] == s &&
                board[x][y + 1] == s &&
                board[x][y + 2] == s &&
                board[x][y + 3] == s) {
                return true;
            }
        }
    }

    // 2. Vertical (4 in a column): rows (0..2), all cols (0..6)
    for (int x = 0; x <= rows - 4; ++x) {
        for (int y = 0; y < columns; ++y) {
            if (board[x][y] == s &&
                board[x + 1][y] == s &&
                board[x + 2][y] == s &&
                board[x + 3][y] == s) {
                return true;
            }
        }
    }

    // 3. Main diagonal (down-right): rows (0..2), cols (0..3)
    for (int x = 0; x <= rows - 4; ++x) {
        for (int y = 0; y <= columns - 4; ++y) {
            if (board[x][y] == s &&
                board[x + 1][y + 1] == s &&
                board[x + 2][y + 2] == s &&
                board[x + 3][y + 3] == s) {
                return true;
            }
        }
    }

    // 4. Anti-diagonal (down-left): rows (0..2), cols (0..3) using y + 3 as top-right start
    for (int x = 0; x <= rows - 4; ++x) {
        for (int y = 0; y <= columns - 4; ++y) {
            if (board[x][y + 3] == s &&
                board[x + 1][y + 2] == s &&
                board[x + 2][y + 1] == s &&
                board[x + 3][y] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourRawBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 42 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourRawBoard::clone() const {
    return std::make_unique<FourRawBoard>(*this);
}

std::vector<bgf::Move<char>> FourRawBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);

    for (int j = 0; j < columns; ++j) {
        for (int i = rows - 1; i >= 0; --i) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
                break;
            }
        }
    }
    return moves;
}

// ==================== FourRawMinimaxPlayer ====================

FourRawMinimaxPlayer::FourRawMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourRawMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourRawMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;
    if (sim_board.is_draw(self_probe)) return 0;

    // Depth cap keeps 6x7 search fast in console play
    constexpr int MAX_DEPTH = 5;
    if (depth >= MAX_DEPTH) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourRawMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        // Immediate win check so AI never misses a 1-move win
        if (sim_board->is_win(self_probe)) {
            sim_board->undo_move(move);
            return move;
        }
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourRawConsoleUI ====================

FourRawConsoleUI::FourRawConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourRawConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourRawMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourRawConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column y (0 to 6): ";

    while (!(std::cin >> y) || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    return bgf::Move<char>(5, y, player.get_symbol());
}