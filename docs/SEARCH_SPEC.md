# Search specification

Search should support a query within the selected directory, optional recursive traversal, case sensitivity, and extension filters. Results should be streamed into the UI, cancellable, and should not block the GUI thread. Hidden/system files should follow an explicit user preference. The current filename filter is not yet a recursive search implementation.
