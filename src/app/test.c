#include "perft.h"
#include "uci.h"
int main(void) {
    initRays();
    Board* board = newBoard();
    freeBoard(board);
    return 0; 
} 