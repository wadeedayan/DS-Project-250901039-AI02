# Changes
- `src/main.cpp` (fixed): a second stress test reused song IDs, so the correctness check printed FAIL.
- `gui/desktop.cpp` (new): native Windows GUI (Win32, no extra libraries).
- `gui/play_queue.h` (new): "Up Next" queue written from scratch.
- `run_gui.bat`, `.vscode/tasks.json` (new): build and run with Ctrl+Shift+B.
- Features: live prefix search, Up Next queue, undo remove, speed and memory charts, stress test and 10k-100k scaling benchmark with CSV export.
