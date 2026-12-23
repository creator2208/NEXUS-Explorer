# Test coverage — cycle 05

The Qt Test suite covers:
- Exclusive file creation and directory creation
- File copy without overwrite
- File and directory move
- File and directory removal
- Recursive directory copy
- Symbolic-link rejection where supported
- Empty-path and filesystem-root guards
- Recursive self-copy/self-move rejection
- Existing destination and missing-source failures

Cross-volume behavior remains platform-dependent and requires dedicated integration coverage.
