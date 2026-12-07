/*****************************************************************************
    xdais.h - bobris: the algorithm interface the decoders are called
    through (replaces TI's ialg.h, idecode.h, idecfxn.h, ispecan.h and
    iscrypt.h).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The closed MP3 and WMA decoder libraries are reached through a table of
    function pointers whose layout is fixed by those libraries:
        IALG part (9 entries): id, activate, alloc, control, deactivate,
                               free, init, moved, numAlloc
        then:                  getStatus, setStatus, reset, findSync, decode
    and they fill in an IDECODE_Status. Only init, getStatus, reset and
    decode are used (ALG_glue.c); the other entries are left NULL by our
    own decoders. The spectrum-analyser and decryption objects are kept
    as empty objects so the decoder parameter blocks keep their shape.
    When the last closed decoder goes, this can become plain calls.
 *****************************************************************************/
#ifndef IFACE_XDAIS_H
#define IFACE_XDAIS_H

#include <std.h>
#include "bitstrm.h"

/*-- memory description handed to algInit -----------------------------------*/
typedef enum IALG_MemAttrs { IALG_SCRATCH, IALG_PERSIST, IALG_WRITEONCE } IALG_MemAttrs;
typedef enum IALG_MemSpace { IALG_DARAM0 = 0, IALG_DARAM1 = 1, IALG_SARAM = 2 } IALG_MemSpace;

typedef struct IALG_MemRec {
	Int				size;
	Int				alignment;
	IALG_MemSpace	space;
	IALG_MemAttrs	attrs;
	Void *			base;
} IALG_MemRec;

typedef struct IALG_Obj { struct IALG_Fxns *fxns; } IALG_Obj, *IALG_Handle;
typedef struct IALG_Params { Int size; } IALG_Params;
typedef struct IALG_Status { Int size; } IALG_Status;
typedef unsigned int IALG_Cmd;

typedef Int IALG_algInit_Fxn(IALG_Handle, const IALG_MemRec *, IALG_Handle, const IALG_Params *);

typedef struct IALG_Fxns {
	Void *				implementationId;
	Void				(*algActivate)(IALG_Handle);
	Int					(*algAlloc)(const IALG_Params *, struct IALG_Fxns **, IALG_MemRec *);
	Int					(*algControl)(IALG_Handle, IALG_Cmd, IALG_Status *);
	Void				(*algDeactivate)(IALG_Handle);
	Int					(*algFree)(IALG_Handle, IALG_MemRec *);
	IALG_algInit_Fxn *	algInit;
	Void				(*algMoved)(IALG_Handle, const IALG_MemRec *, IALG_Handle, const IALG_Params *);
	Int					(*algNumAlloc)(Void);
} IALG_Fxns;

/*-- spectrum analyser and decryption: empty objects --------------------------*/
typedef struct IDECFXN_Obj { const Void *fxns; } IDECFXN_Obj, *IDECFXN_Handle;
typedef struct ISPECAN_Obj { const Void *fxns; } ISPECAN_Obj;
typedef struct ISCRYPT_Obj { const Void *fxns; } ISCRYPT_Obj, *ISCRYPT_Handle;
typedef struct ISCRYPT_Params { Int size; } ISCRYPT_Params;

Int		SCRYPT_algInit(ISCRYPT_Handle h, const IALG_MemRec *mem, ISCRYPT_Handle parent,
					   const ISCRYPT_Params *params);
Void	SCRYPT_reset(ISCRYPT_Handle h);
Void	DECFXN_call(IDECFXN_Handle h);		/* called by the MP3 decoder; does nothing */

/*-- decoders -----------------------------------------------------------------*/
#define DECODE_NO_ERROR		0
#define DECODE_NO_DATA		1		/* no output this call */
#define DECODE_ERROR		2

typedef struct IDECODE_Obj *IDECODE_Handle;

typedef struct IDECODE_Params {
	Int						size;
	struct IDECFXN_Obj *	exponentsAvail;		/* spectrum hook (unused) */
} IDECODE_Params;

typedef struct IDECODE_Status {				/* filled in by getStatus */
	Int						size;
	Uns						frameLen;			/* output samples per frame */
	Int						fastFwdLen;
	Bool					isValid;
	LgInt					bitRate;
	LgInt					sampleRate;
	Int						numChannels;
	Int						frameSize;			/* input words per frame */
	struct IDECFXN_Obj *	exponentsAvail;
} IDECODE_Status;

typedef struct IDECODE_Obj { const struct IDECODE_Fxns *fxns; } IDECODE_Obj;

typedef Void	IDECODE_getStatus_Fxn(IDECODE_Handle, IDECODE_Status *);
typedef Void	IDECODE_setStatus_Fxn(IDECODE_Handle, const IDECODE_Status *);
typedef Void	IDECODE_reset_Fxn(IDECODE_Handle);
typedef Int		IDECODE_findSync_Fxn(IDECODE_Handle, BITSTRM_Obj *);
typedef Int		IDECODE_decode_Fxn(IDECODE_Handle, BITSTRM_Obj *, Int *);

typedef struct IDECODE_Fxns {
	IALG_Fxns					ialg;
	IDECODE_getStatus_Fxn *		getStatus;
	IDECODE_setStatus_Fxn *		setStatus;
	IDECODE_reset_Fxn *			reset;
	IDECODE_findSync_Fxn *		findSync;
	IDECODE_decode_Fxn *		decode;
} IDECODE_Fxns;

/* ALG_glue.c: call through the table, skipping NULL entries */
Int		DECODE_algInit(IDECODE_Handle h, const IALG_MemRec *mem, IDECODE_Handle parent,
					   const IDECODE_Params *params);
Void	DECODE_getStatus(IDECODE_Handle h, IDECODE_Status *status);
Void	DECODE_reset(IDECODE_Handle h);
Int		DECODE_decode(IDECODE_Handle h, BITSTRM_Obj *in, Int *out);

#endif
