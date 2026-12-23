# QA notes — cycle 05

Recent source changes address navigation history, restoring the last directory, splitter persistence, and the invalid QFileSystemModel refresh calls by relying on the model's own filesystem notifications.

The repository still needs a successful CI run before these changes can be considered build-verified. GUI smoke testing is also required on Windows and Linux.
