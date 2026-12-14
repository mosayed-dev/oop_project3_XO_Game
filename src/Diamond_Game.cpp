#include "Diamond_Game.h"
#include <cstdlib>

// لوحة 5×5 النقطة معناها خانة فاضية
DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, '.') {
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            // الخانة اللي برا المعيّن نقفلها
            if (!is_inside(r, c)) {
                board[r][c] = '#';
            }
        }
    }
}

// مركز اللوحة (2, 2) والخانة جوه المعيّن لو بعدها عنه 2 أو أقل
bool DiamondBoard::is_inside(int r, int c) const {
    return std::abs(r - 2) + std::abs(c - 2) <= 2;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    // نرفض لو برا اللوحة
    if (!in_bounds(r, c)) {
        return false;
    }
    // نرفض لو الخانة مقفولة أو مليانة
    if (board[r][c] != '.') {
        return false;
    }

    board[r][c] = move.get_symbol();
    last_row = r;
    last_col = c;
    n_moves++;
    return true;
}

// نعدّ العلامات ورا بعض في اتجاه واحد، بداية من آخر حركة
int DiamondBoard::count_line(int dr, int dc, char s) const {
    int count = 1;

    // ناحية قدام
    int r = last_row + dr;
    int c = last_col + dc;
    while (in_bounds(r, c) && board[r][c] == s) {
        count++;
        r += dr;
        c += dc;
    }

    // ناحية ورا
    r = last_row - dr;
    c = last_col - dc;
    while (in_bounds(r, c) && board[r][c] == s) {
        count++;
        r -= dr;
        c -= dc;
    }

    return count;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // لازم آخر حركة تكون بتاعة اللاعب ده
    if (last_row == -1 || board[last_row][last_col] != s) {
        return false;
    }

    int counts[4];
    counts[0] = count_line(0, 1, s);   // أفقي
    counts[1] = count_line(1, 0, s);   // رأسي
    counts[2] = count_line(1, 1, s);   // قطر
    counts[3] = count_line(1, -1, s);  // القطر التاني

    int threes = 0;
    int fours = 0;
    for (int i = 0; i < 4; i++) {
        if (counts[i] >= 3) threes++;
        if (counts[i] >= 4) fours++;
    }

    // اتجاه فيه 4، ومعاه اتجاه تاني فيه 3 على الأقل
    return fours >= 1 && threes >= 2;
}

// تعادل لو الـ13 خانة اتملت من غير فوز
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 13 && !is_win(player);
}

// كل الخانات الفاضية، عشان اللاعب العشوائي
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            if (board[r][c] == '.') {
                moves.push_back(bgf::Move<char>(r, c, symbol));
            }
        }
    }
    return moves;
}

std::shared_ptr<bgf::Player<char>>
DiamondConsoleUI::create_player(std::string label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    }
    // مفيش Smart AI، فأي اختيار تاني يبقى لاعب عشوائي
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    return { create_player("Player 1 (X)", 'X'),
             create_player("Player 2 (O)", 'O') };
}

std::optional<bgf::Move<char>>
DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-4): ";

    int r, c;
    if (std::cin >> r >> c) {
        return bgf::Move<char>(r, c, player.get_symbol());
    }

    // لو كتب حاجة مش رقم، نمسحها ونطلب تاني
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return std::nullopt;
}