# File operation contract

File operations should validate the source and destination, report operating-system errors, and avoid overwriting data without explicit consent. Recursive operations must make their scope clear. Large-file processing should be streamed in bounded chunks. Future destructive operations should use the platform recycle facility or provide undo where possible.
