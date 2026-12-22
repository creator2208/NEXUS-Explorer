# Cross-volume move

Move first attempts a filesystem rename. If that fails, it copies the source tree to the destination and removes the source only after the copy completes. If source removal fails, it attempts to remove the copied destination and reports the failure.

This fallback is not an atomic transaction. Applications must not promise atomicity, and should retain backups for important data. Progress and cancellation are future work.
