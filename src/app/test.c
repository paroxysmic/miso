#include "perft.h"
#include "uci.h"
int main(void) {
    initRays();
    Board* board = newBoard();
    setToFEN(board, "r2qkbnr/1bp2ppp/p1n1p3/8/PpBPP3/1QN2N2/1P3PPP/R1B1K2R w KQkq - 2 9");
    processMoveStr(board, "c1g5 c6a5 g5d8 a5b3 c4b3 b4c3 d8c7 c3b2 a1b1 b7e4" 
                   "b1b2 f8a3 b2a2 a3b4 e1e2 a6a5 c7e5 g8e7 e5g7 h8g8"
                   "g7e5 a8c8 e5g3 g8g4 h1d1 e7d5 b3d5 e4d5 a2a1 c8c2"
                   "e2f1 e8e7 f3e5 g4g8 g3h4 f7f6 g2g3 c2c8 f1e2 c8c3" 
                   "e5d3 d5b3 d1c1 g8d8 d3b4 c3c1 a1c1 a5b4 c1c7 e7d6" 
                   "c7h7 b3a4 h4f6 d8g8 h7b7 b4b3 f6e5 d6d5 b7b4 g8g5" 
                   "b4a4 g5e5 d4e5 b3b2 a4b4 b2b1r b4b1 d5e5 e2f3 e5d5" 
                   "f3f4 e6e5 f4f5 d5d4 b1d1 d4c4 f5e5 c4b3 f2f4 b3c2 d1d4 c2c3 f4f5 c3b3 f5f6 b3a3 f6f7 a3b3");
    printBoard(board, true);
    u16 bmove = getBestMove(board, 6, 1000000000l);
    printMove(bmove);
    freeBoard(board);
    return 0; 
} 