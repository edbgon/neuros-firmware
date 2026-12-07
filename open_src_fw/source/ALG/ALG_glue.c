/*****************************************************************************
    ALG_glue.c - bobris: calls into the closed MP3 and WMA decoders through
    their function tables, and the do-nothing hooks they expect. Replaces
    decode.obj, decfxn.obj, scrypt.obj, specan*.obj and xdaiscall.obj from
    TI's utils_far.lib.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    - DECODE_*: the decoder objects (MP3_TI_obj0, WMA_TI_obj0) carry a
      function table in the xDAIS layout. Neither decoder has activate or
      deactivate functions, so a call goes straight through the table.
    - Spectrum analyser: the MP3 decoder calls DECFXN_call on its
      "exponents available" hook (SPECMP3_TI_obj0) after each frame.
      Nothing ever read the levels it computed, so the hook does nothing
      now, which also saves the CPU time it took.
    - SCRYPT (decryption): the firmware's Decrypt object is the null
      object (Neuros200edu.cmd); its init and reset do nothing.
 *****************************************************************************/
#include <std.h>
#include "../iface/xdais.h"





/*-- decoders ---------------------------------------------------------------*/
#pragma CODE_SECTION(DECODE_algInit, ".saram0_3_resident")
Int DECODE_algInit(IDECODE_Handle h, const IALG_MemRec * mem, IDECODE_Handle parent,
				   const IDECODE_Params * params)
{
	if(h == NULL || h->fxns->ialg.algInit == NULL) return 0;
	return h->fxns->ialg.algInit((IALG_Handle)h, mem, (IALG_Handle)parent,
								 (const IALG_Params *)params);
}

#pragma CODE_SECTION(DECODE_getStatus, ".saram0_3_resident")
Void DECODE_getStatus(IDECODE_Handle h, IDECODE_Status * status)
{
	if(h != NULL && h->fxns->getStatus != NULL) h->fxns->getStatus(h, status);
}

#pragma CODE_SECTION(DECODE_reset, ".saram0_3_resident")
Void DECODE_reset(IDECODE_Handle h)
{
	if(h != NULL && h->fxns->reset != NULL) h->fxns->reset(h);
}

#pragma CODE_SECTION(DECODE_decode, ".saram0_3_resident")
Int DECODE_decode(IDECODE_Handle h, BITSTRM_Obj * in, Int * out)
{
	if(h == NULL || h->fxns->decode == NULL) return 0;
	return h->fxns->decode(h, in, out);
}

/*-- spectrum analyser hook (unused) ----------------------------------------*/
ISPECAN_Obj SPECMP3_TI_obj0 = { NULL };		// referenced by the MP3 decoder's parameters
IDECFXN_Obj SpecAn = { NULL };				// the same hook in the WMA decoder's parameters

#pragma CODE_SECTION(DECFXN_call, ".saram0_3_resident")
Void DECFXN_call(IDECFXN_Handle h)
{
}

/*-- decryption (none) ------------------------------------------------------*/
#pragma CODE_SECTION(SCRYPT_algInit, ".saram0_3_resident")
Int SCRYPT_algInit(ISCRYPT_Handle h, const IALG_MemRec * mem, ISCRYPT_Handle parent,
				   const ISCRYPT_Params * params)
{
	return 0;
}

#pragma CODE_SECTION(SCRYPT_reset, ".saram0_3_resident")
Void SCRYPT_reset(ISCRYPT_Handle h)
{
}
