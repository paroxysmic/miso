#pragma once
#include "bitutils.h"
#include "board.h"

typedef struct KingInfo{
    u64 pinMasks[64];
    u64 checkers, checkMask;
} KingInfo;

void initInfo(KingInfo* info);
void fillInfo(const Board* board, KingInfo* info);

u64 getKingDanger(const Board* board, Color col);
u64 getCheckers(const Board* board, Color col);
u64 getPinmask(const Board* board, Color enemyCol, u64* pinLines);

u64 getBishopAttacks(u64 posInd, u64 blockers);
u64 getRookAttacks(u64 posInd, u64 blockers);
u64 getQueenAttacks(u64 posInd, u64 blockers);

void getLegalEnpass(Board* board, MoveList* ml);
void getLegalMoves(Board* board, MoveList* moves);

void pushPawnMoves(MoveList* ml, u64 attacks, i8 delta, MoveType mtype, KingInfo* info);
void pushPromos(MoveList* ml, u64 attacks, i8 delta, bool isCapture, KingInfo* info);
