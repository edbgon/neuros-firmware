#if !defined(MiscFunctions_inc)
#define MiscFunctions_inc

#include "readcmdfile.h"



void GenerateHeader(char *, char *, char );
int OpenFiles(CONTROL_STRUCT *);
void CloseFiles(CONTROL_STRUCT *);
long ASCII2HEX(char *, int );
char *HEX2ASCII(char *, long, int);
void Long2Byte(int *, long);

#endif
