# Navigation history

The main window maintains a back/forward history of visited directories. Navigating after going backward truncates the forward branch. The history is restored from QSettings and invalid directory entries are discarded during startup.

Current limitation: history is shared by the main window rather than independently tracked per tab.
