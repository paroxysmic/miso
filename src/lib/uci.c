#include "uci.h"
bool isCommand(const char* query, const char* cmd) {
    size_t n = strlen(cmd);
    return !strncmp(query, cmd, n) && 
        (query[n] == '\0' || query[n] == ' ' || query[n] == '\n');
}
void processPosStr(Board* board, const char* line) {
    const char* p = line + 9;
    if(!strncmp(p, "startpos", 8)) {
        setToFEN(board, standardStart);
        p += 9;
    }
    if(!strncmp(p, "fen",      3)) setToFEN(board, p + 4);
    if(!strncmp(p, "moves",    5)) processMoveStr(board, p + 6);
}
void processMoveStr(Board* board, const char* movstr) {
    const char* token = movstr;
    while(*token && *token != '\n') {
        Piece promo = NOPIECE;    
        u64 fi = (token[0] - 'a') + (token[1] - '1') * 8;
        u64 ti = (token[2] - 'a') + (token[3] - '1') * 8;
        u32 len = 4;
        switch(token[4]) {
            case 'n': promo = WKNIGHT; len++; break;
            case 'b': promo = WBISHOP; len++; break;
            case 'r': promo = WROOK;   len++; break;
            case 'q': promo = WQUEEN;  len++; break;
        }
        MoveList ml;
        ml.len = 0;
        getLegalMoves(board, &ml);
        for(int i=0;i<ml.len;i++) {
            u16 move = ml.moves[i];
            if((getFromInd(move) != fi) || (getToInd(move) != ti)) continue;
            if(isPromo(move) && (getPromoType(move) != promo)) continue;
            makeMove(board, move);
            break;
        }
        token += len;
        while(*token == ' ') token++;
    }
}
void printGoInfo(GoInfo info) {
    printf("winc: %d\n", info.winc);
    printf("binc: %d\n", info.binc);
    printf("wtime: %d\n", info.wtime);
    printf("btime: %d\n", info.btime);
    printf("movestogo: %d\n", info.movestogo);
    printf("depth: %d\n", info.depth);
    printf("nodes: %d\n", info.nodes);
    printf("movetime: %d\n", info.movetime);
    printf("infinite: %d\n", info.infinite);
    printf("perft: %d\n", info.perft);
    printf("wincVal: %ld\n", info.wincVal);
    printf("bincVal: %ld\n", info.bincVal);
    printf("wtimeVal: %ld\n", info.wtimeVal);
    printf("btimeVal: %ld\n", info.btimeVal);
    printf("movestogoVal: %ld\n", info.movestogoVal);
    printf("depthVal: %ld\n", info.depthVal);
    printf("nodesVal: %ld\n", info.nodesVal);
    printf("movetimeVal: %ld\n", info.movetimeVal);
    printf("perftVal: %ld\n", info.perftVal);
}
GoInfo parseGo(const char* str) {
    GoInfo info = {0};
    info.winc = false;
    info.binc = false;
    info.wtime = false;
    info.btime = false;
    info.movestogo = false;
    info.depth = false;
    info.nodes = false;
    info.movetime = false;
    info.infinite = false;
    info.perft = false;
    char line[1024] = {0};
    strncpy(line, str, 1023);
    char* token = strtok(line, " ");
    while(token) {
        if(!strncmp(token, "wtime", 5)) {
            info.wtime = true;
            info.wtimeVal = strtoul(strtok(NULL, " "), NULL, 10);
        }
        if(!strncmp(token, "btime", 5)) {
            info.btime = true;
            info.btimeVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "winc", 4)) {
            info.winc = true;
            info.wincVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "binc", 4)) {
            info.binc = true;
            info.bincVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "movestogo", 9)) {
            info.movestogo = true;
            info.movestogoVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "depth", 5)) {
            info.depth = true;
            info.depthVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "nodes", 5)) {
            info.nodes = true;
            info.nodesVal = strtoul(strtok(NULL, " "), NULL, 10);
        }        
        if(!strncmp(token, "movetime", 8)) {
            info.movetime = true;
            info.movetimeVal = strtoul(strtok(NULL, " "), NULL, 10);
        }
        if(!strncmp(token, "infinite", 8)) {
            info.infinite = true;
        }
        if(!strncmp(token, "perft", 5)) {
            info.perft = true;
            info.perftVal = strtoul(strtok(NULL, " "), NULL, 10);
        }
        token = strtok(NULL, " ");
    }
    return info;
}
void uciSearch(Board* board, GoInfo info) {
    u64 start = getTimeNs();
    u64 budget = UINT64_MAX / 4;
    u16 maxDepth = info.depth ? info.depthVal : 64;
    if(info.wtime | info.btime) {
        //times are all given in ms
        u64 rem = info.btime ? (board->col ? info.btimeVal : info.wtimeVal) * 1000000l : 0;
        u64 inc = info.binc ? (board->col ? info.bincVal  : info.wincVal ) * 1000000l : 0;
        budget = info.movestogo ? rem / (1 + info.movestogoVal) : rem / 20;
        budget += inc / 2;
        if(budget > rem / 2) budget = rem / 2;
        //take off 30ms for network delay
        budget = budget > 30000000 ? budget - 30000000 : 1000;
    }
    if(info.movetime) budget = info.movetimeVal * 1000000l;
    deadline = start + budget;
    MoveList ml;
    ml.len = 0;
    getLegalMoves(board, &ml);
    if(ml.len == 0) {
        printf("bestmove 0000\n");
        fflush(stdout);
        return;
    }
    u16 bestMove = getBestMove(board, maxDepth, budget);
    printf("bestmove ");
    printMoveTerse(bestMove);
    printf("\n");
    fflush(stdout);
}