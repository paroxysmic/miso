#include "board.h"
//creates a new empty board
Board* newBoard() {
    Board* board = calloc(1, sizeof(*board));
    for(int i=0;i<1024;i++) {
        board->states[i] = (State){15, 64, 0, NOPIECE};
        board->hashes[i] = 0;
    }
    for(int i=0;i<12;i++) {
        board->bb[i] = 0ul;
    }
    board->ally = 0ul;
    board->enemy = 0ul;
    board->whites = 0ul;
    board->blacks = 0ul;
    board->empties = ~0ul;
    board->ply = 0;
    return board;
}
void printState(State state) {
    printf("enPassTarg: %s\ncastlingRights: %s\nhalfmoveclock: %d\ncaptured: %d\n",
    squareNames[state.epTarg], castlingNames[state.castlingRights], state.hmc, state.captured);
}

//frees a board
void freeBoard(Board* board) {
    if(board) free(board);
}
//nicely prints board to console
void printBoard(Board* board, bool showWhite) {
    const char* pieces[] = {"󰡙","󰡘","󰡜","󰡛","󰡚","󰡗"," "};
    for(int i=0;i<8;i++) {
        for(int row=0;row<3;row++) {
            printf(" %c ", row == 1 ? '1' + (showWhite ? 7 - i : i) : ' ');
            for(int j=0;j<8;j++) {
                u8 sq = showWhite ? 56 + j - i * 8 : 7 - j + i * 8;
                Piece pc = NOPIECE;
                for(int a=0;a<12;a++) {
                    if(board->bb[a] & (1ul << (sq))) pc = a;
                }
                u32 bgcol = ((j + i) & 1) ? 0x769656 : 0xbaca44;
                const char* p = pieces[6];
                u32 fgcol = 0xff0000;
                if(row == 1) {
                    p = pc == NOPIECE ? " " : pieces[pc % 6];
                    fgcol = pc < 6 ? 0xffffff : 0x000000;
                    printf("\x1b[38;2;%d;%d;%dm", (fgcol >> 16), (fgcol >> 8) & 0xff, (fgcol & 0xff));
                }
                if(board->states[board->ply].epTarg == sq) {
                    bgcol = ((j + i) & 1) ? 0x965656 : 0xca4444;
                }
                printf("\x1b[48;2;%d;%d;%dm   %s   ", (bgcol >> 16), (bgcol >> 8) & 0xff, (bgcol & 0xff), p);
            }
            printf("\x1b[0m\n");
        }
    }
    printf("%s", 
    showWhite ? "\n      a      b      c      d      e      f      g      h\n" :
                "\n      h      g      f      e      d      c      b      a\n");
    printf("\n");
}
void debugPrint(Board* board) {
    for(int i=0;i<12;i++) {
        printf("board->bb[%s]\n", pieceNames[i]);
        printBinU64(board->bb[i]);
    }
}
void setSquare(Board* board, u8 ind, Piece ptype) {
    if(ptype != NOPIECE) {
        board->bb[ptype] |= 1ul << ind;
    }
    updOcc(board);
}

bool isObviousMaterialDraw(Board* board) {
    bool wLoneKing = getBitCount(board->whites) == 1;
    bool bLoneKing = getBitCount(board->blacks) == 1;
    u64 bnCount = getBitCount(board->bb[BKNIGHT]); 
    u64 bbCount = getBitCount(board->bb[BBISHOP]); 
    u64 wnCount = getBitCount(board->bb[WKNIGHT]); 
    u64 wbCount = getBitCount(board->bb[WBISHOP]); 
    u64 wMinors = wnCount + wbCount;
    u64 bMinors = bnCount + bbCount;
    if(wLoneKing && bLoneKing) return true;
    if(wLoneKing && bMinors == 1) return true;
    if(bLoneKing && wMinors == 1) return true;
    if(bbCount == 1 && wbCount == 1) 
        return (getLSBInd(board->bb[BBISHOP]) & 1) == (getLSBInd(board->bb[WBISHOP]) & 1);
    return false;
}

bool isHeuristicMaterialDraw(Board* board) {
    bool wLoneKing = getBitCount(board->whites) == 1;
    bool bLoneKing = getBitCount(board->blacks) == 1;
    u64 bnCount = getBitCount(board->bb[BKNIGHT]); 
    u64 bbCount = getBitCount(board->bb[BBISHOP]); 
    u64 wnCount = getBitCount(board->bb[WKNIGHT]); 
    u64 wbCount = getBitCount(board->bb[WBISHOP]); 
    u64 bWeaks = bnCount + bbCount;
    u64 wWeaks = wnCount + wbCount;
    if(getBitCount(board->bb[BROOK] | board->bb[BQUEEN] | board->bb[WROOK] | board->bb[WQUEEN]))
        return false;
    if((wLoneKing && bnCount == 2) || (bLoneKing && wnCount == 2)) return true;
    if(bWeaks == 1 && wWeaks == 1) return true;
    if((bWeaks == 1 && wnCount == 2) || (wWeaks == 1 && bnCount == 2)) return true;
    if((bbCount == 1 && wbCount == 2) || (bbCount == 2 && wbCount == 1)) return true;
    bool bBishopPair = (board->bb[BBISHOP] & ODDS) && (board->bb[BBISHOP] & EVENS);
    bool wBishopPair = (board->bb[WBISHOP] & ODDS) && (board->bb[WBISHOP] & EVENS);
    if((bWeaks == 1 && wWeaks == 2) || (bWeaks == 2 && wWeaks == 1)) {
        return !(bBishopPair ^ wBishopPair);
    }
    return false;
}
bool isTied(Board* board, i32 rootPly) {
    //material draw
    u64 strongs = board->bb[WPAWN] | board->bb[WROOK] | board->bb[WQUEEN] |
                  board->bb[BPAWN] | board->bb[BROOK] | board->bb[BQUEEN];
    if(!strongs && (isObviousMaterialDraw(board) || isHeuristicMaterialDraw(board))) 
        return true;
    //50 move draw
    u8 hmc = board->states[board->ply].hmc;
    if(hmc >= 100) return true;
    //threefold repetition
    i32 ply = board->ply;
    i32 lim = ply - hmc;
    if(lim < 0) lim = 0;
    u32 reps = 0;    
    u64 currHash = board->hashes[ply];
    for(i32 i=ply - 2;i>=lim;i-=2) {
        if(board->hashes[i] == currHash) {
            //pointless to keep searching down a line we COULD'VE gotten earlier
            if(i >= rootPly) return true;
            if(++reps == 2) return true;
        }
    }
    return false;
}



void setToFEN(Board* board, const char* line) {
    /*
    a FEN has six fields, each separated by a space.
    there are to be no spaces other than to separate these fields.
    -piece placement data. 
        -each rank's representation, counting down from 
        seven, is separated by a forward slash('/').
        -each piece is denoted by the first letter of its 
        name, other than the knight which is denoted by n.
        -lowercase letters are white pieces.
        -uppercase letters are black pieces.
        -blank squares are denoted by a number. the number
        corresponds to how many consecutive blank squares.
        -for example, the first rank of a standard start
        would be represented by "rnbqkbnr".
    -active color.
        -the ply does not necessarily determine the 
        side to play, so we use this field.
        -if the side to play is white, this field is 
        'w'. otherwise, this field is 'b'.
    -castling rights.
        -castling rights just denote if a side
        is allowed to castle, ignoring the position.
        -if neither side has any castling rights, this
        field is '-'.
        -white queenside is 'Q', and in similar fashion
        each castling right corresponds to the piece. 
        -the standard doesn't explicitly specify an order, 
        but a good convention is "KQkq".
    -en passant target square.
        -the en passant target square is the square on
        which a pawn could move to perform en passant.
        -if there's no en passant target, this field
        is then '-'.
        -otherwise, this field is the name of the square, 
        in algebraic notation. for example, "a5", or, "b7".
`   -halfmove count.
        -this is the move count for the fifty-move rule,
        which resets on pawn move or capture.
    -fullmove count.
        -this is the monotonic move count.
        -it's indexed by 1. or 0 depending on the moon's phase.
    */
    for(int i=0;i<12;i++) {
        board->bb[i] = 0ul;
    }
    board->ply = 0;
    char FEN[256];
    strncpy(FEN, line, 255);
    char* section = strtok(FEN, " ");
    char* sections[6];
    int len = strlen(section);
    sections[0] = malloc(len + 1);
    strcpy(sections[0], section);
    for(int i=1;i<6;i++) {
        section = strtok(NULL, " ");
        len = strlen(section);
        sections[i] = malloc(len + 1);
        strcpy(sections[i], section);
    }
    char* token = strtok(sections[0], "/");
    int file = 7;
    while(token) {
        int cind = 0;
        int tokenlen = strlen(token);
        for(int i=0;i<tokenlen;i++) {
            char cc = token[i];
            if(isalpha(cc)) {
                for(int i=0;i<12;i++) {
                    if(cc == "PNBRQKpnbrqk"[i]) {
                        int ind = 8 * file + cind;
                        board->bb[i] |= 1ul << ind;
                        cind++;
                        break;
                    }
                }
            }
            if(isdigit(cc)) {
                cind += cc - '0';
            }
        }
        token = strtok(NULL, "/");
        file--;
    }
    //skip the white/black side choice
    board->col = (sections[1][0] == 'w') ? WHITE : BLACK;
    section = strtok(NULL, " ");
    u32 castle = 0;
    if(sections[2][0] == '-') {
        castle = 0;
    }
    else {
        int index = 0;
        while(sections[2][index]) {
            switch(sections[2][index]) {
                case 'k':
                    castle += BKCASTLE;
                    break;
                case 'q':
                    castle += BQCASTLE;
                    break;
                case 'K':
                    castle += WKCASTLE;
                    break;
                case 'Q':
                    castle += WQCASTLE;
                    break;
            }
            index++;
        }
    }
    u32 eptInd = 64;
    if(sections[3][0] != '-') {
        eptInd = (sections[3][0] - 'a') + (sections[3][1] - '1') * 8;
    }
    u64 hmc = strtol(sections[4], NULL, 10);
    u64 ply = strtol(sections[5], NULL, 10);
    updOcc(board);
    //FEN indexes ply starting at 1, but sometimes indexes from zero ig???
    if(ply == 0) ply = 1;
    board->ply = ply - 1;
    board->states[board->ply] = (State){castle, eptInd, hmc, NOPIECE};
    board->hashes[board->ply] = getZobrist(board);
    verifyBoard(board);
    for(int i=0;i<6;i++)
        free(sections[i]);
}
void printFEN(Board* board) {
    for(int i=7;i>=0;i--) {
        int rt = 0;
        for(int j=0;j<8;j++) {
            int ind = j + i * 8;
            u64 sq = 1ul << ind;
            if(board->empties & sq) {
                rt++;
                if(j == 7) printf("%d", rt);
            }
            else {
                if(rt) printf("%d", rt);
                rt = 0;
                for(int k=0;k<12;k++) {
                    if(board->bb[k] & sq) printf("%c", "PNBRQKpnbrqk"[k]);
                }
            }
        }
        if(i) printf("/");
    }
    printf(" %c ", (board->col) ? 'b' : 'w');
    u8 cRights = board->states[board->ply].castlingRights;
    if(cRights & WKCASTLE) printf("K");
    if(cRights & WQCASTLE) printf("Q");
    if(cRights & BKCASTLE) printf("k");
    if(cRights & BQCASTLE) printf("q");
    if(!cRights) printf("-");
    if(board->states[board->ply].epTarg != 64) {
        u8 ept = board->states[board->ply].epTarg;
        printf(" %c%c", 'a' + (ept & 7), '1' + (ept >> 3));
    }
    else {
        printf(" -");
    }
    printf(" %d %d", board->states[board->ply].hmc, board->ply + 1);
    printf("\n");
}
//TODO
bool hasSufficientMaterial(Board* board) {
    if(board->bb[WPAWN] | board->bb[WROOK] | board->bb[WQUEEN] | 
       board->bb[BPAWN] | board->bb[BROOK] | board->bb[BQUEEN]) {
        return true;
    }
    return false;
}
u64 getZobrist(Board* board) {
    u64 hash = 0;
    for(int i=0;i<12;i++) {
        u64 currboard = board->bb[i];
        while(currboard) {
            u64 cind = popLSBInd(&currboard);
            hash ^= pieceHashes[i * 64 + cind];
        }
    }
    State cstate = board->states[board->ply];
    hash ^= board->col ? blackHash : whiteHash;
    if(cstate.epTarg != 64) {
        u8 epTarg = cstate.epTarg;
        hash ^= enPassHashes[(epTarg & 7) + (epTarg > 32 ? 8 : 0)];
    }
    for(int i=0;i<4;i++) {
        hash ^= cstate.castlingRights & (1 << i) ? castlingHashes[i] : 0;
    }
    return hash;
}
void printBoardDiff(Board* a, Board* b) {
    if(a->ply != b->ply) {
        printf("a->ply: %u b->ply: %u\n", a->ply, b->ply);
    }
    if(a->whites != b->whites) {
        printf("a->whites\n");
        printBinU64(a->whites);
        printf("diff\n");
        printBinU64(a->whites ^ b->whites);
    }
    if(a->blacks != b->blacks) {
        printf("a->blacks\n");
        printBinU64(a->blacks);
        printf("diff\n");
        printBinU64(a->blacks ^ b->blacks);
    }    
    if(a->empties != b->empties) {
        printf("a->empties\n");
        printBinU64(a->empties);
        printf("diff\n");
        printBinU64(a->empties ^ b->empties);
    }
    for(int i=0;i<12;i++) {
        if(a->bb[i] != b->bb[i]) {
            printf("a->bb[%s]\n", pieceNames[i]);
            printBinU64(a->bb[i]);
            printf("diff\n");
            printBinU64(a->bb[i] ^ b->bb[i]);
        }
    }
    for(u32 i=0;i<a->ply;i++) {
        if(a->states[i].epTarg != b->states[i].epTarg) {
            printf("a->states[%d].epTarg: %d, b->states[%d].epTarg: %d",
            i, a->states[i].epTarg, i, b->states[i].epTarg);
        }
        if(a->states[i].castlingRights != b->states[i].castlingRights) {
            printf("a->states[%d].castlingRights: %d, b->states[%d].castlingRights: %d",
            i, a->states[i].castlingRights, i, b->states[i].castlingRights);
        }
        if(a->hashes[i] != b->hashes[i]) {
            printf("a->hashes[%d]: %lu, b->hashes[%d]: %lu",
            i, a->hashes[i], i, b->hashes[i]);
        }
    }
}

void makeMove(Board* board, u16 move) {
    u16 mtype = getMoveType(move);
    u64 fi = getFromInd(move);
    u64 ti = getToInd(move);
    u64 fsq = 1ul << fi;
    u64 tsq = 1ul << ti;
    Piece fpc = NOPIECE;
    Piece tpc = NOPIECE;
    for(int i=0;i<12;i++) {
        if(board->bb[i] & fsq) fpc = i;
        if(board->bb[i] & tsq) tpc = i;
    }
    Color col = board->col;
    u8 newCRights = board->states[board->ply].castlingRights;
    u8 newEnPassTarg = mtype == PAWNDOUBLE ? col ? fi - 8 : fi + 8 : 64;
    u8 newCaptured = NOPIECE;
    State oldState = board->states[board->ply];
    board->bb[fpc] ^= fsq | tsq;
    u64 newHash = board->hashes[board->ply];
    newHash ^= pieceHashes[fpc * 64 + fi] ^ pieceHashes[fpc * 64 + ti];
    u8 newHMC = ((fpc == WPAWN || fpc == BPAWN) || isCapture(move)) ? 0 : oldState.hmc + 1;
    newCRights &= ~(CRIGHT_CHANGES[fi] | CRIGHT_CHANGES[ti]);
    if(isCastle(move)) {
        switch(ti) {
            case G8:
                board->bb[BROOK] ^= 0xa0ul << 56;
                newHash ^= pieceHashes[BROOK * 64 + F8] ^ pieceHashes[BROOK * 64 + H8];
                break;
            case C8:
                board->bb[BROOK] ^= 0x09ul << 56;
                newHash ^= pieceHashes[BROOK * 64 + A8] ^ pieceHashes[BROOK * 64 + D8];
                break;
            case G1:
                board->bb[WROOK] ^= 0xa0ul;
                newHash ^= pieceHashes[WROOK * 64 + F1] ^ pieceHashes[WROOK * 64 + H1];
                break;
            case C1:
                board->bb[WROOK] ^= 0x09ul;
                newHash ^= pieceHashes[WROOK * 64 + A1] ^ pieceHashes[WROOK * 64 + D1];
                break;
        }
    }
    if(isCapture(move) && mtype != ENPASS) {
        newCaptured = tpc;
        board->bb[tpc] &= ~tsq;
        newHash ^= pieceHashes[tpc * 64 + ti];
    }
    if(mtype == ENPASS) {
        u64 targInd = col ? ti + 8 : ti - 8;
        Piece pawn = col ? WPAWN : BPAWN;
        newCaptured = pawn;
        board->bb[pawn] ^= 1ul << targInd;
        newHash ^= pieceHashes[pawn * 64 + targInd];
    }
    if(isPromo(move)) {
        u16 ptype = getPromoType(move) + (col ? BKNIGHT : WKNIGHT); 
        board->bb[fpc] &= ~tsq;
        board->bb[ptype] |= tsq;
        newHash ^= pieceHashes[fpc * 64 + ti] ^ pieceHashes[ptype * 64 + ti];
    }
    newHash ^= castlingHashes[oldState.castlingRights] ^ castlingHashes[newCRights];
    newHash ^= ENPASSIND_TOHASH[oldState.epTarg] ^ ENPASSIND_TOHASH[newEnPassTarg];
    newHash ^= sideHash;
    board->states[++board->ply] = (State){newCRights, newEnPassTarg, newHMC, newCaptured};
    board->col = 1 - board->col;
    board->hashes[board->ply] = newHash;
    updOcc(board);
}
void unmakeMove(Board* board, u16 move) {
    u16 mtype = getMoveType(move);
    u64 fi = getFromInd(move);
    u64 ti = getToInd(move);
    u64 fsq = 1ul << fi;
    u64 tsq = 1ul << ti;
    u64 tpc = NOPIECE;   
    for(int i=0;i<12;i++) {
        if(board->bb[i] & tsq) tpc = i;
    }
    Piece captured = board->states[board->ply].captured;
    board->ply--;
    board->col = 1 - board->col;
    Color col = board->col;
    board->bb[tpc] ^= fsq | tsq;
    if(isCastle(move)) {
        switch(ti) {
            case C1:
                board->bb[WROOK] ^= 0x09ul;
                break;
            case G1:
                board->bb[WROOK] ^= 0xa0ul;
                break;
            case C8:
                board->bb[BROOK] ^= 0x09ul << 56;
                break;
            case G8:
                board->bb[BROOK] ^= 0xa0ul << 56;
                break;
        }
    }
    if(isCapture(move)) {
        board->bb[captured] |= tsq;
    }
    if(mtype == ENPASS) {
        u64 targ = col ? tsq << 8 : tsq >> 8;
        board->bb[col ? WPAWN : BPAWN] ^= tsq | targ;
    }
    if(isPromo(move)) {
        board->bb[tpc] &= ~fsq;
        board->bb[col ? BPAWN : WPAWN] |= fsq;
    }
    u64 temp = board->ally;
    board->ally = board->enemy;
    board->enemy = temp;
    updOcc(board);
}
void updOcc(Board* board) {
    board->blacks = 
    board->bb[BPAWN] | board->bb[BKNIGHT] | board->bb[BBISHOP] |
    board->bb[BROOK] | board->bb[BQUEEN] | board->bb[BKING];
    board->whites = 
    board->bb[WPAWN] | board->bb[WKNIGHT] | board->bb[WBISHOP] |
    board->bb[WROOK] | board->bb[WQUEEN] | board->bb[WKING];
    board->empties = ~(board->blacks | board->whites);   
    if(board->col) {
        board->ally = board->blacks;
        board->enemy = board->whites;
    }
    else {
        board->ally = board->whites;
        board->enemy = board->blacks;
    }
}
void verifyBoard(Board* board) {
    u64 blacks = 0;
    u64 whites = 0;
    for(int i=0;i<6;i++) {
        whites |= board->bb[i];
        blacks |= board->bb[i + 6];
    }
    if(blacks != board->blacks) {
        printf("blacks != board->blacks\n");
        printBinU64(blacks);
        printBinU64(board->blacks ^ blacks);
    }
    if(whites != board->whites) {
        printf("whites != board->whites\n");
        printBinU64(whites);
        printBinU64(board->whites ^ whites);
    }
    u64 empties = ~(blacks | whites);
    if(empties != board->empties) {
        printf("empties != board->empties\n");
        printBinU64(empties);
        printBinU64(board->empties ^ empties);
    }
    for(int i=0;i<64;i++) {
        int rt = 0;
        for(int j=0;j<12;j++) {
            if(board->bb[j] & (1ul << i)) rt++;
        }
        if(rt > 1) printf("square %s has too many pieces\n", squareNames[i]);
    }
}
