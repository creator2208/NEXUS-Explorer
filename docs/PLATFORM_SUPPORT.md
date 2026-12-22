# Platform support

The current target is Windows and Linux using Qt 6 Widgets. Windows uses a GUI-subsystem executable. Linux builds use the same CMake target. macOS support is not yet claimed or validated. Platform-specific file operations must be implemented behind small abstractions rather than scattered conditional code.
