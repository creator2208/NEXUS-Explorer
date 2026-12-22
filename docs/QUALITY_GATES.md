# Quality gates

A change is ready for review when:
1. CMake configures successfully.
2. The application compiles on supported CI platforms.
3. New filesystem actions validate errors and permissions.
4. Destructive actions require explicit user confirmation.
5. Documentation reflects actual behavior.
6. No generated build products are committed.
