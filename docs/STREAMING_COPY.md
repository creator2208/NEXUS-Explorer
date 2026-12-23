# Streaming copy operations

`FileOperations::copyPathWithProgress` copies a regular file or directory tree in 1 MiB chunks and reports byte progress through a callback.

## API

```cpp
const bool completed = FileOperations::copyPathWithProgress(
    sourcePath,
    destinationPath,
    [](qint64 bytesCopied, qint64 totalBytes) {
        updateProgress(bytesCopied, totalBytes);
        return !cancellationRequested();
    },
    &error);
```

- The destination must not already exist.
- Symbolic links are rejected.
- The callback receives an initial update and subsequent byte updates.
- Return `false` from the callback to cancel the operation.
- A partially written file or directory tree is removed after cancellation or a copy failure.
- The progress callback executes synchronously on the calling thread. UI integration must run the operation on a worker thread and marshal progress updates to the GUI thread.
- Total bytes are calculated before copying, so a source tree that changes while the copy is running may cause the reported total to differ from the bytes ultimately read.

The original synchronous `copyPath` API remains available for existing callers.
