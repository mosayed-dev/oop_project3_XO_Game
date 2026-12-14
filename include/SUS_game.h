#ifndef SUS_GAME_H_
#define SUS_GAME_H_

#include "BoardGame_Framework.h"
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int s_score = 0; // Points earned by player placing 'S'
    int u_score = 0; // Points earned by player placing 'U'

    // Counts how many S-U-S sequences contain cell (x, y)
    int count_sus_through(int x, int y) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_s_score() const { return s_score; }
    int get_u_score() const { return u_score; }
};

class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const SUSBoard& b) const;
    int minimax(bgf::Board<char>& sim_board, int depth, char current_sym, bool is_maximizing) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif // SUS_GAME_H_