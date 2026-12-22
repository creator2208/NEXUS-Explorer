# Search implementation plan

Implement recursive search as a worker-owned directory traversal. Expose query, case-sensitivity, extension filters, and hidden-file policy. Emit result batches through queued signals, support cancellation, and guard against symlink cycles. The current UI filter remains non-recursive.
