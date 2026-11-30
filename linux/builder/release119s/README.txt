DONALD DUCK RECOMPILED / BUILDER 119S ALPHA
Linux x86_64 — local developer build, not a public release.

Start GUI:
  python3 -m venv .venv
  .venv/bin/python -m pip install -r requirements.txt
  .venv/bin/python setup_gui.py

Requires ffmpeg/ffprobe, 7-Zip (7zz/7z/7za), unrar for Fargus, and native libraries
listed in engine/dependencies.json. The bundle includes vgmstream-cli, not its
system libraries. The collector builds one native Linux executable on the
existing project and exports video-only MKVs plus four SRT originals and UI
assets. It does not distribute PC disc contents, original PC executable/DLLs,
prebuilt language banks, or soundtrack tracks of the intro/ending. Keep the
bundle local; original game material is not automatically licensed for redistribution.

Install: pick an empty folder and one or more verified disc images. UK and USA
share one slot. Fargus requires UK or USA; no other edition requires English.
Add languages: select a previously installed 119S folder, choose new discs.
No overwrite of active version; old generation retained (uses disk space).
Only the known audited disc variants are accepted. The GUI allows .iso/.img/.bin;
BIN is supported only when raw sector layout is recognized. Choose the data
track, not the CUE file. Fargus needs the audited image and original RAR.

CLI equivalents, from bundle directory:
  python3 core.py install --target /path/game --disc 'pl=/path/Polish.iso'
  python3 core.py add --target /path/game --disc 'cz=/path/Czech.iso'
  python3 core.py play --target /path/game --language pl
Or run /path/game/play.py.

Experimental profile strategy: one executable, all 14 selector entries, native
missing-disc notice, separate coherent graph per regional edition. Languages
within UK/USA and within Nordic switch in-process. Cross-profile choice in main
menu restarts engine; in pause it asks you to return to the main menu instead.
Saves and settings are kept separately per profile under state/ to avoid
unverified cross-region save compatibility. Language is remembered. Fargus
uses the selected UK/USA graph and verified Russian text, glyphs and voices.
PL/CZ use SRT->ASS with PS2 video. HD movie PCM is decoded and muxed locally
from the disc. GameOver and Ubisoft clip and sidecar audio come from user discs.
Clock graft is only applied to UK/USA/Nordic when PL is installed; other profile
clock behavior is not verified. Windows build not included. The direct native
launcher and full multi-profile integration must be tested on the developer PC.
The GUI has an English interface, live log, and looped original builder WAV.
Logs: ~/.local/state/DonaldPCRecomp/builder-logs, install/versions/build-*/profiles,
install/logs. Failed staged versions are not activated and remain for diagnostics.
