# Scene configuration and measurements

A scene file is a UTF-8 JSON document with `version` set to `1`. It stores the initial configuration used by Reset. Live body state, pending edits, playback state, and measurement history are kept by the running simulation.

| Key | Value |
|---|---|
| `timestep` | Positive fixed timestep in seconds |
| `duration` | Optional positive run duration in seconds, or null for unlimited |
| `time_scale` | Positive interactive playback multiplier, default 1 |
| `solver` | `explicit_euler`, `semi_implicit_euler`, or `rk4` |
| `forces` | Gravity vector, nonnegative damping, and a list of springs |
| `collision_mode` | Optional detector mode. Accepted values are `discrete`, `closed_form`, `bisection`, `illinois`. Defaults to `discrete`. |
| `objects` | Scene nodes in parent-before-child order |

Each object stores its positive integer `id`, its `parent` ID or null, a `transform` array in the order `[m00, m01, m10, m11, tx, ty]`, and a `body` object or null. Body IDs are distinct from node IDs. A spring references its `first` and `second` body IDs and stores `stiffness` and `rest_length`.

A body has an `id`, `motion` (`dynamic` or `static`), `shape`, `mass`, `position`, `velocity`, `applied_acceleration`, `applied_force`, `restitution`, `inertia`, `angle`, `angular_velocity`, `applied_torque`, and `friction`. A shape has `kind` set to `circle` with a positive `radius`, or `aabb` with positive `half_extents`. Vectors are two-element arrays in x, y order. Angles are in radians. Other physical quantities use SI units.

Older version 1 documents can omit duration and time scale. A run pauses on the first complete fixed step at or after the duration. Time scale changes GUI playback speed while programmatic stepping still advances by the configured timestep.

Continuous modes support dynamic circles with linear translation and static circles or axis-aligned boxes. Use zero gravity and damping, no springs, zero applied linear acceleration and force, and stationary static bodies. Fixed-step contact transitions are separate from continuous impact events, which carry a time, point and normal in the simulation snapshot.

Files are validated with the same rules as programmatic configurations. The loader rejects unknown document versions, invalid identifiers or relationships, and invalid physical values. Saving validates the configuration before replacing the destination.

## Measurements CSV

The export preserves the order of successful simulation steps. Columns contain time in seconds, horizontal and vertical momentum in kg·m/s, and kinetic, gravitational, and elastic energy in joules. The first row names the columns. Numeric fields use a decimal point and enough digits to recover the recorded double values. Exporting an empty history writes the header.
