#include "perft.h"
#include "uci.h"
int main(void) {
    initRays();
    Board* board = newBoard();
    setToFEN(board, standardStart);
    u16 move = getBestMove(board, 6, 100000);
    printMove(move);
    freeBoard(board);
    return 0; 
} 