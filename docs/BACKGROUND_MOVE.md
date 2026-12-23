# Background move operations

Move operations run on a dedicated worker thread and report byte progress.

- Same-volume moves use the filesystem rename operation for speed.
- When rename cannot be completed (for example, across volumes), the worker performs a chunked copy and removes the source only after the copy succeeds.
- Cross-volume copy can be cancelled between chunks; incomplete destination data is cleaned up.
- If source removal fails after copying, the destination is rolled back where possible.
- Symbolic links are rejected by the progress-aware move path.
- The main window cancels and joins the worker during shutdown.

The progress dialog reports bytes processed and offers cancellation. An atomic cancellation flag is used because the worker's run method occupies its thread's event loop while the operation is executing.
