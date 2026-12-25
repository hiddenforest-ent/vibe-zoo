# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# the two engines as libraries for the tests: the browser's as it is, and the FM-1's with its flash in an array
cd "$(dirname "$0")"; mkdir -p /tmp/orig; cp ref/*.h ref/hp.c /tmp/orig/; : > /tmp/orig/test.c; patch -s /tmp/orig/hp.c lift.patch; python3 as_ours.py /tmp/orig/hp.c
gcc -std=gnu11 -O2 -w -ffp-contract=off -fPIC -shared -Dkey_t=keyt_ -o e_orig.so /tmp/orig/hp.c
gcc -std=gnu11 -O2 -w -ffp-contract=off -fPIC -shared -DHP_FM1 -o e_FM1.so eng.c
