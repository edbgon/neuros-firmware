/* std.h - bobris: the types of the firmware's kernel (OS_kernel.c, OS=own) */
#ifndef STD_
#define STD_
typedef char			Char;
typedef int				Int;
typedef unsigned		Uns;
typedef long			LgInt;
typedef unsigned long	LgUns;
typedef char *			String;
typedef void *			Ptr;
typedef unsigned short	Bool;
typedef int				SmInt, MdInt;
typedef unsigned		SmUns, MdUns, SmBits;
typedef unsigned long	LgBits;
typedef float			Float;
typedef Ptr				Arg;
#define Void			void
typedef Int (*Fxn)();
#ifndef TRUE
#define TRUE	1
#define FALSE	0
#endif
#ifndef NULL
#define NULL	0
#endif
#define SYS_FOREVER	((Uns)-1)
#define SYS_POLL	0
#endif
