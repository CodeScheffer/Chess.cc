# Terminal chess

Chess in C++ against the computer.

## Build and run

    g++ -std=c++17 -O2 Xadrez.cc -o xadrez
    ./xadrez

## How to play

Choose your color and level (1 to 3). To move, type the square the piece is on and the square it goes to, for example `e2e4`.

- Castling: move the king two squares (`e1g1`)
- Promotion: `e7e8q` (q, r, b or n)
- `moves` lists the legal moves
- `undo` takes back your last move
- `quit` ends the game

K king, Q queen, R rook, B bishop, N knight, P pawn. Uppercase pieces are white.
