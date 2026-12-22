# Contributing

## Setup
Install CMake 3.24+, a C++20 compiler, and Qt 6.5+ with Widgets.

## Workflow
1. Create a focused branch.
2. Keep Windows and Linux compatibility.
3. Configure and build with CMake.
4. Test filesystem changes in a disposable directory.
5. Describe behavior changes and validation in the pull request.

## Expectations
- Prefer Qt types and RAII.
- Launch processes with executable/argument separation, not shell concatenation.
- Confirm destructive operations and handle filesystem errors.
- Bound memory use for previews and file processing.
