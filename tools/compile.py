#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""Compile the FM-1 firmware and run fm1-base's checks. It never makes an installable package.

No JieLi SDK is needed for this. A package needs the SDK's three boot files, which fm1-base checks by SHA-256: make
one with fm1-base's own tools/build.py.
Usage: tools/compile.py FM1_BASE_DIR APP_DIR    (FM1B_OPEN_TC: the open toolchain's bin/)"""
import os, sys
from pathlib import Path
base, app = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
sys.path.insert(0, str(base / "tools"))
os.environ.setdefault("FM1B_TOOLCHAIN", "open")
import build, fm1pkg_make


def stop(*a, **k):
    print("compile only: the code builds and passes fm1-base's checks. No package was made.")
    raise SystemExit(0)


build.SDK_SHA256 = {}                     # (those files go in a package, and none is made here)
fm1pkg_make.flash_image = stop
sys.argv = ["build.py", str(app)]
sys.exit(build.main())
