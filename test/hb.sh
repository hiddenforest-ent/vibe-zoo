# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
cd "$(dirname "$0")/.."; python3 $FM1B/tools/build.py app --host 2>&1 | grep -vE 'misleading|^ |note:|firmware.json|In func|In file' | tail -${1:-8}
