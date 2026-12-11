/* SPDX-License-Identifier: MPL-2.0 */
/* The plugin's view of one copy of CHOPPAH's engine (app/dsp): a table of the functions it calls. The engine keeps its
 * state in file-scope variables (one FM-1, one engine), so the build compiles app/dsp CHP_COPIES times, each copy's
 * names suffixed _cN (chp_rename.h), and each copy fills one of these tables (chp_api_copy.cpp). A plugin instance
 * takes a free copy (chp_engine_acquire) and talks to it only through its table. */
#pragma once
#include <cstdint>
extern "C" {
#include "brk.h"
#include "brk_fx.h"
}

#ifndef CHP_COPIES
#define CHP_COPIES 16
#endif

#define CHP_API_FUNCS(X)                                                                                              \
    X(brk_init) X(brk_fx_init) X(brk_fx_delay_buffer) X(brk_fx_pad_buffer)                                           \
    X(brk_set_break) X(brk_swap_break) X(brk_get_break) X(brk_renders) X(roles_hear) X(brk_roles) X(brk_mute)        \
    X(brk_play) X(brk_reset) X(brk_tempo) X(brk_fx_tempo) X(brk_sync) X(brk_status)                                  \
    X(brk_pitch) X(brk_pitch_mode) X(brk_swing) X(brk_gate) X(brk_snap) X(brk_gen) X(brk_seed) X(brk_randomize)      \
    X(brk_padset) X(brk_padset_defaults) X(brk_keyset) X(brk_keyset_defaults) X(brk_slicefx) X(brk_slicefx_defaults) \
    X(brk_half_mode) X(brk_half_pitch) X(brk_glitch) X(brk_random)                                                   \
    X(brk_fx_set) X(brk_fx_defaults) X(brk_fx_slot_defaults) X(brk_fx_set_ext) X(brk_fx_set_fxx) X(brk_fxx_defaults) \
    X(brk_fx_set_mbc) X(brk_mbc_defaults) X(brk_fx_set_dub) X(brk_fx_dub_preset)                                     \
    X(brk_key_vel) X(brk_pad) X(brk_role_hit) X(brk_jog)                                                             \
    X(brk_sends) X(brk_overlay_out) X(brk_shots_out) X(brk_render) X(brk_step_events) X(brk_role_events)            \
    X(brk_fx_hits) X(brk_fx_sources) X(brk_fx_process) X(brk_fx_overload) X(brk_fx_dj_now) X(brk_fx_route)

#define CHP_API_MEMBER(f) decltype(&::f) p_##f;
struct chp_api {
    CHP_API_FUNCS(CHP_API_MEMBER)
    const char *const *fxt_name;     /* BRK_FXT_NAME */
    const char *const *slx_name;     /* BRK_SLX_NAME */
    const char *const *key_mode_name;
    const char *const *roll_div_name;
    const float *key_slices;         /* BRK_KEY_SLICES */
    const uint8_t *key_order;        /* BRK_KEY_ORDER */
};
#undef CHP_API_MEMBER

/* a free copy for a new plugin instance: its index (0..CHP_COPIES-1), or -1 when every copy is taken */
int chp_engine_acquire();
void chp_engine_release(int k);
const chp_api *chp_engine_api(int k);
