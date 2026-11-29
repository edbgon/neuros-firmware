/*
 * Minimal DSP/BIOS SYS handlers for the Neuros firmware port to DSP/BIOS 5.31.
 *
 * BIOS's default handlers (UTL_doAbort, UTL_doError, UTL_doPutc) format
 * messages into the trace buffer, which pulls in SYS_printf and their
 * message strings. That code and text no longer fits the firmware's memory
 * map with BIOS 5.31, and nothing on the player can read the trace buffer.
 * The firmware itself never calls SYS_printf/SYS_error/SYS_abort.
 */
#include <std.h>
#include <stdarg.h>
#include <hwi.h>

/* SYS_abort: stop, like the default does after printing its message. */
Void NEUROS_sysAbort(String fmt, va_list ap)
{
    HWI_disable();
    for (;;) {
    }
}

/* SYS_error: the default only reports the error to the trace buffer. */
Void NEUROS_sysError(String s, Int errno, va_list ap)
{
}

/* SYS_putchar: the default writes to the trace buffer. */
Void NEUROS_sysPutc(Char c)
{
}

/*
 * SYS_printf & co.: some BIOS kernel modules print diagnostics (e.g. stack
 * overflow) with these; they only ever reach the trace buffer. Defining them
 * here keeps BIOS's printf module (and its strings) out of the link.
 */
Int SYS_printf(String fmt, ...)
{
    return 0;
}

Int SYS_vprintf(String fmt, va_list ap)
{
    return 0;
}

Int SYS_sprintf(String buf, String fmt, ...)
{
    buf[0] = '\0';
    return 0;
}

Int SYS_vsprintf(String buf, String fmt, va_list ap)
{
    buf[0] = '\0';
    return 0;
}
