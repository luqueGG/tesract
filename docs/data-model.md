# Scene configuration and measurements

A scene file is a UTF-8 JSON document with `version` set to `1`. It stores the initial configuration used by Reset. Live body state, pending edits, playback state, and measurement history are kept by the running simulation.

| Key | Value |
|---|---|
| `timestep` | Positive fixed timestep in seconds |
| `solver` | `explicit_euler`, `semi_implicit_euler`, or `rk4` |
| `forces` | Gravity vector, nonnegative damping, and a list of springs |
| `objects` | Scene nodes in parent-before-child order |

Each object stores its positive integer `id`, its `parent` ID or null, a `transform` array in the order `[m00, m01, m10, m11, tx, ty]`, and a `body` object or null. Body IDs are distinct from node IDs. A spring references its `first` and `second` body IDs and stores `stiffness` and `rest_length`.

A body has an `id`, `motion` (`dynamic` or `static`), `shape`, `mass`, `position`, `velocity`, `applied_acceleration`, `applied_force`, `restitution`, `inertia`, `angle`, `angular_velocity`, `applied_torque`, and `friction`. A shape has `kind` set to `circle` with a positive `radius`, or `aabb` with positive `half_extents`. Vectors are two-element arrays in x, y order. Angles are in radians. Other physical quantities use SI units.

Files are validated with the same rules as programmatic configurations. The loader rejects unknown document versions, invalid identifiers or relationships, and invalid physical values. Saving validates the configuration before replacing the destination.
