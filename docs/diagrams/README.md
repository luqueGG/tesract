# Architecture diagrams

The architecture diagrams DIAG_01 through DIAG_06 are approved and guide the [implementation plan](../tasks.md). The class names and call signatures in DIAG_04 and DIAG_05 are design sketches.

| ID | View | Source | Preview |
|---|---|---|---|
| DIAG_01 | Module overview with user and developer entry points | [Mermaid](architecture/DIAG_01.mmd) | [GitHub preview](../architecture/architecture.md#2-architectural-style) |
| DIAG_02 | Technical architecture and execution modes | [PlantUML](architecture/DIAG_02.puml) | [SVG](img/DIAG_02.svg) |
| DIAG_03 | Module dependencies from consumer to provider | [PlantUML](architecture/DIAG_03.puml) | [SVG](img/DIAG_03.svg) |
| DIAG_04 | Proposed simulation classes and ownership | [PlantUML](architecture/DIAG_04.puml) | [SVG](img/DIAG_04.svg) |
| DIAG_05 | Proposed fixed-timestep calls and failure handling | [PlantUML](architecture/DIAG_05.puml) | [SVG](img/DIAG_05.svg) |
| DIAG_06 | Numerical methods, consumers, and verification scenarios | [PlantUML](architecture/DIAG_06.puml) | [SVG](img/DIAG_06.svg) |

From the repository root, regenerate the PlantUML previews with:

```sh
JAVA_TOOL_OPTIONS=-Djava.awt.headless=true plantuml -failfast2 -charset UTF-8 -tsvg -o ../img 'docs/diagrams/architecture/*.puml'
```

GitHub renders DIAG_01 in the architecture document. Update the Mermaid source and the embedded block together when changing that view.
