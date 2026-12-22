# QA cycle 03

## Source review checklist
- Destination collisions are rejected by the file-operation service.
- Directory removal is recursive and must only be called after UI confirmation.
- File copy currently supports regular files only.
- Cross-volume move and undo are not implemented.
- Build verification is delegated to GitHub Actions; source changes are not considered compiled until CI succeeds.
