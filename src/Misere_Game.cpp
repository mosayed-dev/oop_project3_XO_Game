#include "Misere_Game.h"
using namespace std;

// لوحة 3x3 وكل خانة فيها مسافة (فاضية)
MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, ' ') {}

bool MisereBoard::has_three(char s) const {
    // الصفوف والأعمدة
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    // القطرين
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    return false;
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // نرفض الخانة اللي برا اللوحة أو المليانة
    if (!in_bounds(x, y) || board[x][y] != ' ') return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// ما فيه فوز مباشر، الفوز يجي لما الخصم يخسر
bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

// اللي يكمل 3 يخسر
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

// تعادل: 9 حركات وآخر لاعب ما عمل خط
bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !has_three(player.get_symbol());
}

// الخانات الفاضية (يستخدمها اللاعب العشوائي)
vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ننشئ لاعب واحد: إنسان أو كمبيوتر
shared_ptr<bgf::Player<char>> MisereConsoleUI::create_player(string label, char symbol) {
    string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::HUMAN) {
        return make_shared<bgf::Player<char>>(name, symbol, type);
    }
    return make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

array<shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto player1 = create_player("Player X", 'X');
    auto player2 = create_player("Player O", 'O');
    return {player1, player2};
}

optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";

    // لو كتب حروف بدل أرقام نمسح الإدخال ونعيد السؤال
    while (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Please enter two numbers: ";
    }

    // الأرقام الغلط يرفضها update_board
    return bgf::Move<char>(x, y, player.get_symbol());
}
