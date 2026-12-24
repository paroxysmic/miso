#pragma once
#include "bitutils.h"
#include <stdlib.h>
/*
a move could also be stored in a u16
initInd [0:6] -> index of square we're leaving
endInd [6:12] -> index of square we're going to
mtype [12:15] -> type of move, everything not directly encoded in pos.
*/
/*  15141312
 0	0	0	0	0	Quiet
 1	0	0	0	1	Double pawn push
 2	0	0	1	0	Kingside castle
 3	0	0	1	1	Queenside castle
 4	0	1	0	0	Capture
 5	0	1	0	1	En-passant capture
 6  0 1 1 0 ERROR_6 (this ain't a type!)
 7  0 1 1 1 ERROR_7 (this ain't a type!)
 8	1	0	0	0	Promotion to knight
 9	1	0	0	1	Promotion to bishop
10	1	0	1	0	Promotion to rook
11	1	0	1	1	Promotion to queen
12	1	1	0	0	Promo-capture to knight
13	1	1	0	1	Promo-capture to bishop
14	1	1	1	0	Promo-capture to rook
15	1	1	1	1	Promo-capture to queen
*/
typedef enum MoveType {
  QUIET, PAWNDOUBLE, KCASTLE, QCASTLE, CAPTURE, ENPASS, 
  PROMO_N = 8, PROMO_B = 9, PROMO_R = 10, PROMO_Q = 11,
  PROMOCAP_N = 12, PROMOCAP_B = 13, PROMOCAP_R = 14, 
  PROMOCAP_Q = 15
} MoveType;
#define newMove(from, to, mtype) (((from) & 0x3f) | (((to) & 0x3f) << 6) | (((mtype) & 15) << 12))
#define getFromInd(move) ((move) & 0x3f)
#define getToInd(move) (((move) >> 6) & 0x3f)
#define getMoveType(move) (((move) >> 12) & 0x0f)
#define isCastle(move) (((move) >> 13) == 1)
#define isCapture(move) ((((move) >> 14) & 1) == 1)
#define isPromo(move) (((move) >> 15) & 1)
#define getPromoType(move) (((move >> 12) & 3))
typedef struct MoveList {
  u16 moves[256];
  u16 len; 
} MoveList;
MoveList* newMoveList();
inline static void pushMove(MoveList* mlist, u16 move) {
    mlist->moves[mlist->len++] = move;
}
u16 popMove(MoveList* mlist);
void printMove(u16 move);
void printMoveTerse(u16 move);
void printMoveList(MoveList* mlist);
void clearMoveList(MoveList* mlist); 
