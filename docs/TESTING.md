# Testing

## Local build check

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Manual smoke checklist
- Launch the application and verify the main window appears.
- Navigate to a readable directory.
- Open a subdirectory and a file with the system default application.
- Create and rename a disposable file.
- Verify cancellation leaves files unchanged before destructive operations.
- Run Git status inside a Git working tree.
- Configure and build a sample CMake project.
