#pragma once
#include "bitutils.h"
#include "move.h"
#include "transp.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct State {
    u8 castlingRights;
    u8 epTarg;
    //half-move counter
    u8 hmc;
    u8 captured;
} State;
typedef struct Board{
    State states[1024];
    u64 hashes[1024];
    u64 bb[12];
    u64 whites, blacks, empties;
    u64 ally, enemy;
    u32 ply;
    Color col;
} Board;
Board* newBoard();
void freeBoard(Board* board);

void printBoard(Board* board, bool showWhite);
void debugPrint(Board* board);
void printState(State state);

void setToFEN(Board* board, const char* FEN);
void printFEN(Board* board);

void setSquare(Board* board, u8 ind, Piece ptype);
bool isMaterialDraw(Board* board);
bool isTied(Board* board, i32 rootPly);

u64 getZobrist(Board* board);
void printBoardDiff(Board* a, Board* b);
void makeMove(Board* board, u16 move);
void unmakeMove(Board* board, u16 move);
void updOcc(Board* board);
void verifyBoard(Board* board);