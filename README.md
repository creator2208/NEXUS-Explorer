# NEXUS Explorer

A modern Windows 11-inspired file manager with an integrated developer workspace.

## Features
- Multi-tab file browsing with breadcrumb navigation and search
- Home, filesystem roots, and project workspace navigation
- Details and icon-oriented file views
- Developer tools: terminal launcher, CMake build/test actions, Git status, file hashing, and asset inspection
- Light/dark theme foundation

## Requirements
- CMake 3.24+
- C++20 compiler
- Qt 6.5+ (Widgets)

## Build
```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/msvc2022_64"
cmake --build build --config Release
```

Run `NEXUS-Explorer.exe` from the build output directory.

## Safety
File deletion and overwrite operations must be explicit and confirmed. Developer processes are launched only by user action; commands are displayed before execution.
