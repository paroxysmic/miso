#pragma once
#include "board.h"
#include "engine.h"
#include <string.h>
#include <time.h>
bool isCommand(const char* query, const char* cmd);
void processPosStr(Board* board, const char* posstr);
void processMoveStr(Board* board, const char* movstr);
typedef struct GoInfo {
    bool wtime, btime, winc, binc;
    bool movestogo, depth, nodes, movetime, infinite;
    bool perft;
    u64 wtimeVal, btimeVal, wincVal, bincVal;
    u64 movestogoVal, depthVal, nodesVal, movetimeVal;
    u64 perftVal;
} GoInfo;
void printGoInfo(GoInfo info);
GoInfo parseGo(const char* line);
void uciSearch(Board* board, GoInfo info);