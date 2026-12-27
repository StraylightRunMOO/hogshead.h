# Hogshead design

## Core model

A resolved unit is a scale, offset, nine integer dimensional exponents, and
a linear/point kind. Its canonical value is scale*x+offset. Dimensional
operations add, subtract or multiply exponent vectors, checking int16 overflow.
Multiplication and division reject points. Absolute temperatures and
temperature intervals must not be mixed.

The conversion constructor calculates the single affine map from from/to
units before execution:

- a = from.scale / to.scale
- b = (from.offset - to.offset) / to.scale

Dimension vectors and kinds must agree. Factor arithmetic uses signed
reduced uint64 rationals with cross-cancellation and checked multiplication,
falling back to explicitly approximate finite doubles when an intermediate
cannot fit. This is not an arbitrary-precision arithmetic engine; exact
metadata can be lost when a large intermediate cannot fit, even if a later
expression mathematically cancels it. Exact metadata does not imply a
correctly rounded binary64 result.

## Parser and registries

The parser is bounded recursive descent. It builds a resolved unit directly
rather than constructing an AST; expressions use conventional left-associative
multiplication/division, integer powers, grouped subexpressions, positive
decimal factors and the legacy ratio syntax. Exact symbol/name wins before a
single allowed prefix or trailing power. Explicit aliases avoid guessing the
meaning of plural strings or changing case-sensitive scientific symbols.

Builtins are declared as expressions referencing other builtins and immutable
canonical base entries. A custom registry is caller-owned and only borrowed
while resolving a plan. Names shadowing existing entries or duplicates return
ambiguity. Builtin definitions never consult custom registries. Resolution
tracks definition identity for cycles, limits shared expansion steps and
combined nesting, and rejects oversized expressions. The table is currently
looked up linearly; indexing/precompilation is the next optimization.

The original MOO conversion table is broader and contains historical,
nonstandard and questionable entries. Do not blindly import it as canonical
data. Introduce a separate legacy grammar (slash toggles numerator and
denominator) and namespace, preserve provenance, validate dependency graphs,
and compare definitions against independent sources before enabling them.

The ambiguous visual reference alias mechanism is constrained to exact,
standalone aliases with a known physical dimension on the other side of a
conversion. A dimensional match must be unique. No fuzzy substitutions occur
in the core parser.

## Execution backends and extensibility

A plan owns no memory and contains no registry pointers. Scalar and array
operations use a rounded double scale and optional offset. An exact in-place
array is supported; partial overlap is not. The plan is immutable and may be
shared concurrently. No JIT is necessary for typical affine conversions.

The reckon adapter emits the equivalent scalar IR without parsing. Reckon
can use its reference register VM or specialized scale/affine backend.
The long-term native JIT should be implemented in Reckon and shared, not
duplicated here. Tensor metadata and fusion should import the scalar IR rather
than create temporary converted arrays.

BEAR supplies individual lexical suggestions only, optionally filtered by
dimension. Scientific symbols and short tokens are never fuzzy-converted.
A future tolerant parser should score whole expressions with dimensions as
constraints, report corrections and refuse unresolved low-margin ambiguity.
Do not silently change physical quantities.

## Future quantities and dimensional inference

- Distinguish semantics such as energy vs torque, frequency vs angular
  frequency, absolute vs interval quantities and count vs amount.
- Support user-defined dimension bases and explicitly opt-in natural unit
  equivalencies rather than conflating fundamental dimensions.
- Buckingham π: use integer/rational nullspace over the matrix of exponents,
  producing dimensionless groups with checked normalization. Add exact
  dimensional inference and symbolic regression constraints.
- Nonlinear units (logarithmic, reciprocal) need explicit domains and
  inverse transformations. Calendar intervals and context-sensitive units
  are not ordinary scale factors.
- Human-scale descriptions can rank reference magnitudes in log space,
  carrying declared assumptions and uncertainties.
