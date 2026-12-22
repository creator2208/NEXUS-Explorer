# Developer tool extension model

A future extension API should register tools with stable identifiers, display names, capability declarations, and an execution interface. Plugins must not receive unrestricted access by default. Loading third-party native code is a trust boundary and should require explicit user configuration.
