# Error handling

Filesystem and process errors should include the failed operation and operating-system diagnostic. Expected user errors should use concise dialogs or inline status. Unexpected exceptions must not be swallowed silently. Long-running operations should expose progress, cancellation, and final status.
