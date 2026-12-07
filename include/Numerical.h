#ifndef NUMERICAL_H_
#define NUMERICAL_H_

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <algorithm> // Required for std::binary_search


// std::vector<int> nums = {1, 2, 3, 4, 5, 6, 7, 8, 9};


class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = '0';
    std::array<bool, 10> used_numbers{}; // tracks numbers 1..9

    bool is_valid_number_for_symbol(int num, int parity_code) const;
    bool line_sums_to_15(int a, int b, int c) const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalAIPlayer : public bgf::Player<int> {
private:
    int opponent_symbol() const;
    int minimax(bgf::Board<int>& sim_board, int depth, int current_sym, bool is_maximizing) const;

public:
    NumericalAIPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};

#endif // NUMERICAL_H_
