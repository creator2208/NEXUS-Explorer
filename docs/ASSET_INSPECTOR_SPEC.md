# Asset inspector specification

The asset inspector should identify file type, dimensions, size, modification time, and supported metadata. Image decoding should use safe resource limits. Unknown formats should fall back to generic metadata. Inspection should never modify source assets.
