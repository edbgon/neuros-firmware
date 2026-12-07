/*****************************************************************************
    nand_ecc.h - bobris: NAND error correction (see NAND_ecc.c)

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef NAND_ECC_H
#define NAND_ECC_H

#include "../ctype.h"

// Offsets of the codes in the 16-byte redundant area.
#define NAND_ECC1_1_OFFSET		(8)		// first 256 bytes: 8, 9, 10
#define NAND_ECC2_1_OFFSET		(11)	// second 256 bytes: 11, 12, 13
#define NAND_ECC_SPARE_BYTES	(14)	// bytes 0-13 are covered by 14, 15

USHORT NAND_eccParity(USHORT v);

// Code for 256 bytes from XOR sums over its 128 words: wall = all words,
// wk[k] = words whose index has bit k set. oddHigh: the odd bytes (second,
// fourth, ...) are the high halves of the words. Writes 3 bytes to ecc.
void NAND_eccEncode256(USHORT wall, const USHORT * wk, BOOL oddHigh, USHORT * ecc);

// Compare the stored code with the one computed on read and fix a single
// flipped bit in the 128 data words. FALSE if the data can't be trusted.
BOOL NAND_eccCorrect256(USHORT * data, BOOL swap, const USHORT * stored, const USHORT * calc);

// Fill in bytes 14, 15 of a redundant area from bytes 0-13.
void NAND_eccEncodeSpare(USHORT * spare);

// Check bytes 0-13 against 14, 15 and fix a single flipped bit.
BOOL NAND_eccCorrectSpare(USHORT * spare);

#endif
