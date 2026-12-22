# Path safety

Directory copy and move reject destinations nested inside the source directory. This prevents recursive self-inclusion. Symbolic links are not traversed by recursive copy. Destination collisions are rejected rather than overwritten.

Path checks are lexical and platform path semantics can differ; future hardening should account for case-insensitive volumes and canonicalized mount aliases.
