# Security review — file operations

- File creation uses exclusive creation to avoid overwriting existing files.
- Copy rejects existing destinations and currently accepts regular files only.
- Move rejects existing destinations and uses same-volume rename.
- Remove can recursively delete directories; callers must obtain explicit confirmation.
- Paths originate from the local UI; future automation or plugins must validate untrusted paths.
- Recycle-bin support and undo are still pending.
