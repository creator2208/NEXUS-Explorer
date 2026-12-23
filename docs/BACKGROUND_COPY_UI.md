# Background copy UI

The Explorer toolbar's **Copy file** command now delegates to `CopyWorker`, which runs the streaming copy API on a dedicated `QThread`.

## Behavior

- The GUI displays a modal progress dialog with copied and total byte counts.
- The Cancel button sets an atomic cancellation flag. The worker checks it after each streamed chunk.
- Copy completion, cancellation, and errors are reported in the status area; failures also show a warning.
- Partial output cleanup is performed by `FileOperations::copyPathWithProgress`.
- Only one background copy is allowed at a time.
- Closing the main window requests cancellation and waits for the worker to stop before teardown.

The progress callback is emitted from the worker thread; Qt's automatic queued connections marshal UI updates to the main thread.
