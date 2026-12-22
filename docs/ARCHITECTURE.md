# Architecture

NEXUS Explorer is a Qt Widgets desktop application.

- `src/main.cpp`: application bootstrap and metadata.
- `src/MainWindow.h`: main-window interface and state.
- `src/MainWindow.cpp`: filesystem navigation and developer tools.
- `CMakeLists.txt`: C++20 build configuration and Qt dependency.
- `.github/workflows/build.yml`: Windows/Linux CI build.

The current filesystem UI is based on `QFileSystemModel`. Future development should separate file operations, preview providers, and developer integrations into independent services.
