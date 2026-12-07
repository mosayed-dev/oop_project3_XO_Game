#include "Infinity_Game.h"
#include <iostream>
#include <limits>
#include <utility>

// البورد يبدأ فاضي 3 في 3
InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// نفحص 3 صفوف و 3 اعمدة والقطرين
bool InfinityBoard::has_three(char s) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    return false;
}

// اهم دالة في اللعبة
bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // اذا المكان برا البورد او مليان نرفض الحركة
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    // نحط العلامة الجديدة
    board[x][y] = sym;
    ++n_moves;
    order.push_back({x, y});

    // لازم نفحص الفوز قبل المسح
    // لان ممكن العلامة اللي بنمسحها تكون من خط الفوز نفسه
    if (!has_three(sym)) {
        // من الحركة السابعة نمسح اقدم علامة بعد كل حركة
        if (n_moves > 6) {
            std::pair<int, int> oldest = order[0];
            order.erase(order.begin());
            board[oldest.first][oldest.second] = BLANK;
        }
    }
    return true;
}

// نفحص اذا اللاعب هذا فاز
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

// ما فيه تعادل في اللعبة هذي
// البورد عمره ما يمتلي لان فيه 6 علامات بس
bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

// كل الخانات الفاضية، عشان اللاعب العشوائي يختار منها
std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// واجهة اللعبة في الكونسول
InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// نجهز اللاعب الاول
// اذا اختار عشوائي نعطيه Random، واذا اختار ذكي نعطيه عشوائي بعد
// لان لسه ما سويت ذكاء اصطناعي للعبة هذي
std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");
    std::shared_ptr<bgf::Player<char>> player1;
    if (type1 == bgf::PlayerType::RANDOM || type1 == bgf::PlayerType::AI) {
        player1 = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    } else {
        player1 = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    }

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");
    std::shared_ptr<bgf::Player<char>> player2;
    if (type2 == bgf::PlayerType::RANDOM || type2 == bgf::PlayerType::AI) {
        player2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    } else {
        player2 = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    }

    return {player1, player2};
}

// ناخذ حركة اللاعب، الصف والعمود من 0 الى 2
std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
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