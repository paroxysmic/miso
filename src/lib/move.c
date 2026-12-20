#include "move.h"
MoveList* newMoveList() { 
    MoveList* mlist = (MoveList*)malloc(sizeof(MoveList));
    for(int i=0;i<256;i++) {
        mlist->moves[i] = 0;
    }
    mlist->len = 0;
    return mlist;
}
void clearMoveList(MoveList* mlist) {
    for(int i=0;i<mlist->len;i++) {
        mlist->moves[i] = 0;
    }
    mlist->len = 0;
} 
inline void pushMove(MoveList* mlist, u16 move) {
    mlist->moves[mlist->len++] = move;
}
void printMove(u16 move) {
    printf("%s %s to %s\n",
    moveNames[getMoveType(move)], squareNames[getFromInd(move)], 
    squareNames[getToInd(move)]);
}
void printMoveTerse(u16 move) {
    printf("%s%s", squareNames[getFromInd(move)], squareNames[getToInd(move)]);
    if(isPromo(move)) printf("%c", "nbrq"[getMoveType(move) & 3]);
}
void printMoveList(MoveList* mlist) {
    printf("length: %d\n", mlist->len);
    for(u32 i=0;i<mlist->len;i++) {
        printMove(mlist->moves[i]);
        printHexU16(mlist->moves[i]);
    }
}