# hogshead.h

**Dimensional algebra for civilized and uncivilized units of measure.**

[![CI](https://github.com/StraylightRunMOO/hogshead.h/actions/workflows/ci.yml/badge.svg)](https://github.com/StraylightRunMOO/hogshead.h/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C99/C11](https://img.shields.io/badge/C-C99%20%2F%20C11-blue.svg)](CMakeLists.txt)

> My car gets 40 rods to the hogshead, and that's the way I likes it!

A small single-header C library for dimensional analysis, unit expression
parsing, and reusable unit conversion plans. Designed for the Straylight
ecosystem, scientific computing, embedded applications, and people who
measure everything in swimming pools.

**v0.1.0** implements the portable foundation and working optional adapters
for [reckon.h](https://github.com/StraylightRunMOO/reckon.h) and
[bear.h](https://github.com/StraylightRunMOO/bear.h). A JIT, full legacy
MOO table import, Buckingham π analysis and tensor bindings are future work.

## Features

- Nine-component dimension vectors: SI's seven base dimensions, plus angle
  and information as deliberately preserved semantic dimensions.
- 197 built-in names (units, aliases, constants and reference quantities),
  case-sensitive symbol resolution, decimal and binary prefixes.
- Declarative custom registries with cycle detection and bounded recursive
  expansion. Builtins cannot be silently redefined.
- Positive exact rational scales and signed rational offsets when representable
  in reduced uint64 numerator/denominator pairs. Approximate factors are
  explicitly tagged, not misrepresented as exact.
- Infix unit expressions, legacy suffix powers (`sec2`), MOO-style rational
  literals (`1|4`), decimal/scientific notation and implicit multiplication.
- Affine temperatures with a strict distinction between absolute points and
  temperature intervals.
- Compile-once conversion plans, allocation-free scalar and array execution
  (including exact in-place operation).
- Optional numerical IR lowering via reckon and diagnostic
  spelling suggestions via BEAR. No fuzzy correction on the strict path.
- Caller-owned storage, checked status returns, no library-managed heap
  allocations and no hidden mutable registry state. Dependency-free core
  apart from standard C and libm.

## Quick start

```c
#define HOGSHEAD_IMPLEMENTATION
#include "hogshead.h"
#include <stdio.h>

int main(void)
{
    hhd_conversion_t smoots_to_ft;
    double feet;
    if (hhd_make_conversion(&smoots_to_ft, "smoot", "feet") != HHD_OK)
        return 1;
    if (hhd_convert(&smoots_to_ft, 42.0, &feet) != HHD_OK)
        return 1;
    printf("%.12g feet\n", feet); /* 234.5 feet */
    return 0;
}
```

```sh
cc -std=c11 -pedantic -Wall -Wextra -Werror -O2 -ffp-contract=off \
   -Iinclude example.c -lm -o example
```

Copy [include/hogshead.h](include/hogshead.h) into your project and define
`HOGSHEAD_IMPLEMENTATION` in one C translation unit. Declarations have C++
linkage guards; compile the implementation as C.

## A very important regression test

```c
hhd_conversion_t mpg;
double value;

if (hhd_make_conversion(&mpg, "40 rods/hogshead", "mpg") != HHD_OK ||
    hhd_convert(&mpg, 1.0, &value) != HHD_OK)
    return 1;

/* value ≈ 0.001984126984126984;
   mpg.scale.num == 1, mpg.scale.den == 504 */
```

The unqualified hogshead uses the explicit convention of 63 US liquid gallons.
Unqualified `gallon` and `mpg` also use the US convention; `gallon_imperial`
and `mpg_imperial` are available. Historical hogsheads are not a universal
fixed volume.

Fuel economy and fuel consumption are reciprocal dimensions: `mpg` cannot
be converted directly to `L/km` via dimensional conversion. The conversion
requires explicit reciprocal arithmetic (future quantity transformations).

## Syntax

| Expression | Meaning |
|---|---|
| `kg m/sec2` | kilogram meter / second squared |
| `kg*m/s^2` | same |
| `kg/(m s2)` | pressure |
| `1|4 gallon_us` | US liquid quart |
| `3nmile` | three international nautical miles |
| `1.2e-3 m` | 1.2 millimeters |
| `cm^-2` | reciprocal square centimeters |
| `kilowatt hours` | kilowatt-hours |
| `KiB` | 1024 bytes |

Multiplication/division are left associative at equal precedence, including
whitespace multiplication. Thus `cal_th/cm cm` means
`(cal_th/cm)*cm`, not `cal_th/(cm*cm)`. Use explicit parentheses for
multi-factor denominators. Your original MOO grammar toggles the denominator
after a slash; its full legacy grammar and migration are deliberately not
claimed in v0.1.

An expression's numeric literal is a **positive unit scale factor**, not
a signed quantity magnitude. Supply the magnitude independently to
`hhd_convert`, particularly for temperatures. Powers are integers in [-32,32].
An exact name match always takes precedence over a single prefix or a
trailing suffix power. Names are not case-folded or automatically pluralized.

## Dimensional analysis

```c
hhd_unit_t force, area, pressure, pascal;

if (hhd_parse(NULL, "newton", &force, NULL) != HHD_OK ||
    hhd_parse(NULL, "m^2", &area, NULL) != HHD_OK ||
    hhd_unit_div(&force, &area, &pressure) != HHD_OK ||
    hhd_parse(NULL, "Pa", &pascal, NULL) != HHD_OK)
    return 1;

/* Returns true: M L^-1 T^-2 */
if (!hhd_dim_equal(&pressure.dim, &pascal.dim))
    return 1;
```

The nine dimensional exponents are signed int16 values in
`hhd_dim_t.exp[HHD_NDIM]`. Angle is deliberately distinguishable from a
plain dimensionless ratio, so `rad/s` is not automatically interchangeable
with `Hz`. Likewise information units are tracked independently.

Dimensional compatibility alone does not distinguish physical quantity kinds
such as torque and energy; richer semantic kind annotations are future work.
Affine point/interval distinctions are enforced now.

### Affine points

Absolute and differential temperatures are different:

| Unit | Kind |
|---|---|
| K, kelvin, degC, degF, degR | Absolute temperature point |
| delta_K, delta_degC, delta_degF, delta_degR | Linear temperature interval |

`degC -> degF` produces the exact rational plan `y = (9/5)x + 32`.
`delta_degC -> delta_degF` has no offset. Multiplying, dividing or taking
powers of *absolute* temperature units is rejected; use interval units in
compound expressions, e.g. `J/delta_K`, not `J/K`.

Absolute-zero/domain enforcement is not part of the conversion runtime;
it transforms numeric values rather than deciding their physical feasibility.

## Creating a registry

```c
const hhd_definition_t definitions[] = {
    {"lab_bench", "2.4 m", HHD_PREFIX_DECIMAL},
    {"lecture_hall", "16 lab_bench^2", 0},
    {"college_walk", "6 furlongs", 0}
};
const hhd_registry_t registry = {
    definitions, sizeof(definitions) / sizeof(definitions[0])
};

hhd_conversion_t plan;
hhd_error_t error;
if (hhd_make_conversion_ex(&plan, &registry, "lecture_hall",
                           "m^2", &error) != HHD_OK)
    return 1;
```

Definitions are borrowed during parsing; finalized values and plans contain
no registry pointers. Duplicate names are rejected when resolved. The builtin
registry is immutable and its internal definitions are resolved independently
of user definitions.

### Reference quantities

The deliberately conventional reference units include:

| Name | Meaning |
|---|---|
| `smoot` | 67 inches |
| `footballfield_length` | 100 yards, excluding end zones |
| `footballfield_area` | 120 yards × 160 feet, including end zones |
| `olympicpool_length` | 50 m |
| `olympicpool_area` | 50 m × 25 m |
| `olympicpool_volume` | 50 m × 25 m × 2 m reference depth |

The bare names `footballfield`, `americanfootballfield`, `olympicpool` and
`olympicswimmingpool` alone are ambiguous. When one conversion argument is
exactly one of these standalone names and the other has a known dimension,
the constructor selects the uniquely compatible interpretation:

```c
hhd_conversion_t p;

/* A 2 m reference depth, not a claim about all competition pools. */
hhd_make_conversion(&p, "olympicswimmingpool", "liters");
/* scale = 2500000 */

hhd_make_conversion(&p, "footballfield", "meters");
/* scale = 91.44 */

hhd_make_conversion(&p, "footballfield", "acres");
/* scale ≈ 1.322314 */
```

No guess is made about ambiguous compound expressions, incompatible
dimensions, or duplicate custom names. Qualify the reference explicitly if
both sides are ambiguous.

## Batch evaluation and reckon.h

```c
hhd_conversion_t p;
double celsius[] = {0.0, 20.0, 100.0};
double fahrenheit[3];

if (hhd_make_conversion(&p, "degC", "degF") != HHD_OK ||
    hhd_convert_f64(&p, celsius, fahrenheit, 3) != HHD_OK)
    return 1;
```

The hot path never parses unit strings or uses registry pointers. Each batch
dispatches once to scale or affine multiplication. Fully disjoint arrays or
exact in-place aliasing are supported; partially overlapping arrays are not.

With [hogshead_reckon.h](include/hogshead_reckon.h) and Reckon v0.1:

```c
rk_instruction code[5];
rk_program numerical_plan;

if (hhd_to_reckon(&p, &numerical_plan, code, 5) != RK_OK)
    return 1;
```

The adapter emits a parameter, scale literal, multiplication, and (if needed)
offset/addition. Reckon picks its specialized scale or affine backend. It can
also expose the plan's IR for eventual tensor fusion. No JIT is required or
implemented in this release. Conversion plans are read-only, and the resulting
Reckon program does not borrow the Hogshead plan.

## Fuzzy suggestions with BEAR

```c
#include "hogshead_bear.h"

hhd_unit_t length;
hhd_suggestion_t candidates[8];
size_t count;

if (hhd_parse(NULL, "m", &length, NULL) != HHD_OK)
    return 1;

/* Rank known names within edit distance 2 and dimension length. */
count = hhd_suggest_names(NULL, "smot", &length.dim, 2, candidates, 8);
/* First candidate: "smoot", distance 1. */
```

The helper is optional, case-sensitive, and does not change the original
input. It refuses short tokens or nonalphabetic syntax, rather than treating
`mg` and `Mg` as typos of one another. It ranks individual registry names,
not whole compound expressions. Full contextual fuzzy expression parsing
and confidence margins remain on the roadmap.

BEAR uses its own allocator and C11 implementation. Include/instantiate each
dependency once per its documented implementation convention; BEAR's current
implementation section is not guarded against repeated inclusion when the
macro is defined.

## Build and install

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DHHD_BUILD_BENCHMARKS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/hogshead_convert
./build/hogshead_convert 42 smoot feet
./build/hogshead_convert 1 olympicpool liters
./build/hogshead_bench
cmake --install build --prefix ./install
```

| CMake option | Default |
|---|---|
| `HHD_C_STANDARD` | 11 (99 also supported) |
| `HHD_BUILD_TESTS` | ON at top level |
| `HHD_BUILD_EXAMPLES` | ON at top level |
| `HHD_BUILD_BENCHMARKS` | OFF |
| `HHD_SANITIZE` | OFF |
| `HHD_RECKON_INCLUDE_DIR` | empty; supply path for adapter test |
| `HHD_BEAR_INCLUDE_DIR` | empty; supply path for adapter test (C11) |

Consumers can use FetchContent, add_subdirectory, or
`find_package(hogshead CONFIG REQUIRED)`, and link `hogshead::hogshead`
(compiled library) or `hogshead::headers` (own implementation TU). Neither
adapter dependency is required by default.

GNU Make alternative:

```sh
make
make STD=c99 BUILD=build-c99 test
make adapters RECKON_INCLUDE=../reckon.h/include BEAR_INCLUDE=../bear.h
make sanitize
make threads
make BUILD=build-native CFLAGS="-O3 -march=native" bench
```

Tests check every builtin, dimensional invariants, exact rational metadata,
temperature point/interval behavior, prefix case distinctions, ambiguous
references, registry cycles, overflow, bounded malformed-input stress (20,000
inputs), batch/in-place parity, POSIX concurrent parsing/evaluation, and both optional adapters.

## Initial benchmark

Local AMD EPYC 9V74 x86-64 VM, GCC 14.2.0, C11, one thread, process CPU time
via `clock()`; 20,000 parses of the fuel-economy expression, or 262,144
double values × 120 repetitions for affine evaluation. Flags include
`-O3 -ffp-contract=off`; native adds `-march=native`. Output arrays are
checked against direct C; the direct comparator is a separate translation
unit without LTO. Cache-warm run, not a DRAM throughput claim.

| Operation | Portable ns/item | Native ns/item |
|---|---:|---:|
| Compile fuel-economy conversion (per plan) | 13201.700 | 13207.550 |
| Hogshead affine conversion | 0.220 | 0.198 |
| Direct C affine | 0.206 | 0.170 |

One measured run, not a guarantee. Recursive definition resolution and linear
registry search make parsing considerably more expensive than applying a
prepared plan. Plan caching and an indexed precompiled registry are future work.

## Numerical and ownership contract

- Exact metadata means the reduced signed fraction fits the representation.
  It does **not** mean multiplication of arbitrary user doubles is exact.
  Cross-cancel before multiply/divide; when a checked intermediate cannot fit,
  the result uses a marked approximate double (denominator zero).
- Approximate metadata cannot become an exact nonzero factor after cancellation
  merely because its rounded value looks rational. Representable zero
  multiplied by a valid nonzero factor remains zero.
- Finite positive scales are required. Numeric factor overflow and
  underflow-to-zero fail rather than creating invalid scales. Extremely small
  or large *output values* follow floating-point semantics instead.
- Use a nontrapping IEEE-754 environment, the C numeric locale for parsing,
  no fast-math and implicit FMA contraction disabled for scalar/batch/Reckon
  parity. No cross-platform bitwise promise or correct-rounding theorem.
- Parsing bounds: 4096 bytes, integer powers +/-32, 64 combined nesting
  levels, 32 recursive definition levels, 16,384 atom/expansion steps.
  Caller-provided registry strings/counts must be valid and immutable.
- Core results contain plain value metadata; no hidden ownership. Initialized
  structures must not be forged or mutated during use. Buffer lengths and
  pointer validity remain ordinary C caller contracts.
- See [DESIGN.md](DESIGN.md), [UNITS.md](UNITS.md) and [ROADMAP.md](ROADMAP.md).

## License

MIT — Copyright (c) 2026 StraylightRunMOO.

## Optional locale-independent numeric codec

Define `HOGSHEAD_USE_RADIX` in the implementation translation unit and
make Radix's include directory visible. Define `RADIX_IMPLEMENTATION` in
exactly one C translation unit (or link its implementation separately).
The standalone configuration remains unchanged. The optional parser
preserves the existing literal size limit and range-error policy.

```sh
make test-radix RADIX_INCLUDE=../radix.h/include STD=c11
```

Requires Radix with the optional `radix_units.h` profile (commit 344afe6fec104b4719b945eb4e337b45cde51491). Reduced rational metadata is retained whenever Radix can represent it; otherwise the existing explicitly approximate factor path is used. Hogshead still owns unit names, dimensions and exponent precedence.

### Exact rational interoperability

Include `hogshead_numberwang.h` with Numberwang's frozen `sl_*` number ABI
available (`numberwang/number_abi.h`).
`hhd_factor_to_ratio` exports reduced exact metadata (approximate factors
return HHD_ERR_RANGE); `hhd_factor_from_ratio` imports canonical ratios,
ignores ABI v1 reserved input bytes and canonicalizes negative zero.
The cached double is approximate; exactness refers to rational metadata.
No change to Hogshead's existing factor layout or default dependencies.

`make test-numberwang NUMBERWANG_INCLUDE=../numberwang.h/include`
