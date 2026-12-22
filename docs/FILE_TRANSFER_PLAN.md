# File transfer plan

Regular-file copy and same-volume rename are the first supported primitives. Recursive directory copy and cross-volume move require streamed transfers, collision policy, cancellation, progress reporting, and partial-failure cleanup. Never silently overwrite a destination.
