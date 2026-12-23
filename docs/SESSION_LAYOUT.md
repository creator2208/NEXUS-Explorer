# Session layout persistence

Window geometry and the central splitter state are stored through QSettings. Startup restores the saved geometry and splitter state when present. The application also restores the most recent directory and navigation history, filtering out directories that no longer exist.
