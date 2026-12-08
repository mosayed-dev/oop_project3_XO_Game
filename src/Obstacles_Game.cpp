#include "Obstacles_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <utility>

ObstaclesBoard::ObstaclesBoard() : bgf::Board<char>(6, 6, BLANK) {}

bool ObstaclesBoard::has_four(char symbol) const {
    const int directions[4][2] = {{0,1}, {1,0}, {1,1}, {1,-1}};
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : directions) {
                int end_r = r + 3 * d[0];
                int end_c = c + 3 * d[1];
                if (!in_bounds(end_r, end_c)) continue;
                bool match = true;
                for (int k = 1; k < 4; ++k) {
                    if (board[r + k*d[0]][c + k*d[1]] != symbol) {
                        match = false;
                        break;
                    }
                }
                if (match) return true;
            }
        }
    }
    return false;
}

void ObstaclesBoard::add_random_obstacles() {
    std::vector<std::pair<int,int>> empty_cells;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) empty_cells.push_back({r,c});

    static std::mt19937 rng(std::random_device{}());
    std::shuffle(empty_cells.begin(), empty_cells.end(), rng);

    const int count = std::min(2, static_cast<int>(empty_cells.size()));
    for (int i = 0; i < count; ++i) {
        auto [r,c] = empty_cells[i];
        board[r][c] = OBSTACLE;
    }
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    const int r = move.get_x();
    const int c = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(r,c) || (symbol != 'X' && symbol != 'O') || board[r][c] != BLANK)
        return false;

    board[r][c] = symbol;
    ++n_moves;

    // One round consists of one move by X and one move by O.
    if (n_moves % 2 == 0) {
        ++rounds_completed;
        add_random_obstacles();
    }
    return true;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    for (const auto& row : board)
        for (char cell : row)
            if (cell == BLANK) return false;
    return true;
}

std::vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == BLANK) moves.emplace_back(r,c,symbol);
    return moves;
}

ObstaclesConsoleUI::ObstaclesConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        // The framework's generic AI option uses the random player for this game.
        if (type == bgf::PlayerType::AI)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 5): ";
    while (!(std::cin >> row >> col) || row < 0 || row > 5 || col < 0 || col > 5) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 5: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
