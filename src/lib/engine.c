#include "engine.h"
bool stopRequested;
u64 nodesSearched;
u64 deadline;
u32 rootPly; 
i32 mgBaseVals[6] = {82, 337, 365, 477, 1025, 0};
i32 egBaseVals[6] = {94, 281, 297, 512, 936, 0};
i32 gamePhaseIncrement[6] = {0, 1, 1, 2, 4, 0};
i32 mgPawnPSQT[64] = {
      0,   0,   0,   0,   0,   0,  0,   0,
     98, 134,  61,  95,  68, 126, 34, -11,
     -6,   7,  26,  31,  65,  56, 25, -20,
    -14,  13,   6,  21,  23,  12, 17, -23,
    -27,  -2,  -5,  12,  17,   6, 10, -25,
    -26,  -4,  -4, -10,   3,   3, 33, -12,
    -35,  -1, -20, -23, -15,  24, 38, -22,
      0,   0,   0,   0,   0,   0,  0,   0,
};
i32 egPawnPSQT[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    178, 173, 158, 134, 147, 132, 165, 187,
     94, 100,  85,  67,  56,  53,  82,  84,
     32,  24,  13,   5,  -2,   4,  17,  17,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
      4,   7,  -6,   1,   0,  -5,  -1,  -8,
     13,   8,   8,  10,  13,   0,   2,  -7,
      0,   0,   0,   0,   0,   0,   0,   0,
};
i32 mgKnightPSQT[64] = {
    -167, -89, -34, -49,  61, -97, -15, -107,
     -73, -41,  72,  36,  23,  62,   7,  -17,
     -47,  60,  37,  65,  84, 129,  73,   44,
      -9,  17,  19,  53,  37,  69,  18,   22,
     -13,   4,  16,  13,  28,  19,  21,   -8,
     -23,  -9,  12,  10,  19,  17,  25,  -16,
     -29, -53, -12,  -3,  -1,  18, -14,  -19,
    -105, -21, -58, -33, -17, -28, -19,  -23,
};
i32 egKnightPSQT[64] = {
    -58, -38, -13, -28, -31, -27, -63, -99,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -29, -51, -23, -15, -22, -18, -50, -64,
};
i32 mgBishopPSQT[64] = {
    -29,   4, -82, -37, -25, -42,   7,  -8,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -16,  37,  43,  40,  35,  50,  37,  -2,
     -4,   5,  19,  50,  37,  37,   7,  -2,
     -6,  13,  13,  26,  34,  12,  10,   4,
      0,  15,  15,  15,  14,  27,  18,  10,
      4,  15,  16,   0,   7,  21,  33,   1,
    -33,  -3, -14, -21, -13, -12, -39, -21,
};
i32 egBishopPSQT[64] = {
    -14, -21, -11,  -8, -7,  -9, -17, -24,
     -8,  -4,   7, -12, -3, -13,  -4, -14,
      2,  -8,   0,  -1, -2,   6,   0,   4,
     -3,   9,  12,   9, 14,  10,   3,   2,
     -6,   3,  13,  19,  7,  10,  -3,  -9,
    -12,  -3,   8,  10, 13,   3,  -7, -15,
    -14, -18,  -7,  -1,  4,  -9, -15, -27,
    -23,  -9, -23,  -5, -9, -16,  -5, -17,
};
i32 mgRookPSQT[64] = {
     32,  42,  32,  51, 63,  9,  31,  43,
     27,  32,  58,  62, 80, 67,  26,  44,
     -5,  19,  26,  36, 17, 45,  61,  16,
    -24, -11,   7,  26, 24, 35,  -8, -20,
    -36, -26, -12,  -1,  9, -7,   6, -23,
    -45, -25, -16, -17,  3,  0,  -5, -33,
    -44, -16, -20,  -9, -1, 11,  -6, -71,
    -19, -13,   1,  17, 16,  7, -37, -26,
};
i32 egRookPSQT[64] = {
    13, 10, 18, 15, 12,  12,   8,   5,
    11, 13, 13, 11, -3,   3,   8,   3,
     7,  7,  7,  5,  4,  -3,  -5,  -3,
     4,  3, 13,  1,  2,   1,  -1,   2,
     3,  5,  8,  4, -5,  -6,  -8, -11,
    -4,  0, -5, -1, -7, -12,  -8, -16,
    -6, -6,  0,  2, -9,  -9, -11,  -3,
    -9,  2,  3, -1, -5, -13,   4, -20,
};
i32 mgQueenPSQT[64] = {
    -28,   0,  29,  12,  59,  44,  43,  45,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
     -1, -18,  -9,  10, -15, -25, -31, -50,
};
i32 egQueenPSQT[64] = {
     -9,  22,  22,  27,  27,  19,  10,  20,
    -17,  20,  32,  41,  58,  25,  30,   0,
    -20,   6,   9,  49,  47,  35,  19,   9,
      3,  22,  24,  45,  57,  40,  57,  36,
    -18,  28,  19,  47,  31,  34,  39,  23,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -33, -28, -22, -43,  -5, -32, -20, -41,
};
i32 mgKingPSQT[64] = {
    -65,  23,  16, -15, -56, -34,   2,  13,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
     -9,  24,   2, -16, -20,   6,  22, -22,
    -17, -20, -12, -27, -30, -25, -14, -36,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -14, -14, -22, -46, -44, -30, -15, -27,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -15,  36,  12, -54,   8, -28,  24,  14,
};
i32 egKingPSQT[64] = {
    -74, -35, -18, -18, -11,  15,   4, -17,
    -12,  17,  14,  17,  17,  38,  23,  11,
     10,  17,  23,  15,  20,  45,  44,  13,
     -8,  22,  24,  27,  26,  33,  26,   3,
    -18,  -4,  21,  24,  27,  23,   9, -11,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -53, -34, -21, -11, -28, -14, -24, -43
};
i32 *const mgPiecePSQT[6] = {
    mgPawnPSQT,
    mgKnightPSQT,
    mgBishopPSQT,
    mgRookPSQT,
    mgQueenPSQT,
    mgKingPSQT
};
i32 *const egPiecePSQT[6] = {
    egPawnPSQT,
    egKnightPSQT,
    egBishopPSQT,
    egRookPSQT,
    egQueenPSQT,
    egKingPSQT
};

u64 getTimeNs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_nsec + ts.tv_sec * 1000000000l;
}
i32 valueMove(Board* board, u16 move) {
    i32 val = 0;
    i32 pvals[] = {100, 320, 330, 500, 900, 0};
    if(getMoveType(move) == ENPASS) return 900;
    if(isCapture(move)) {
        Piece ptype = NOPIECE, ctype = NOPIECE;
        u64 from = 1ul << getFromInd(move);
        u64 to = 1ul << getToInd(move);
        for(int i=0;i<6;i++) {
            u8 indShift = board->col ? 6 : 0;
            if(board->bb[i + indShift] & from) ptype = i;
            if(board->bb[i + 6 - indShift] & to) ctype = i;
        }
        val += 10 * pvals[ctype] - pvals[ptype];
    }
    if(isPromo(move)) {
        val += pvals[getPromoType(move) + 1];
    }
    return val;
}
u16 yankBestMove(Board* board, MoveList* ml, u16 start) {
    u16 best = start;
    for(u16 i=start+1;i<ml->len;i++) {
        if(valueMove(board, ml->moves[i]) > 
            valueMove(board, ml->moves[best])) {
            best = i;
        }
    }
    u16 tmp = ml->moves[start];
    ml->moves[start] = ml->moves[best];
    ml->moves[best] = tmp;
    return ml->moves[start];
}
i32 quiesce(Board* board, i32 alpha, i32 beta) {
    nodesSearched++;
    stopRequested = !(nodesSearched & 0xfff) && (getTimeNs() >= deadline);
    if(stopRequested) return 0;
    MoveList ml, tml;
    tml.len = 0;
    ml.len = 0;
    getLegalMoves(board, &tml);
    if(getCheckers(board, board->col)) {
        if(tml.len == 0) return -ENGINE_INF + board->ply;
        for(int i=0;i<tml.len;i++) {
            pushMove(&ml, tml.moves[i]);
        }
    }
    else {
        i32 val = evalPos(board);
        if(val >= beta) return beta;
        if(val > alpha) alpha = val;
        if(tml.len == 0) return 0;
        for(int i=0;i<tml.len;i++) {
            if(isCapture(tml.moves[i]) || isPromo(tml.moves[i])) pushMove(&ml, tml.moves[i]);
        }
    }
    for(int i=0;i<ml.len;i++) {
        yankBestMove(board, &ml, i);
        u32 move = ml.moves[i];
        makeMove(board, move);
        i32 score = -quiesce(board, -beta, -alpha);
        unmakeMove(board, move);
        if(stopRequested) return 0;
        if(score >= beta) return beta;
        alpha = max(alpha, score);
    }
    return alpha;
}  
i32 search(Board* board, u16 depth, i32 alpha, i32 beta) {
    nodesSearched++;
    stopRequested = !(nodesSearched & 0xfff) && (getTimeNs() >= deadline);
    if(stopRequested) return 0;
    if(isTied(board, rootPly)) return ((board->ply - rootPly) & 1) ? CONTEMPT : -CONTEMPT;   
    if(depth == 0) return quiesce(board, alpha, beta);
    u64 key = board->hashes[board->ply];
    transpEntry* entry = searchTT + (key & (TT_SIZE - 1));
    i32 eScore = getScoreTT(entry->score, board->ply);
    if((entry->key == board->hashes[board->ply]) && (entry->depth >= depth)) {
        switch(entry->flag) {
            case TT_EXACT:                           return eScore;
            case TT_UPPER: if(eScore <= alpha) return eScore; break;
            case TT_LOWER: if(eScore >=  beta) return eScore; break;
        }
    }
    i32 originalAlpha = alpha;
    MoveList ml;
    ml.len = 0;
    getLegalMoves(board, &ml);
    if(ml.len == 0) {
        if(getCheckers(board, board->col)) return -ENGINE_INF + board->ply;
        return 0;
    }
    i32 best = -ENGINE_INF;
    u16 bestMove = ml.moves[0];
    bool foundTTMove = false;
    if(entry->key == key) {
        u16 ttMove = entry->move;
        for(int i=0;i<ml.len;i++) {
            if(ml.moves[i] == ttMove) {
                ml.moves[i] = ml.moves[0];
                ml.moves[0] = ttMove;
                foundTTMove = true;
                break;
            }
        }
    }
    for(u32 i=0;i<ml.len;i++) {
        if(i >= (u32)foundTTMove) yankBestMove(board, &ml, i);
        u16 move = ml.moves[i];
        makeMove(board, move);
        i32 score = -search(board, depth - 1, -beta, -alpha);
        unmakeMove(board, move);
        if(stopRequested) return 0;
        if(score > best) {
            best = score;
            bestMove = move;
        }
        alpha = max(alpha, score);
        if(alpha >= beta) break;
    }
    u8 flag = TT_EXACT;
    if(best <= originalAlpha) flag = TT_UPPER;
    if(best >= beta) flag = TT_LOWER;
    entry->depth = depth;
    entry->flag = flag;
    if(flag != TT_UPPER) entry->move = bestMove;
    else if(entry->key != key) entry->move = 0;
    entry->score = putScoreTT(best, board->ply);
    entry->key = key;
    return best;
}
i32 evalPos(Board* board) {
    i32 mgPosVal = 0;
    i32 egPosVal = 0;
    i32 gamePhase = 0;
    for(int i=0;i<6;i++) {
        u64 cwbb = board->bb[i];
        u64 cbbb = board->bb[i + 6];
        i64 wpNum = getBitCount(cwbb);
        i64 bpNum = getBitCount(cbbb);
        gamePhase += (wpNum + bpNum) * gamePhaseIncrement[i];
        mgPosVal += (wpNum - bpNum) * mgBaseVals[i];
        egPosVal += (wpNum - bpNum) * egBaseVals[i];
        for(int j=0;j<wpNum;j++) {
            u64 cind = popLSBInd(&cwbb);
            mgPosVal += mgPiecePSQT[i][cind];
            egPosVal += egPiecePSQT[i][cind];
        }
        for(int j=0;j<bpNum;j++) {
            u64 cind = popLSBInd(&cbbb);
            mgPosVal -= mgPiecePSQT[i][cind ^ 56];
            egPosVal -= egPiecePSQT[i][cind ^ 56];
        }
    }
    i32 posVal = (mgPosVal * gamePhase + egPosVal * (24 - gamePhase)) / 24;
    return (board->col) ? -posVal : posVal;
}
u16 getBestMove(Board* board, u16 maxDepth, u64 budget) { 
    MoveList ml;
    ml.len = 0;
    getLegalMoves(board, &ml);
    if(ml.len == 0) return 0;

    u16 bestMove = ml.moves[0];
    u64 start = getTimeNs();
    deadline = start + budget;
    stopRequested = false;
    nodesSearched = 0;
    rootPly = board->ply;
    for(u16 i=0;i<maxDepth;i++) {
        i32 alpha = -ENGINE_INF;
        i32 currBest = -ENGINE_INF;
        u16 currMove = ml.moves[0];
        for(u16 j=0;j<ml.len;j++) {
            if(i > 0 || i == 0) yankBestMove(board, &ml, j);
            u16 move = ml.moves[j];
            makeMove(board, move);
            i32 score = -search(board, i, -ENGINE_INF, -alpha);
            unmakeMove(board, move);
            if(stopRequested) break;
            if(score > currBest) {
                currBest = score;
                currMove = move;
            }
            alpha = max(alpha, score);
        }
        if(stopRequested) break;
        bestMove = currMove;
        for(u16 mi=0;mi<ml.len;mi++) {
            if(ml.moves[mi] == bestMove) {
                ml.moves[mi] = ml.moves[0];
                ml.moves[0] = bestMove;
                break;
            }
        }
        u64 ctime = getTimeNs() - start;
        printf("info depth %d score cp %d nodes %lu time %lu\n",
            i, currBest, nodesSearched, ctime / 1000000);
        fflush(stdout);
        //we've eaten up half our time, probs not gonna finish next iter
        if(ctime > (budget / 2)) break;
    }
    return bestMove; 
}
