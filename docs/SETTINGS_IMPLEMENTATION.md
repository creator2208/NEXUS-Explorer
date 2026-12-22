# Settings implementation

The main window persists its geometry, last visited directory, and dark-theme preference through QSettings on close. Startup restores geometry and the last directory when it still exists; otherwise it falls back to the user's home directory.

The settings format is intentionally small. Tab-specific paths, splitter state, and schema migration remain future work.
