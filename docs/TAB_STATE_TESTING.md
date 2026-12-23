# Tab State and UI Regression Coverage

Each directory tab stores its own absolute directory in its page metadata. Switching tabs restores the address bar, status text, and active directory context. Navigating in one tab updates only that tab's root.

Closing a tab now schedules its page widget for deletion after removing it from the tab widget, avoiding orphaned page widgets.

The `tst_MainWindow` Qt Test target exercises independent directory state across two tabs. CTest runs it with Qt's offscreen platform so it can execute in headless CI environments.

The UI test is registered only when `BUILD_TESTING` is enabled. A successful commit or workflow dispatch does not itself establish that the test passed; check the corresponding GitHub Actions run for the result.
