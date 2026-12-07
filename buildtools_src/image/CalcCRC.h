#if !defined(CalcCRC_Inc)
#define CalcCRC_Inc

#define LOWBIT                 0x01
#define HIGHBIT                0x80
#define LOWBYTE                0x65
#define HIGHBYTE               0x95


void CalcCRC(char *, int, unsigned int *);

#endif
