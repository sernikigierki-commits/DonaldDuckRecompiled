#!/usr/bin/env bash
set -Eeuo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
if ! python3 -c 'import PySide6.QtMultimedia, PySide6.QtWidgets' >/dev/null 2>&1; then
    if [[ ! -x .venv/bin/python ]]; then python3 -m venv .venv; fi
    if ! .venv/bin/python -c 'import PySide6.QtMultimedia, PySide6.QtWidgets' >/dev/null 2>&1; then
        .venv/bin/python -m pip install -r requirements.txt
    fi
    exec .venv/bin/python setup_gui.py
fi
exec python3 setup_gui.py
