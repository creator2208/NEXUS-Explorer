# Resource management

Use QObject parent ownership for Qt objects where appropriate and standard RAII for non-QObject resources. Avoid unbounded reads of user files. Process large files in chunks and move expensive scans away from the GUI thread. Use QPointer when asynchronous callbacks may outlive a widget.
