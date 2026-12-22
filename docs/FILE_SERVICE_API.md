# File service API

- `createFile(path, error)`: create a new empty file without replacing an existing item.
- `createDirectory(path, error)`: create a directory tree.
- `copyFile(source, destination, error)`: copy one regular file.
- `copyPath(source, destination, error)`: copy a file or directory tree.
- `movePath(source, destination, error)`: rename or use copy-then-remove fallback.
- `removePath(path, error)`: permanently remove a file or directory tree.

The optional error output receives a human-readable explanation on failure.
