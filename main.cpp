#include <iostream>
#include <limits>
#include "include/BoardGame_Framework.h"
#include "include/XO_Game.h"

// Individual Games
#include "include/SUS_game.h"
#include "include/FourRaw.h"

#include "include/FiveByFive.h"
#include "include/WordGame.h"

#include "include/Misere_Game.h"
#include "include/Diamond_Game.h"

#include "include/FourByFour.h"
#include "include/Pyramid.h"

// Group Games
#include "include/Numerical.h"
#include "include/Obstacles_Game.h"
#include "include/Infinity_Game.h"

#include "include/Memory.h"


// -1 classical xo game
void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 1. SUS game
void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 2. Four-in-a-row game
void play_four_in_a_row() {
    auto ui = std::make_shared<FourRawConsoleUI>();
    auto board = std::make_shared<FourRawBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 3. 5x5 Tic Tac Toe game
void play_five_by_five() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 4. Word Tic-tac-toe game
void play_word() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 5. Misère Tic Tac Toe game
void play_Misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 6. Diamond Tic-Tac-Toe game
void play_Diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 7. 4x4 Tic-Tac-Toe game
void play_four_by_four() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 8. Pyramid Tic-Tac-Toe game
void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 9. Numerical Tic-Tac-Toe (Group)
void play_numerical(){
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

// 10. Obstacles Tic-Tac-Toe (Group)
void play_obstacles() {
    auto ui = std::make_shared<ObstaclesConsoleUI>();
    auto board = std::make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 11. Infinity Tic-Tac-Toe (Group)
void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// 12. Ultimate Tic Tac Toe (Group)


// 13. Memory Tic-Tac-Toe (Group)
void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// g++ -std=c++17 -Wall main.cpp -Iinclude src/*.cpp -o xo_app
// to run the game

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "-1. Classic X-O (3x3)\n"
            << "1. SUS Game (3x3)\n"
            << "2. Four-in-a-row (6x7)\n"
            << "3. 5x5 Tic Tac Toe (5x5)\n"
            << "4. Word Tic-tac-toe (3x3)\n"
            << "5. Misere Tic Tac Toe (3x3)\n"
            << "6. Diamond Tic-Tac-Toe (5x5)\n"
            << "7. 4x4 Tic-Tac-Toe (4x4)\n"
            << "8. Pyramid Tic-Tac-Toe (3x5)\n"
            << "9. Numerical Tic-Tac-Toe (3x3)\n"
            << "10. Obstacles Tic-Tac-Toe (6x6)\n"
            << "11. Infinity Tic-Tac-Toe (3x3)\n"
            << "13. Memory Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case -1:
            play_xo();
            break;
        case 1:
            play_sus();
            break;
        case 2:
            play_four_in_a_row();
            break;
        case 3:
            play_five_by_five();
            break;
        case 4:
            play_word();
            break;
        case 5:
            play_Misere();
            break;
        case 6:
            play_Diamond();
            break;
        case 7:
            play_four_by_four();
            break;
        case 8:
            play_pyramid();
            break;
        case 9:
            play_numerical();
            break;
        case 10:
            play_obstacles();
            break;
        case 13:
            play_memory();
            break;
        case 11:
            play_infinity();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
