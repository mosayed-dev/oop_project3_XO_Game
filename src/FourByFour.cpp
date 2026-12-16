#include "../include/FourByFour.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <limits>

// Encoding move: x = from_r * 4 + from_c, y = to_r * 4 + to_c

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    // Initial positions for X and O on top and bottom rows
    board[0][0] = 'X'; board[0][1] = 'O'; board[0][2] = 'X'; board[0][3] = 'O';
    board[3][0] = 'O'; board[3][1] = 'X'; board[3][2] = 'O'; board[3][3] = 'X';
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int from_idx = move.get_x();
    int to_idx = move.get_y();
    char sym = move.get_symbol();

    if (from_idx < 0 || from_idx >= 16 || to_idx < 0 || to_idx >= 16) {
        return false;
    }

    int r1 = from_idx / 4, c1 = from_idx % 4;
    int r2 = to_idx / 4, c2 = to_idx % 4;

    if (board[r1][c1] != sym || board[r2][c2] != BLANK) {
        return false;
    }

    // Must move orthogonally by exactly 1 step (up, down, left, or right)
    if (std::abs(r1 - r2) + std::abs(c1 - c2) != 1) {
        return false;
    }

    board[r1][c1] = BLANK;
    board[r2][c2] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    int from_idx = move.get_x();
    int to_idx = move.get_y();
    char sym = move.get_symbol();

    if (from_idx < 0 || from_idx >= 16 || to_idx < 0 || to_idx >= 16) {
        return false;
    }

    int r1 = from_idx / 4, c1 = from_idx % 4;
    int r2 = to_idx / 4, c2 = to_idx % 4;

    if (board[r2][c2] != sym || board[r1][c1] != BLANK) {
        return false;
    }

    board[r2][c2] = BLANK;
    board[r1][c1] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Check 3-in-a-row horizontally
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) return true;
        }
    }

    // Check 3-in-a-row vertically
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) return true;
        }
    }

    // Check 3-in-a-row diagonally (main diagonals)
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) return true;
        }
    }

    // Check 3-in-a-row diagonally (anti-diagonals)
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) return true;
        }
    }

    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    return get_valid_moves(player.get_symbol()).empty() || n_moves >= 100;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && board[nr][nc] == BLANK) {
                        moves.emplace_back(r * 4 + c, nr * 4 + nc, symbol);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::AI:
            return std::make_shared<FourByFourAIPlayer>(name, symbol);
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r1, c1, r2, c2;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter move (from_row from_col to_row to_col) [0-3]: ";

    while (!(std::cin >> r1 >> c1 >> r2 >> c2) ||
        r1 < 0 || r1 > 3 || c1 < 0 || c1 > 3 ||
        r2 < 0 || r2 > 3 || c2 < 0 || c2 > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers (from_row from_col to_row to_col) [0-3]: ";
    }

    return bgf::Move<char>(r1 * 4 + c1, r2 * 4 + c2, player.get_symbol());
}
        // ==================== FourByFourAIPlayer ====================

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int FourByFourAIPlayer::minimax(bgf::Board<char>& board, int depth, int alpha, int beta, bool is_max, char ai_sym, char opp_sym) {
    bgf::Player<char> ai_p("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_p("OPP", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_p)) return 100 - depth;
    if (board.is_win(opp_p)) return depth - 100;
    if (depth >= 4 || board.is_draw(ai_p)) return 0;

    char current_sym = is_max ? ai_sym : opp_sym;

    if (is_max) {
        int best = -1000;
        for (const auto& move : board.get_valid_moves(current_sym)) {
            board.update_board(move);
            best = std::max(best, minimax(board, depth + 1, alpha, beta, false, ai_sym, opp_sym));
            board.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = 1000;
        for (const auto& move : board.get_valid_moves(current_sym)) {
            board.update_board(move);
            best = std::min(best, minimax(board, depth + 1, alpha, beta, true, ai_sym, opp_sym));
            board.undo_move(move);

            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    const bgf::Board<char>* orig = get_board_ptr();
    if (!orig) return std::nullopt;

    auto board = orig->clone();
    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    int best_score = -1000;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : board->get_valid_moves(ai_sym)) {
        board->update_board(move);
        int score = minimax(*board, 0, -1000, 1000, false, ai_sym, opp_sym);
        board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
