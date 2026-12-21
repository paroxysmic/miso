#pragma once
#include <stdio.h>
#include "defs.h"

static const u64 RANK_1 = 0xfful;
static const u64 RANK_2 = 0xfful << 8;
static const u64 RANK_3 = 0xfful << 16;
static const u64 RANK_4 = 0xfful << 24;
static const u64 RANK_5 = 0xfful << 32;
static const u64 RANK_6 = 0xfful << 40;
static const u64 RANK_7 = 0xfful << 48;
static const u64 RANK_8 = 0xfful << 56;

static const u64 FILE_A = 0x0101010101010101ul;
static const u64 FILE_B = FILE_A << 1;
static const u64 FILE_AB = FILE_A | FILE_B;
static const u64 FILE_C = FILE_A << 2;
static const u64 FILE_D = FILE_A << 3;
static const u64 FILE_E = FILE_A << 4;
static const u64 FILE_F = FILE_A << 5;
static const u64 FILE_G = FILE_A << 6;
static const u64 FILE_H = FILE_A << 7;
static const u64 FILE_GH = FILE_G | FILE_H;

static const u64 LOW = 1ul;
static const u64 HIGH = 1ul << 63;
static const u64 EVENS = 0x55aa55aa55aa55aa;
static const u64 ODDS = EVENS << 1;

extern const u64 LOW, HIGH, ALL;
extern u64 RAYS[512];
//square between [fromInd][toInd]
extern u64 BETWEEN[64][64];
extern u64 KNIGHT_ATTACKS[64],  KING_ATTACKS[64];
extern u64 WPAWN_ATTACKS[64], BPAWN_ATTACKS[64];
extern u64 CRIGHT_CHANGES[64];

void initRays();
void initKnightAttacks();
void initKingAttacks();
void showBitboard(u64 bitboard);

// void printBinU8(u8 num);
// void printBinU16(u16 num);
// void printBinU32(u32 num);
void printBinU64(u64 num);

void printHexU8(u8 num);
void printHexU16(u16 num);
void printHexU32(u32 num);
void printHexU64(u64 num);

u64 getRayAt(u64 num, u8 direc);

static inline u64 getMSBInd(u64 num) {
    return 63 - __builtin_clzl(num);
}
static inline u64 getLSBInd(u64 num) {
    return __builtin_ctzl(num);
}
static inline u64 getMSB(u64 num) {
    return num & (1ul << getMSBInd(num));
}
static inline u64 getLSB(u64 num) {
    return (1ul << __builtin_ctzl(num));
}
static inline u64 popMSB(u64* num) {
    u64 msb = getMSB(*num);
    *num ^= msb;
    return msb;
}
static inline u64 popLSB(u64* num) {
    u64 lsb = getLSB(*num);
    *num ^= lsb;
    return lsb;
}
static inline u64 popMSBInd(u64* num) {
    u64 msbInd = 63 - __builtin_clzl(*num);
    *num ^= 1ul << msbInd;
    return msbInd;
}
static inline u64 popLSBInd(u64* num) {
    u64 lsbInd = __builtin_ctzl(*num);
    *num &= *num - 1;
    return lsbInd;
}
static inline u64 getBitCount(u64 num) {
    return __builtin_popcountl(num);
}