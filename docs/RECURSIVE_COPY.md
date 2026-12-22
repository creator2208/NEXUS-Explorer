# Recursive copy

`FileOperations::copyPath` copies regular files and directory trees. It creates destination directories as needed and rejects existing destinations. Symbolic links are rejected to avoid copying an unexpected external target or creating traversal loops.

If a nested operation fails, the destination tree created by the current operation is removed as rollback. This is best-effort cleanup; filesystem failures can prevent rollback and must be surfaced to the caller.
