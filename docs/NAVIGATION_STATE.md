# Navigation state

Each tab should eventually own a path and back/forward history. Navigation actions should update only the active tab and synchronize the location field. Invalid navigation must preserve the previous valid location. Persisting tab state should be versioned and recover gracefully from stale paths.
