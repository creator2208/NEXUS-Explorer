# File hashing

SHA-256 is calculated incrementally in 1 MiB chunks. This avoids loading an entire large file into memory. Read errors are reported instead of presenting a digest as if the read completed successfully.
