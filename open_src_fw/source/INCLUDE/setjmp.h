/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _SETJMP
#define _SETJMP

/* 13 words; _setjmp in source/RTS/RTS_helpers.asm uses 6 of them */
typedef int jmp_buf[13];

#define setjmp(env) _setjmp(env)
int  _setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);

#endif
