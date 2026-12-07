/*****************************************************************************
    NAND_ecc.c - bobris: NAND error correction (replaces SanDisk eccutil.c)

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The NAND keeps a Hamming code in the redundant area of each 512-byte
    page, in the SmartMedia layout:

      - each 256-byte half has 3 bytes. For each bit k of the byte index
        (0-7) there is a pair of parity bits: bit 2k+1 is the parity of all
        bytes whose index has bit k set, bit 2k the parity of the others.
        Bits 4-7 go to the first byte, bits 0-3 to the second. The third
        byte holds the same pairs for the bit position inside a byte (0-2),
        shifted left 2; its low two bits are 1.
      - the first 14 bytes of the redundant area have 2 bytes built the
        same way (4 index bits, then 3 bit-position bits shifted left 2).
      - all stored bytes are inverted, so an erased page reads back as a
        valid code.

    A single flipped data bit turns exactly one bit of every pair, and the
    "set" bits spell its address. A single flipped bit in the stored code
    shows up as one differing bit. Anything else can't be corrected.

    On the C54x a char is 16 bits; every byte here is kept in a USHORT.
 *****************************************************************************/
#include "nand_ecc.h"

#pragma CODE_SECTION(NAND_eccParity, ".nand_code")
USHORT NAND_eccParity(USHORT v)
{
	v ^= v >> 8;
	v ^= v >> 4;
	v ^= v >> 2;
	v ^= v >> 1;
	return v & 1;
}

// Pairs for the bit positions of x (XOR of all covered bytes), shifted
// left 2, low bits set, inverted: the third (or second) stored byte.
#pragma CODE_SECTION(eccColumns, ".nand_code")
static USHORT eccColumns(USHORT x)
{
	USHORT r = 0, j;
	static const USHORT setMask[3] = { 0xAA, 0xCC, 0xF0 };

	for(j = 0; j < 3; j++)
	{
		USHORT p1 = NAND_eccParity(x & setMask[j]);
		USHORT p0 = NAND_eccParity(x & ~setMask[j] & 0xFF);
		r |= ((p1 << 1) | p0) << (2 * j + 2);
	}
	return ~r & 0xFF;		// bits 0, 1 end up as 1
}

// Pairs for 4 index bits: p[k] = parity of the bytes whose index has
// bit k set, all = parity of every covered byte. Inverted.
#pragma CODE_SECTION(eccLines, ".nand_code")
static USHORT eccLines(const USHORT * p, USHORT all)
{
	USHORT r = 0, k;

	for(k = 0; k < 4; k++)
		r |= ((p[k] << 1) | (p[k] ^ all)) << (2 * k);
	return ~r & 0xFF;
}

#pragma CODE_SECTION(NAND_eccEncode256, ".nand_code")
void NAND_eccEncode256(USHORT wall, const USHORT * wk, BOOL oddHigh, USHORT * ecc)
{
	USHORT p[8], k, xall, all;

	xall = ((wall >> 8) ^ wall) & 0xFF;
	all = NAND_eccParity(xall);
	p[0] = NAND_eccParity(oddHigh ? (wall >> 8) : (wall & 0xFF));
	for(k = 0; k < 7; k++)
		p[k + 1] = NAND_eccParity(((wk[k] >> 8) ^ wk[k]) & 0xFF);
	ecc[0] = eccLines(p + 4, all);
	ecc[1] = eccLines(p, all);
	ecc[2] = eccColumns(xall);
}

// Check a syndrome (stored XOR computed, n index bits): returns 0 if
// clean, 1 if one bit of the code itself flipped, 2 if one data bit is
// wrong (*index and *bit say where), 3 if it can't be corrected.
#pragma CODE_SECTION(eccCheck, ".nand_code")
static USHORT eccCheck(unsigned long s, USHORT n, USHORT * index, USHORT * bit)
{
	unsigned long pairs, m;
	USHORT i, cnt;

	s &= ~3UL;		// the two constant bits carry no information
	if(s == 0) return 0;
	for(cnt = 0, m = s; m; m &= m - 1) cnt++;
	if(cnt == 1) return 1;

	// Data error: each of the n index pairs (s >> 8) and the 3
	// bit-position pairs (s bits 2-7) has exactly one bit set.
	pairs = (s >> 8) | ((s & 0xFC) << (2 * n - 2));
	m = 0x5555555UL & ((1UL << (2 * n + 6)) - 1);
	if(((pairs ^ (pairs >> 1)) & m) != m) return 3;
	*index = 0;
	for(i = 0; i < n; i++)
		*index |= (USHORT)((pairs >> (2 * i + 1)) & 1) << i;
	*bit = 0;
	for(i = 0; i < 3; i++)
		*bit |= (USHORT)((pairs >> (2 * (n + i) + 1)) & 1) << i;
	return 2;
}

#pragma CODE_SECTION(NAND_eccCorrect256, ".nand_code")
BOOL NAND_eccCorrect256(USHORT * data, BOOL swap, const USHORT * stored, const USHORT * calc)
{
	unsigned long s;
	USHORT index, bit;

	// Index pairs: byte 0 (index bits 4-7) above byte 1 (bits 0-3), then
	// the column byte at the bottom.
	s = ((unsigned long)((stored[0] ^ calc[0]) & 0xFF) << 16) |
	    ((unsigned long)((stored[1] ^ calc[1]) & 0xFF) << 8) |
	    ((stored[2] ^ calc[2]) & 0xFF);
	switch(eccCheck(s, 8, &index, &bit))
	{
	case 0:
	case 1:
		return TRUE;
	case 2:
		// Byte 2w is the high half of word w, unless the words were swapped.
		if(((index & 1) == 0) != (swap != FALSE)) bit += 8;
		data[index >> 1] ^= 1 << bit;
		return TRUE;
	}
	return FALSE;
}

#pragma CODE_SECTION(NAND_eccEncodeSpare, ".nand_code")
void NAND_eccEncodeSpare(USHORT * spare)
{
	USHORT p[4] = { 0, 0, 0, 0 }, x = 0, i, k;

	for(i = 0; i < NAND_ECC_SPARE_BYTES; i++)
	{
		x ^= spare[i];
		for(k = 0; k < 4; k++)
			if(i & (1 << k)) p[k] ^= spare[i];
	}
	for(k = 0; k < 4; k++) p[k] = NAND_eccParity(p[k] & 0xFF);
	spare[NAND_ECC_SPARE_BYTES] = eccLines(p, NAND_eccParity(x & 0xFF));
	spare[NAND_ECC_SPARE_BYTES + 1] = eccColumns(x & 0xFF);
}

#pragma CODE_SECTION(NAND_eccCorrectSpare, ".nand_code")
BOOL NAND_eccCorrectSpare(USHORT * spare)
{
	USHORT calc[16], i, index, bit;
	unsigned long s;

	for(i = 0; i < NAND_ECC_SPARE_BYTES; i++) calc[i] = spare[i] & 0xFF;
	NAND_eccEncodeSpare(calc);
	s = ((unsigned long)((spare[NAND_ECC_SPARE_BYTES] ^ calc[NAND_ECC_SPARE_BYTES]) & 0xFF) << 8) |
	    ((spare[NAND_ECC_SPARE_BYTES + 1] ^ calc[NAND_ECC_SPARE_BYTES + 1]) & 0xFF);
	switch(eccCheck(s, 4, &index, &bit))
	{
	case 0:
	case 1:
		return TRUE;
	case 2:
		if(index >= NAND_ECC_SPARE_BYTES) return FALSE;
		spare[index] ^= 1 << bit;
		return TRUE;
	}
	return FALSE;
}
