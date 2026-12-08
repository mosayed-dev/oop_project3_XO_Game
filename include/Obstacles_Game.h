#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class ObstaclesBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char OBSTACLE = '#';
    int rounds_completed = 0;

    bool has_four(char symbol) const;
    void add_random_obstacles();

public:
    ObstaclesBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class ObstaclesConsoleUI : public bgf::ConsoleUI<char> {
public:
    ObstaclesConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
