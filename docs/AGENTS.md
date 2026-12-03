
Read the relevant doc BEFORE changing code in that area.


## Source of truth
- Architecture.md defines structure. If code and docs disagree, stop and ask
  rather than silently choosing one.
- If you change a module's responsibilities or a schema, update the
  relevant doc in the same change.

## Boundaries
- Don't add dependencies without asking.
- Don't change the data schema without updating data-model.md.
- Don't edit generated files in /dist.
