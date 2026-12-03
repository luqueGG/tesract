
Read the relevant doc BEFORE changing code in that area.


## Source of truth
- [The architecture document](architecture/architecture.md) defines structure. If code and docs disagree, stop and ask
  rather than silently choosing one.
- If you change a module's responsibilities or a schema, update the
  relevant doc in the same change.

## Boundaries
- Don't add dependencies without asking.
- Don't change the data schema without updating data-model.md.
- Don't edit generated files in /dist.

## Tasks and commits

- Track implementation work in [tasks.md](tasks.md). Each task must contain 2 to 6 activities.
- Make exactly one commit per completed activity. Keep the changes and verification for that activity together in its commit.
- Include the activity ID in the commit subject and mark its checkbox complete in the same commit.
- Follow any explicit instruction to leave changes uncommitted.
