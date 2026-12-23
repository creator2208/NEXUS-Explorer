# Per-tab Navigation History

Directory tabs now maintain independent navigation stacks. Each tab stores its own history list and current index as page properties. Back and Forward operate on the active tab only, and a new navigation truncates only that tab's forward branch.

The former window-global history fields and settings entries were removed because they no longer represented the active behavior. The last visited directory remains persisted as the startup location.

The MainWindow Qt Test suite covers:
- independent directory roots across tabs;
- Back navigation in one tab without changing another tab's history;
- Forward navigation after moving Back.

Run locally with:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The test suite has been added to the build configuration, but execution results must be confirmed by a real local build or a completed GitHub Actions run.
