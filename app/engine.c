/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* the engine for the FM-1, compiled by itself at -O2 (its names and the platform's overlap). app.c talks to it by engine.h */
#define HP_FM1
#ifndef PLAT_HOST
#define POOL __attribute__((section(".pool")))
#endif
#define key_t hp_key_t
#include "hp.c"
