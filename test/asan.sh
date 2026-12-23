# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# the whole firmware under the address and undefined-behaviour checks, seeds "$@"
cd "$(dirname "$0")/.."
if [ -z "$NOBUILD" ]; then mkdir -p /tmp/ccw; printf '#!/bin/sh\nexec /usr/bin/gcc -fsanitize=address,undefined -fno-sanitize-recover=undefined -g "$@"\n' > /tmp/ccw/cc; chmod +x /tmp/ccw/cc
CC=/tmp/ccw/cc python3 $FM1B/tools/build.py app --host 2>&1 | grep -E 'error|did not'; mv app/build/host/vibezoo_host /tmp/asan_host; python3 $FM1B/tools/build.py app --host >/dev/null 2>&1; fi
mkdir -p test/out; cd test/out; for s in "$@"; do (python3 ../fuzz.py $s 900 > f$s.txt; ASAN_OPTIONS=detect_leaks=0 timeout 110 /tmp/asan_host f$s.txt . > f$s.log 2>&1; echo "$s exit $?"; grep -E 'FAIL|rror|host:' f$s.log | head -5) & done; wait 2>/dev/null
