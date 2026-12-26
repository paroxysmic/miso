#pragma once
#define CONTEMPT 0
#define ENGINE_INF 1000000
#define MATE_LIM (ENGINE_INF - 1000)
#include "atkgen.h"
#include "defs.h"
#include <time.h>
extern bool stopRequested;
extern u64 nodesSearched;
extern u64 deadline;
extern u32 rootPly;
/*
when we insert values of mate into the TT, they're stored in the form of 
inf - ply. this means that when we retrieve at different plies, the TT values
will be incorrect. we then store in absolute ply, and retrieve in M-# form.
*/
inline static i32 getScoreTT(i32 score, u32 ply) {
    if(score >  MATE_LIM) return score + ply;
    if(score < -MATE_LIM) return score - ply;
    return score;
}
inline static i32 putScoreTT(i32 score, u32 ply) {
    if(score >  MATE_LIM) return score - ply;
    if(score < -MATE_LIM) return score + ply;
    return score;
}
i32 valueMove(Board* board, u16 move);
u16 yankBestMove(Board* board, MoveList* ml, u16 start);
i32 quiesce(Board* board, i32 alpha, i32 beta);
i32 search(Board* board, u16 depth,  i32 alpha, i32 beta);
i32 evalPos(Board* board);
u16 getBestMove(Board* board, u16 maxDepth, u64 budget);
u64 getTimeNs();
extern i32 mgBaseVals[6], egBaseVals[6];
extern i32 gamePhaseIncrement[6];
extern i32  mgPawnPSQT[64], mgKnightPSQT[64], mgBishopPSQT[64], 
            mgRookPSQT[64],  mgQueenPSQT[64],   mgKingPSQT[64], 
            egPawnPSQT[64], egKnightPSQT[64], egBishopPSQT[64], 
            egRookPSQT[64],  egQueenPSQT[64],   egKingPSQT[64];
extern i32 *const mgPiecePSQT[6];
extern i32 *const egPiecePSQT[6];