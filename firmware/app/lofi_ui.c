/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* The screen / key UI lives in lofi_ui.inc. The device build compiles it as part of fm_factory.c, which the SDK build script
 * compiles for minimum size (-Oz); the host test harness includes this file directly. */
#ifdef FM1_HOST_TEST
#include "lofi_ui.inc"
#endif
