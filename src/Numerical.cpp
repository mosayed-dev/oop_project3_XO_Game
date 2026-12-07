#include "Numerical.h"

// Your cpp content goes here
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
        used_numbers.fill(false);
}

bool NumericalBoard::is_valid_number_for_symbol(int num, int parity_code) const {
    if (num < 1 || num > 9) return false;
    if (used_numbers[num]) return false;
    if (parity_code == 1) return (num % 2 == 1);
    if (parity_code == 2) return (num % 2 == 0);
    return false;
}

bool NumericalBoard::line_sums_to_15(int a, int b, int c) const {
    return (a != BLANK && b != BLANK && c != BLANK) && (a + b + c == 15);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();


    int parity_code = 0;
    if (move.has_origin()) {
        parity_code = move.get_origin()->second;
    } else {
        // Fallback if called with parity encoded in origin absent: infer from current turn count
        parity_code = (n_moves % 2 == 0) ? 1 : 2;
    }

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (!is_valid_number_for_symbol(num, parity_code)) {
        return false;
    }

    board[x][y] = num;
    used_numbers[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int placed_num = board[x][y];
    if (placed_num >= 1 && placed_num <= 9) {
        used_numbers[placed_num] = false;
    }
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& /*player*/) const {
    for (int i = 0; i < 3; ++i) {
        if (line_sums_to_15(board[i][0], board[i][1], board[i][2]) ||
            line_sums_to_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return line_sums_to_15(board[0][0], board[1][1], board[2][2]) ||
           line_sums_to_15(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    std::vector<int> available_nums;

    for (int n = 1; n <= 9; ++n) {
        if (is_valid_number_for_symbol(n, symbol)) {
            available_nums.push_back(n);
        }
    }

    moves.reserve((9 - n_moves) * available_nums.size());
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num : available_nums) {
                    moves.emplace_back(i, j, num, std::make_pair(num, symbol));
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalMinimaxPlayer ====================

NumericalAIPlayer::NumericalAIPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int NumericalAIPlayer::opponent_symbol() const {
    return (this->symbol == 1) ? 2 : 1;
}

int NumericalAIPlayer::minimax(bgf::Board<int>& sim_board, int depth, int current_sym, bool is_maximizing) const {
    bgf::Player<int> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<int> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) {
        // Whoever just completed 15 won; if it was the maximizing side, positive score, else negative
        return is_maximizing ? (depth - 10) : (10 - depth);
    }
    if (sim_board.is_draw(self_probe)) {
        return 0;
    }
    if (depth >= 6) {
        return 0; // Depth bound to keep moves snappy in 9-number branching
    }

    std::vector<bgf::Move<int>> moves = sim_board.get_valid_moves(current_sym);
    if (moves.empty()) return 0;

    int next_sym = (current_sym == 1) ? 2 : 1;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            if (sim_board.is_win(self_probe)) {
                sim_board.undo_move(move);
                return 10 - depth;
            }
            int score = minimax(sim_board, depth + 1, next_sym, false);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            if (sim_board.is_win(opp_probe)) {
                sim_board.undo_move(move);
                return depth - 10;
            }
            int score = minimax(sim_board, depth + 1, next_sym, true);
            sim_board.undo_move(move);
            best_score = std::min(best_score, score);
        }
        return best_score;
    }
}

std::optional<bgf::Move<int>> NumericalAIPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<int> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    int next_sym = opponent_symbol();

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = 0;
        if (sim_board->is_win(self_probe)) {
            score = 100;
        } else {
            score = minimax(*sim_board, 1, next_sym, false);
        }
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalAIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    std::string pool = (player.get_symbol() == 1) ? "Odd (1, 3, 5, 7, 9)" : "Even (2, 4, 6, 8)";

    std::cout << "\n" << player.get_name() << " [" << pool << "]"
              << ", enter row (0-2), col (0-2), and number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter three integers (row col number): ";
    }

    return bgf::Move<int>(x, y, num, std::make_pair(num, player.get_symbol()));
}