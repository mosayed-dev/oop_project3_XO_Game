#include "SUS_game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

/*
انا محتاج بعد كل نقلة اتحقق من الصف والعمود وساعات القطر او القطرين 
العمود والصف دائما 
القطر مع الاركان 
القطرين لما اكتب في النص 
اتحقق انها عملت sus
وازود الاكسور واحد 
عنبر الموت 
ومحتاج التحقق من الفوز ميكنش في كل خطوة لكن يكون في نهاية اللعبة 
وفي تحقق الفوز اتحقق مين جمع اسكور اكتر وهو الفائز ولو الاتنين زي بعض يبقى تعادل
*/
int SUSBoard::count_sus_through(int x, int y) const {
    int count = 0;

    auto is_sus = [](char a, char b, char c) {
        return a == 'S' && b == 'U' && c == 'S';
    };

    // Row x
    if (is_sus(board[x][0], board[x][1], board[x][2])) {
        ++count;
    }

    // Column y
    if (is_sus(board[0][y], board[1][y], board[2][y])) {
        ++count;
    }

    // Main diagonal
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) {
        ++count;
    }

    // Anti-diagonal
    if (x + y == 2 && is_sus(board[0][2], board[1][1], board[2][0])) {
        ++count;
    }

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym != 'S' && sym != 'U') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    int gained = count_sus_through(x, y);
    if (sym == 'S') {
        s_score += gained;
    } else {
        u_score += gained;
    }

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    char sym = board[x][y];
    int lost = count_sus_through(x, y);
    if (sym == 'S') {
        s_score -= lost;
    } else {
        u_score -= lost;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    if (s_score == u_score) {
        return false;
    }

    char s = player.get_symbol();
    if (s == 'S') {
        return s_score > u_score;
    }
    if (s == 'U') {
        return u_score > s_score;
    }
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == 9 && s_score == u_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::evaluate_board(const SUSBoard& b) const {
    int my_score = (this->symbol == 'S') ? b.get_s_score() : b.get_u_score();
    int opp_score = (this->symbol == 'S') ? b.get_u_score() : b.get_s_score();
    return my_score - opp_score;
}

int SUSMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, char current_sym, bool is_maximizing) const {
    const auto* sus_b = dynamic_cast<const SUSBoard*>(&sim_board);
    if (!sus_b) return 0;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    if (sim_board.game_is_over(self_probe)) {
        return evaluate_board(*sus_b) * 100 - depth;
    }

    if (depth >= 4) {
        return evaluate_board(*sus_b) * 10;
    }

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_sym);
    if (moves.empty()) {
        return evaluate_board(*sus_b) * 10;
    }

    char next_sym = (current_sym == 'S') ? 'U' : 'S';

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, next_sym, false));
            sim_board.undo_move(move);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, next_sym, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    char next_sym = opponent_symbol();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, next_sym, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}