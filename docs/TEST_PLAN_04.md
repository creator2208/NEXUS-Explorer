# Test plan 04

The filesystem suite now covers file creation, directory creation, file copy, same-volume move, file removal, recursive directory copy, symbolic-link rejection (when supported), and prevention of copy/move into the source directory.

Cross-volume fallback requires dedicated multi-volume integration infrastructure and is not covered by the temporary-directory unit suite.
