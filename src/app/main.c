#include <stdio.h>
#include <string.h>
#include "atkgen.h"
#include "board.h"
#include "perft.h"
#include "uci.h"

int main(void) {
    char line[0xffff];
    initRays();
    Board* board = newBoard();
    while(fgets(line, sizeof(line), stdin)) {
        if(isCommand(line, "uci")) {
            printf("id name Miso %s\nid author paroxysmic\nuciok\n", MISO_VERSION);
            fflush(stdout);
        } else if(isCommand(line, "isready")) {
            printf("readyok\n");
            fflush(stdout);
        } else if(isCommand(line, "ucinewgame")) {
            memset(searchTT, '\0', sizeof(transpEntry) * TT_SIZE);
            setToFEN(board, standardStart);
        } else if(isCommand(line, "position")) {
            processPosStr(board, line);
        } else if(isCommand(line, "go")) {
            GoInfo info = parseGo(line);
            if(info.perft) {
                terseDiv(board, info.perftVal);
                fflush(stdout);
            }
            else {
                uciSearch(board, info);
            }
        } else if(isCommand(line, "quit")) {
            break;
        }
    }
    freeBoard(board);
    return 0;
}
