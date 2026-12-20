#include "engine.h"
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
    int best = start;
    for(int i=start+1;i<ml->len;i++) {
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
    if(depth == 0) return quiesce(board, alpha, beta);
    u64 key = board->hashes[board->ply];
    transpEntry* entry = searchTT + (key & (TT_SIZE - 1));
    if((entry->key == board->hashes[board->ply]) && (entry->depth >= depth)) {
        switch(entry->flag) {
            case TT_EXACT:
                return entry->score;
                break;
            case TT_UPPER:
                if(entry->score <= alpha) return entry->score;
                break;
            case TT_LOWER:
                if(entry->score >= beta) return entry->score;
                break;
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
    for(int i=0;i<ml.len;i++) {
        yankBestMove(board, &ml, i);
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
    entry->move = bestMove;
    entry->score = best;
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
