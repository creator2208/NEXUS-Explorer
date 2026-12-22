# File operations service

The initial service exposes create-file, create-directory, copy-file, move, and remove primitives. It rejects destination collisions and reports failures through an optional error string.

Limitations: copy currently supports regular files only; move uses a same-filesystem rename and does not yet implement cross-volume transfer. Removal is permanent. The UI must obtain explicit confirmation before invoking removal.
