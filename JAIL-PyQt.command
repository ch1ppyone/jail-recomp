#!/bin/zsh
# SPDX-License-Identifier: GPL-3.0-or-later
set -e
ROOT=${0:A:h}
PY=$ROOT/nativ/.venv/bin/python
if [[ ! -x "$PY" ]] || ! "$PY" -c 'import PyQt6, Crypto, capstone' 2>/dev/null; then
    zsh "$ROOT/src/launcher/bootstrap_macos.sh"
fi
export ATIV_MAC_TOOLCHAIN="${ATIV_MAC_TOOLCHAIN:-$HOME/toolchains/ativ-mac}"
exec "$PY" -B "$ROOT/src/launcher/pyqt_launcher.py" "$@"
