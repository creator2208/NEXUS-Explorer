# Performance

Avoid loading entire large files into memory. Prefer chunked reads, asynchronous jobs for long operations, and model/view APIs for directory contents. Preview providers should impose size limits and avoid decoding unknown binary formats as text. Keep expensive filesystem scans off the GUI thread.
