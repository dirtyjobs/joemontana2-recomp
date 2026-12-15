/*
 * jm2_spec.c — GameSpec for Joe Montana II Sports Talk Football (Sega, 1991),
 * USA NTSC. One translation unit per title defines `const GameSpec g_game_spec`;
 * the runner reads every per-game fact from it.
 *
 * ROM layout: flat 1 MB at $000000-$0FFFFF, identity-mapped, no bank switching,
 * no battery SRAM. Identity and vectors come from the cartridge itself
 * (see game/game.toml and README.md):
 *   EntryPoint       = $000200   (reset PC from vector 1)
 *   VInt (VBlank ISR)= $01AC72
 *   HInt (HBlank ISR)= $01ACB2
 * Both handlers are ROM code in this title — unlike Sonic 1, nothing is
 * installed into RAM at boot, so recomp_call_addr resolves them statically.
 *
 * Dispatchers use recomp_call_addr(), which routes through the generated
 * dispatch table and falls back to the Tier-3 interpreter on a miss.
 *
 * Everything that is nullable is left NULL: this title has no custom
 * renderer, no mods, no netplay configuration, no battery SRAM, no
 * statically recompiled Z80 program (the runner uses its counted Z80
 * interpreter), and no save-state resume loop yet. Those are the next
 * milestones, not omissions to paper over.
 */
#include "game_spec.h"
#include "genesis_runtime.h"

#include <stddef.h>
#include <stdint.h>

/* ---- Entry-point / interrupt dispatchers (canonical org-0 addresses) ---- */
static void jm2_call_entry_point(void) { recomp_call_addr(0x000200u); }
static void jm2_call_vblank(void)      { recomp_call_addr(0x0001AC72u); }
static void jm2_call_hblank(void)      { recomp_call_addr(0x0001ACB2u); }

const GameSpec g_game_spec = {
    .video                   = NULL,   /* native VDP presentation only */
    .video_default           = NULL,
    .logical_players         = 2,
    .load_settings           = NULL,
    .mods                    = NULL,
    .netplay_allowed         = NULL,
    .state_unavailable_reason = NULL,
    .state_build_id          = NULL,
    .state_size              = NULL,
    .state_save              = NULL,
    .state_load              = NULL,
    .state_at_boundary       = NULL,
    .state_boundary_at_frame_end = 0,

    .display_name            = "Joe Montana II Sports Talk Football",
    .short_name              = "JM2",
    .boxart                  = NULL,   /* single-boxart repo: shared boxart.tga */

    /* USA dump, no-intro CRC32 F2363A4A, 1 MB. Regional variants have
     * different code/data layouts and cannot share this recomp. */
    .expected_rom_crc32      = 0xF2363A4Au,
    .expected_rom_size       = 0x100000u,
    .rom_aliases             = NULL,
    .num_rom_aliases         = 0,

    .z80_step                = NULL,   /* counted interpreter fallback */

    /* No battery SRAM: the header carries no "RA" marker. */
    .sram_start              = 0,
    .sram_end                = 0,
    .sram_legacy_size        = 0,
    .sram_filename           = NULL,
    .sram_loaded             = NULL,
    .sram_flushed            = NULL,
    .feedback_context        = NULL,

    .call_entry_point        = jm2_call_entry_point,
    .call_vblank             = jm2_call_vblank,
    .call_hblank             = jm2_call_hblank,

    /* Save-state, resume, periodic and lifecycle hooks are all still to be
     * established from the V-int handler at $01AC72. */
    .call_periodic           = NULL,
    .on_post_reset           = NULL,
    .on_state_loaded         = NULL,
    .on_frame_pre            = NULL,
    .on_frame_post           = NULL,
    .on_hblank               = NULL,

    .handle_arg              = NULL,
    .arg_usage               = NULL,
    .dispatch_override       = NULL,
    .instruction_hook        = NULL,

    .fill_frame_record       = NULL,
    .frame_record_version    = 0u,

    .commands                = NULL,
    .command_count           = 0,
};
