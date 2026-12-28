# Roadmap

## P0 — v0.1 portable foundation (implemented)
- Nine-axis dimensional algebra, checked integer exponents, reduced rational
  scales/offsets with explicitly approximate fallback.
- Curated standard/customary/informal registry; prefixes and aliases;
  recursive parsing, cycle detection and work bounds.
- Linear and affine plans, scalar/in-place/disjoint batch evaluation.
- Contextual disambiguation for standalone field/pool reference aliases.
- Optional Reckon IR and BEAR suggestion adapters.
- CMake/Make, MIT license, examples, benchmarks, CI and core/adapter tests.

## P1 — Harden and precompile registries
- Coverage reports, libFuzzer, independent unit-expression generators,
  arbitrary precision reference arithmetic and round-trip properties.
- Exact-factor range improvements (Numberwang checked i128 and rational
  arithmetic; separate powers of ten/two; strict require-exact mode).
- Locale-independent decimal parser, registry name indexing, interned unit
  IDs, cached immutable resolved definitions and bounded registry validator.
- Import the full MOO table into a separate legacy namespace with toggle-
  denominator mode, provenance and migration diagnostics. Add more uncommon
  units only with explicit definitions.
- Better diagnostics identifying nested definition paths; fuzz cycles,
  alias collisions, hostile expansion, prefixed names and Unicode symbols.
- Semantic kinds and typed quantities, strided batches, f32/f64 variants.
- Benchmark registry construction, lookup vs resolution and execution on
  multiple architectures.

## P2 — Dimensional inference and friendly parsing
- Buckingham π groups from an exact dimensional matrix/nullspace; validate
  group independence and normalize integer/rational basis vectors.
- Unknown dimension inference, dimensional consistency diagnostics and
  physically constrained symbolic regression with Reckon.
- BEAR candidate search over complete expressions with grammar constraints,
  dimension constraints, rank/margin reporting and explicit user acceptance;
  never fuzzy-correct short case-sensitive symbols by default.
- Human-scale descriptions using conventional reference magnitudes,
  assumption metadata and uncertainty.

## P3 — Additional conversion classes
- Logarithmic (dB references, pH), reciprocal (fuel economy/consumption),
  contextual (calendar periods, Mach), explicit domain and error behavior.
- Mathematically validated composition/inversion and optional Reckon native
  JIT once its backend is available; portable execution remains default.
- Exact/symbolic constants, uncertainty propagation, semantic tags and
  custom dimension spaces.

## P4 — Integration
- Native Pigeon quantity formatting and dimension-aware tensor IR; import
  conversion expressions into fused kernels without intermediate copies.
- EigenMOO registry import/export and shared conversion plans.
- Numberwang numerical types, tensio metadata, Lagrange/Sisyphus scientific
  use cases, Hilbert College educational demonstrations.

No P1–P4 features are advertised as implemented.
