# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
clang --target=wasm32 -O2 -ffast-math -fno-builtin -nostdlib -Wall -Wno-unused -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=65536 -o hp.wasm hp.c
