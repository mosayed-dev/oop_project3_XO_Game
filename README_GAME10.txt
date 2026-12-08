Game 10 - Obstacles Tic-Tac-Toe
================================

Added to the supplied FCAI Board Games project.

Rules implemented:
- 6x6 board.
- X and O take alternating turns.
- After each complete round (one X move and one O move), two empty cells
  are selected randomly and marked with #.
- Obstacle cells cannot be played.
- Four consecutive marks horizontally, vertically, or diagonally win.
- The game is a draw when no empty cells remain.

Build from this folder:
    g++ -std=c++17 -Wall main.cpp -Iinclude src/*.cpp -o xo_app

Run:
    ./xo_app

Choose option 10 from the menu.
Coordinates are zero-based (0 through 5).
