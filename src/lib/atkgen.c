#include "atkgen.h"
//delta is from - to
void pushPawnMoves(MoveList* ml, u64 attacks, i8 delta, MoveType mtype, KingInfo* info) {
    while(attacks) {
        u64 dest = popLSBInd(&attacks);
        u64 source = dest + delta;
        if ((info->pinMasks[source] == ~0ul) || (1ul << dest & info->pinMasks[source])) {
            pushMove(ml, newMove(source, dest, mtype));
        }
    }
}
void pushPromos(MoveList* ml, u64 attacks, i8 delta, bool isCapture, KingInfo* info) {
    while(attacks) {
        u64 dest = popLSBInd(&attacks);
        u64 source = dest + delta;
        if ((info->pinMasks[source] == ~0ul) || (1ul << dest & info->pinMasks[source])) {
            pushMove(ml, newMove(source, dest,  8 + (isCapture << 2)));
            pushMove(ml, newMove(source, dest,  9 + (isCapture << 2)));
            pushMove(ml, newMove(source, dest, 10 + (isCapture << 2)));
            pushMove(ml, newMove(source, dest, 11 + (isCapture << 2)));
        }
    }
}
void getLegalEnpass(Board* board, MoveList* ml) {
    MoveList testml;
    testml.len = 0;
    u8 epTarg = board->states[board->ply].epTarg;
    if(epTarg != 64) {
        if(board->col) {
            //left
            if((board->bb[BPAWN] & (1ul << (epTarg + 7))) && ((epTarg & 7) != 0)) {
                pushMove(&testml, newMove(epTarg + 7, epTarg, ENPASS));
            }
            if((board->bb[BPAWN] & (1ul << (epTarg + 9))) && ((epTarg & 7) != 7)) {
                pushMove(&testml, newMove(epTarg + 9, epTarg, ENPASS));
            }
        } 
        else {
            if((board->bb[WPAWN] & (1ul << (epTarg - 7))) && ((epTarg & 7) != 7)) {
                pushMove(&testml, newMove(epTarg - 7, epTarg, ENPASS));
            }
            if((board->bb[WPAWN] & (1ul << (epTarg - 9))) && ((epTarg & 7) != 0)) {
                pushMove(&testml, newMove(epTarg - 9, epTarg, ENPASS));
            }
        }
    }
    for(int i=0;i<testml.len;i++) {
        u16 move = testml.moves[i];
        makeMove(board, move);
        if(!getCheckers(board, 1 - board->col)) pushMove(ml, move);
        unmakeMove(board, move);
    }
}
void getLegalMoves(Board* board, MoveList* ml) {
    KingInfo info;
    initInfo(&info);
    fillInfo(board, &info);
    Color col = board->col;
    u64 singles, doubles, leftCaps, rightCaps, promoRank;
    i8  singleDelta, doubleDelta, leftDelta, rightDelta;
    u64 pawns, knights, bishops, rooks, queens, kpos;
    if(col) {
        pawns = board->bb[BPAWN];
        knights = board->bb[BKNIGHT];
        bishops = board->bb[BBISHOP];
        rooks = board->bb[BROOK];
        queens = board->bb[BQUEEN];
        kpos = board->bb[BKING];
        singles = (pawns >> 8) & board->empties;
        doubles = (singles >> 8) & board->empties & RANK_5;
        promoRank = RANK_1;
        leftCaps = (pawns >> 9) & board->enemy & ~FILE_H;
        rightCaps = (pawns >> 7) & board->enemy & ~FILE_A;
        singleDelta = 8;
        doubleDelta = 16;
        leftDelta = 9;
        rightDelta = 7;
    }
    else {
        pawns = board->bb[WPAWN];
        knights = board->bb[WKNIGHT];
        bishops = board->bb[WBISHOP];
        rooks = board->bb[WROOK];
        queens = board->bb[WQUEEN];
        kpos = board->bb[WKING];
        singles = (pawns << 8) & board->empties;
        doubles = (singles << 8) & board->empties & RANK_4;
        promoRank = RANK_8;
        leftCaps = (pawns << 7) & board->enemy & ~FILE_H;
        rightCaps = (pawns << 9) & board->enemy & ~FILE_A;
        singleDelta = -8;
        doubleDelta = -16;
        leftDelta = -7;
        rightDelta = -9;
    }
    u64 danger = getKingDanger(board, col);
    u64 kind = getLSBInd(kpos);
    singles &= info.checkMask;
    doubles &= info.checkMask;
    leftCaps &= info.checkMask;
    rightCaps &= info.checkMask;
    pushPawnMoves(ml, singles & ~promoRank, singleDelta, QUIET, &info);
    pushPawnMoves(ml, doubles, doubleDelta, PAWNDOUBLE, &info);
    pushPawnMoves(ml, leftCaps & ~promoRank, leftDelta, CAPTURE, &info);
    pushPawnMoves(ml, rightCaps & ~promoRank, rightDelta, CAPTURE, &info);
    pushPromos(ml, singles & promoRank, singleDelta, false, &info);
    pushPromos(ml, leftCaps & promoRank, leftDelta, true, &info);
    pushPromos(ml, rightCaps & promoRank, rightDelta, true, &info);
    u8 cRights = board->states[board->ply].castlingRights;
    getLegalEnpass(board, ml);
    if(board->col) {
        if(cRights & BQCASTLE) {
            if((board->empties & (0x0eul << 56)) == (0x0eul << 56)) {
                if(!(danger & (0x1cul << 56))) {
                    pushMove(ml, newMove(E8, C8, QCASTLE));
                }
            }
        }
        if(cRights & BKCASTLE) {
            if((board->empties & (0x60ul << 56)) == (0x60ul << 56)) {
                if(!(danger & (0x70ul << 56))) {
                    pushMove(ml, newMove(E8, G8, KCASTLE));
                }
            }
        }
    }
    else {
        if(cRights & WQCASTLE) {
            if((board->empties & (0x0eul)) == 0x0eul) {
                if(!(danger & (0x1cul))) {
                    pushMove(ml, newMove(E1, C1, QCASTLE));
                }
            }
        }
        if(cRights & WKCASTLE) {
            if((board->empties & (0x60ul)) == 0x60ul) {
                if(!(danger & (0x70ul))) {
                    pushMove(ml, newMove(E1, G1, KCASTLE));
                }
            }
        }
    }
    u64 attacks = KING_ATTACKS[kind] & ~danger & ~board->ally;
    while(attacks) {
        u64 cind = popLSBInd(&attacks);
        u16 mtype = (board->enemy >> cind) & 1 ? CAPTURE : QUIET;
        pushMove(ml, newMove(kind, cind, mtype));
    }
    while(knights) {
        u64 from = popLSBInd(&knights);
        attacks = KNIGHT_ATTACKS[from] & ~board->ally;
        attacks &= info.pinMasks[from] & info.checkMask;
        while(attacks) {
            u64 to = popLSBInd(&attacks);
            u16 mtype = board->enemy & (1ul << to) ? CAPTURE : QUIET; 
            pushMove(ml, newMove(from, to, mtype));
        }
    }
    while(bishops) {
        u64 cpind = popLSBInd(&bishops);
        attacks = getBishopAttacks(cpind, ~(board->empties | 1ul << cpind)) & ~board->ally;
        attacks &= info.pinMasks[cpind] & info.checkMask;
        while(attacks) {
            u64 cind = popLSBInd(&attacks);
            u16 mtype = board->enemy & (1ul << cind) ? CAPTURE : QUIET;
            pushMove(ml, newMove(cpind, cind, mtype));
        }
    }
    while(rooks) {
        u64 cpind = popLSBInd(&rooks);
        attacks = getRookAttacks(cpind, ~(board->empties | 1ul << cpind)) & ~board->ally;
        attacks &= info.pinMasks[cpind] & info.checkMask;
        while(attacks) {
            u64 cind = popLSBInd(&attacks);
            u16 mtype = board->enemy & (1ul << cind) ? CAPTURE : QUIET;
            pushMove(ml, newMove(cpind, cind, mtype));
        }
    }
    while(queens) {
        u64 cpind = popLSBInd(&queens);
        attacks = getQueenAttacks(cpind, ~(board->empties | 1ul << cpind)) & ~board->ally;
        attacks &= info.pinMasks[cpind] & info.checkMask;
        while(attacks) {
            u64 cind = popLSBInd(&attacks);
            u16 mtype = board->enemy & (1ul << cind) ? CAPTURE : QUIET;
            pushMove(ml, newMove(cpind, cind, mtype));
        }
    }
}
void initInfo(KingInfo* info) {
    info->checkers = 0ul;
    info->checkMask = ~0ul;
    for(int i=0;i<64;i++) {
        info->pinMasks[i] = 0;
    }
}
void fillInfo(const Board* board, KingInfo* info) {
    memset(info->pinMasks, 0xff, 8 * 64);
    u64 kpos = board->bb[board->col ? BKING : WKING];
    u64 kind = getLSBInd(kpos);
    info->checkers = getCheckers(board, board->col);
    switch (getBitCount(info->checkers)) {
        case 0: 
            info->checkMask = ~0ul;
            break;
        case 1:
            info->checkMask = BETWEEN[getLSBInd(info->checkers)][kind] | info->checkers;
            break;
        default:
            info->checkMask = 0;
            break;
    }
    u64 queens = board->bb[board->col ? WQUEEN : BQUEEN];
    for(int i=0;i<4;i++) {
        u8 ptype = (i & 1 ? WBISHOP : WROOK) + (board->col ? 0 : 6);
        u64 pq = board->bb[ptype] | queens;
        u64 upRay = RAYS[i * 64 + kind] & ~kpos;
        u64 hitPieces = upRay & ~board->empties;
        if(getBitCount(hitPieces) >= 2) {
            u64 firstHit = popLSB(&hitPieces);
            u64 firstInd = getLSBInd(firstHit);
            if(firstHit & board->ally) {
                u64 secondHit = popLSB(&hitPieces);
                if(secondHit & pq) {
                    info->pinMasks[firstInd] = BETWEEN[kind][getLSBInd(secondHit)] | secondHit;
                }
            }
        }
        u64 downRay = RAYS[(i + 4) * 64 + kind] & ~kpos;
        hitPieces = downRay & ~board->empties;
        if(getBitCount(hitPieces) >= 2) {
            u64 firstHit = popMSB(&hitPieces);
            u64 firstInd = getLSBInd(firstHit);
            if(firstHit & board->ally) {
                u64 secondHit = popMSB(&hitPieces);
                if(secondHit & pq) {
                    info->pinMasks[firstInd] = BETWEEN[kind][getLSBInd(secondHit)] | secondHit;
                }
            }
        }
    }
}
//get what squares [COLOR] king can't move to
u64 getKingDanger(const Board* board, Color col) {
    u64 attacks = 0;
    u8 indShift = col ? 0 : 6;
    u64 kpos = board->bb[col ? BKING : WKING];
    if(col) {
        attacks |= (board->bb[WPAWN] << 7) & ~FILE_H;
        attacks |= (board->bb[WPAWN] << 9) & ~FILE_A;
    }
    else {
        attacks |= (board->bb[BPAWN] >> 9) & ~FILE_H;
        attacks |= (board->bb[BPAWN] >> 7) & ~FILE_A;
    }
    u64 knights = board->bb[WKNIGHT + indShift];
    while(knights) {
        u64 cind = popLSBInd(&knights);
        attacks |= KNIGHT_ATTACKS[cind];
    }
    u64 bishops = board->bb[WBISHOP + indShift];
    while(bishops) {
        u64 cind = popLSBInd(&bishops);
        u64 csq = 1ul << cind;
        attacks |= getBishopAttacks(cind, ~(board->empties | csq | kpos)) & ~csq;
    }
    u64 rooks = board->bb[WROOK + indShift];
    while(rooks) {
        u64 cind = popLSBInd(&rooks);
        u64 csq = 1ul << cind;
        attacks |= getRookAttacks(cind, ~(board->empties | csq | kpos)) & ~csq;
    }
    u64 queens = board->bb[WQUEEN + indShift];
    while(queens) {
        u64 cind = popLSBInd(&queens);
        u64 csq = 1ul << cind;
        attacks |= getQueenAttacks(cind, ~(board->empties | csq | kpos)) & ~csq;
    }
    attacks |= KING_ATTACKS[getLSBInd(board->bb[WKING + indShift])];
    return attacks;
}
//get what pieces attack the [COLOR] king
u64 getCheckers(const Board* board, Color col) {
    u64 pawns = board->bb[col ? WPAWN : BPAWN];
    u64 knights = board->bb[col ? WKNIGHT : BKNIGHT];
    u64 bishq = board->bb[col ? WBISHOP : BBISHOP] | board->bb[col ? WQUEEN : BQUEEN];
    u64 rookq = board->bb[col ? WROOK : BROOK] | board->bb[col ? WQUEEN : BQUEEN];
    u64 kind = getLSBInd(board->bb[col ? BKING : WKING]);
    u64 kpos = 1ul << kind;
    u64 checkers = 0;
    if(col) {
        checkers |= BPAWN_ATTACKS[kind] & pawns;
        checkers |= KING_ATTACKS[kind] & board->bb[WKING];
    }
    else {
        checkers |= WPAWN_ATTACKS[kind] & pawns;
        checkers |= KING_ATTACKS[kind] & board->bb[BKING];
    }
    checkers |= KNIGHT_ATTACKS[kind] & knights;
    checkers |= getBishopAttacks(kind, ~(board->empties | kpos)) & bishq;
    checkers |= getRookAttacks(kind, ~(board->empties | kpos)) & rookq;
    return checkers;
}

u64 getBishopAttacks(u64 posInd, u64 blockers) {
    u64 atks = 0;
    u64 rayOut, rayHits;
    rayOut = RAYS[64  + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[320 + getLSBInd(rayHits)] : rayOut;
    rayOut = RAYS[192 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[448 + getLSBInd(rayHits)] : rayOut;
    rayOut = RAYS[320 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[64  + getMSBInd(rayHits)] : rayOut;
    rayOut = RAYS[448 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[192 + getMSBInd(rayHits)] : rayOut;
    return atks;
}
u64 getRookAttacks(u64 posInd, u64 blockers) {
    u64 atks = 0;
    u64 rayOut, rayHits;
    rayOut = RAYS[      posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[256 + getLSBInd(rayHits)] : rayOut;
    rayOut = RAYS[128 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[384 + getLSBInd(rayHits)] : rayOut;
    rayOut = RAYS[256 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[      getMSBInd(rayHits)] : rayOut;
    rayOut = RAYS[384 + posInd];
    rayHits = rayOut & blockers;
    atks |= rayHits ? rayOut & RAYS[128 + getMSBInd(rayHits)] : rayOut;
    return atks;
}
u64 getQueenAttacks(u64 pos, u64 blockers) {
    return getBishopAttacks(pos, blockers) | getRookAttacks(pos, blockers);
}

