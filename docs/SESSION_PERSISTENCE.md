# Session persistence

Use QSettings to store window geometry, theme, last active directory, and ordered tab paths. Validate stored paths during startup and fall back to the home directory when unavailable. Avoid persisting transient selection state until a stable item identity strategy exists.
