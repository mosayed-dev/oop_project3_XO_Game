#include "../include/WordGame.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

// ==================== WordBoard ====================

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary("dic.txt");
}

void WordBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        file.open("../" + filename);
    }

    std::string word;
    while (file >> word) {
        if (word.size() == 3) {
            for (char& ch : word) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            dictionary.insert(word);
        }
    }
}

bool WordBoard::is_valid_word(const std::string& word) const {
    if (word.size() != 3) return false;
    for (char ch : word) {
        if (ch == BLANK) return false;
    }
    return dictionary.find(word) != dictionary.end();
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    // For RandomPlayer whose default symbol is '1' or '2', pick a random letter A-Z
    if (!std::isalpha(static_cast<unsigned char>(sym))) {
        sym = static_cast<char>('A' + (std::rand() % 26));
    }

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& /*player*/) const {
    // Check all rows (left-to-right and right-to-left)
    for (int r = 0; r < 3; ++r) {
        std::string row_str{ board[r][0], board[r][1], board[r][2] };
        std::string row_rev{ board[r][2], board[r][1], board[r][0] };
        if (is_valid_word(row_str) || is_valid_word(row_rev)) return true;
    }

    // Check all columns (top-to-bottom and bottom-to-top)
    for (int c = 0; c < 3; ++c) {
        std::string col_str{ board[0][c], board[1][c], board[2][c] };
        std::string col_rev{ board[2][c], board[1][c], board[0][c] };
        if (is_valid_word(col_str) || is_valid_word(col_rev)) return true;
    }

    // Check main diagonal
    std::string diag1{ board[0][0], board[1][1], board[2][2] };
    std::string diag1_rev{ board[2][2], board[1][1], board[0][0] };
    if (is_valid_word(diag1) || is_valid_word(diag1_rev)) return true;

    // Check anti-diagonal
    std::string diag2{ board[0][2], board[1][1], board[2][0] };
    std::string diag2_rev{ board[2][0], board[1][1], board[0][2] };
    if (is_valid_word(diag2) || is_valid_word(diag2_rev)) return true;

    return false;
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    char letter = std::isalpha(static_cast<unsigned char>(symbol))
        ? static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)))
        : static_cast<char>('A' + (std::rand() % 26));

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, letter);
            }
        }
    }
    return moves;
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char ch;
    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), col (0-2), and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> ch) ||
        x < 0 || x > 2 || y < 0 || y > 2 ||
        !std::isalpha(static_cast<unsigned char>(ch))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and a single letter (A-Z): ";
    }

    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return bgf::Move<char>(x, y, ch);
}