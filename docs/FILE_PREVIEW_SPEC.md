# Preview specification

Preview providers should be selected by file type and expose a read-only interface. Text previews must enforce byte limits and handle invalid UTF-8. Image previews should use Qt image decoding with pixel/dimension limits. Unknown binary formats should show metadata rather than arbitrary text.
