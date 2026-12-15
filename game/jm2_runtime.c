/*
 * jm2_runtime.c — title-side runtime shims.
 *
 * genesis_stop_until_interrupt()
 * ----------------------------
 * The Genesis code generator emits a call to this after writing the STOP
 * immediate into SR:
 *
 *     g_cpu.SR = (uint16_t)0x2711u;
 *     genesis_stop_until_interrupt((uint16_t)0x2711u);
 *     return;                       // 68000 halts; see the codegen comment
 *
 * runner/include/genesis_runtime.h declares it and documents the contract —
 * "the runtime yields to the VBlank fiber so frame-pacing keeps moving and the
 * next service_vblank() raises VBlank/HBlank IRQs" — but no translation unit in
 * the framework at this pin defines it. Titles tested so far (Sonic 1, Rocket
 * Knight Adventures, Puyo Puyo) contain no STOP instruction, so generation
 * never referenced the symbol and the gap went unnoticed.
 *
 * This cartridge does: STOP at $074C4E / $074C52, and six further sites.
 * Defining it here keeps the framework checkout pristine and unmodified.
 * If upstream adds the definition, delete this file and the sources entry in
 * title.json — a duplicate definition is a link error, which is the loud
 * failure we want rather than a silent behaviour change.
 *
 * Semantics: the real 68000 stops until an interrupt of priority above the
 * I-mask arrives, then resumes after the STOP. The flat call model cannot
 * express the resume point (function_finder treats STOP as a terminator), so
 * this parks the guest fiber for one VBlank service and returns — the same
 * shape the generated code expects. Glue already returns immediately when
 * called from inside a handler, so this is safe on the interrupt path.
 */
#include "genesis_runtime.h"

#include <stdint.h>

void genesis_stop_until_interrupt(uint16_t sr_imm)
{
    (void)sr_imm;              /* SR was written by the generated code */
    glue_yield_for_vblank();
}
