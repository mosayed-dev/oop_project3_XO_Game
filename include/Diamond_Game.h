#pragma once
#include "BoardGame_Framework.h"

class DiamondBoard : public bgf::Board<char> {
private:
    int last_row = -1;
    int last_col = -1;

    bool is_inside(int r, int c) const;
    int count_line(int dr, int dc, char s) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

private:
    std::shared_ptr<bgf::Player<char>> create_player(std::string label, char symbol);
};