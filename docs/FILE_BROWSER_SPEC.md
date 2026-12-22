# File browser specification

## Core behavior
- Browse directories with a detailed list and navigation tree.
- Keep navigation state per tab.
- Support keyboard focus, selection, and standard file activation.
- Display file name, type, size, and modification time.

## Acceptance criteria
- Invalid paths do not replace the active location.
- Directory refresh reflects external changes.
- Sorting does not change the underlying filesystem.
- Permission failures are reported without crashing the UI.
