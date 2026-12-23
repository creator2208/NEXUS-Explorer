# Background SHA-256 hashing

NEXUS Explorer calculates SHA-256 digests on a dedicated worker thread so large files do not block the UI.

- Reads files in 1 MiB chunks.
- Reports processed and total bytes to a progress dialog.
- Supports cancellation between chunks.
- Reports the hexadecimal SHA-256 digest on success.
- Reports file I/O errors without presenting a partial digest.

The worker is stopped and joined during main-window shutdown.
