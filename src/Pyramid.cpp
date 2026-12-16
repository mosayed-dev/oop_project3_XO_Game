#include "../include/Pyramid.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLANK) {
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    bool in_pyramid = (x == 0 && y == 2) ||
        (x == 1 && y >= 1 && y <= 3) ||
        (x == 2 && y >= 0 && y <= 4);

    if (!in_bounds(x, y) || !in_pyramid || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}
bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // الصف الأوسط
    if (board[1][1] == s && board[1][2] == s && board[1][3] == s) return true;

    // الصف الأخير (3 احتمالات)
    if (board[2][0] == s && board[2][1] == s && board[2][2] == s) return true;
    if (board[2][1] == s && board[2][2] == s && board[2][3] == s) return true;
    if (board[2][2] == s && board[2][3] == s && board[2][4] == s) return true;

    // العمود الرأسي في النص
    if (board[0][2] == s && board[1][2] == s && board[2][2] == s) return true;

    // القطرين المائلين للهرم
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    if (board[0][2] == s && board[1][3] == s && board[2][4] == s) return true;

    return false;
}
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            bool in_pyramid = (i == 0 && j == 2) ||
                (i == 1 && j >= 1 && j <= 3) ||
                (i == 2 && j >= 0 && j <= 4);
            if (in_pyramid && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::AI:
            return std::make_shared<PyramidAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), x (0 to 2) and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers for x (0-2) and y (0-4) : ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
// ==================== PyramidAIPlayer ====================

PyramidAIPlayer::PyramidAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int PyramidAIPlayer::minimax(bgf::Board<char>& board, int depth, bool is_max, char ai_sym, char opp_sym) {
    bgf::Player<char> ai_p("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_p("OPP", opp_sym, bgf::PlayerType::HUMAN);

    if (board.is_win(ai_p)) return 10 - depth;
    if (board.is_win(opp_p)) return depth - 10;
    if (board.is_draw(ai_p)) return 0;

    char current_sym = is_max ? ai_sym : opp_sym;
    int best = is_max ? -1000 : 1000;

    for (const auto& move : board.get_valid_moves(current_sym)) {
        board.update_board(move);
        int score = minimax(board, depth + 1, !is_max, ai_sym, opp_sym);
        board.undo_move(move);

        best = is_max ? std::max(best, score) : std::min(best, score);
    }
    return best;
}

std::optional<bgf::Move<char>> PyramidAIPlayer::choose_move() {
    const bgf::Board<char>* orig = get_board_ptr();
    if (!orig) return std::nullopt;

    auto board = orig->clone();
    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    int best_score = -1000;
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : board->get_valid_moves(ai_sym)) {
        board->update_board(move);
        int score = minimax(*board, 0, false, ai_sym, opp_sym);
        board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
