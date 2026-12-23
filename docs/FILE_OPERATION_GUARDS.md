# File operation guards

The filesystem service rejects empty paths and refuses operations that would copy, move, or remove a filesystem root. Existing destinations are not overwritten. Directory copy and move reject destinations nested under the source.

These checks are defense-in-depth, not a sandbox. Callers must still validate paths obtained from untrusted input.
