/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* CHOPBOX OS: the screen / key UI (lofi_ui.inc) is the SDK build script's "screen" unit: compiled -Oz, without LTO
 * (the native SDK has weak defaults of groove_screen_*, which LTO could discard) and without function inlining.
 * The host test harness includes lofi_ui.c, which includes lofi_ui.inc directly. */
#ifndef FM1_HOST_TEST
#include "lofi_ui.inc"
#endif
