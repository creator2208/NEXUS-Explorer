# Threading model

Widgets and GUI models must only be accessed from the GUI thread. Long-running scans, hashing, and file transfers should run in worker objects or QtConcurrent, returning results through queued signals. Cancellation and object lifetime must be explicit. Do not block the GUI thread waiting for process completion.
