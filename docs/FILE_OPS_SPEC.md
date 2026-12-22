# File operations specification

Planned operations include copy, move, rename, create, and delete. Operations must validate permissions and collisions, expose progress for large transfers, and report partial failures. Destructive actions should use the operating system recycle facility where available. Undo/redo should be based on an operation journal.
