# Registry conventions and provenance

This release includes 197 built-in **names** (not 197 independently defined
physical units). Most derived units are declarative expressions, and aliases
resolve through the same parser. It is a curated starter registry, not an
authoritative metrology database or a complete import of the MOO table.

## Sources

- [NIST Handbook 44 (2024), Appendix B: units and systems of measurement](https://www.nist.gov/system/files/documents/2024/01/14/NIST%20HB%2044%202024%20Appendix%20B%20Units%20and%20Systems%20of%20Measurement.pdf):
  exact avoirdupois pound in kilograms; grain definition.
- [NIST Handbook 44 (2024), Appendix C: general tables](https://www.nist.gov/system/files/documents/2024/01/14/NIST%20HB%2044%202024%20Appendix%20C%20General%20Tables%20of%20Units%20of%20Measurement.pdf):
  international length units, US liquid gallon and customary subdivision.
- [NIST SP 811, Appendix B.9](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b9):
  temperature transforms and interval factors.
- [BIPM 27th CGPM, resolution 3 (2022)](https://www.bipm.org/en/-/resolution-cgpm-27-3):
  quetta, ronna, ronto and quecto decimal prefixes.
- [UK government standard conversion factors](https://assets.publishing.service.gov.uk/media/5a81f62fed915d74e3400fd0/Tables.pdf):
  imperial gallon reference of 4.54609 liters.

These are references for reviewed major definitions; individual entries
still need full independent provenance/coverage before a production metrology
registry can be claimed. CI checks that each installed name resolves.

## Deliberate local conventions

- Unqualified gallon, gal, mpg and hogshead mean US liquid measures.
  A hogshead is defined *for this library* as 63 US liquid gallons, following
  the user's MOO table. Historically, hogsheads vary by commodity and locale.
- Smoot is defined as 67 inches for this registry.
- Football field length excludes end zones; its area includes them.
- Olympic pool references use 50 x 25 m and a conventional 2 m depth for
  volume. Actual competition pool depth varies.
- Julian year is named explicitly (365.25 days). Civil months/years and
  calendar-aware times belong to a separate contextual conversion layer.
- cal_th is the thermochemical calorie; kcal uses that convention. Ambiguous
  unqualified calorie is omitted. No currency conversion or live rates.
- K is an absolute point; delta_K is the corresponding interval unit.
  Angle and information are preserved as separate semantic dimensions.
- Rankine converts absolute temperature by 5/9 to Kelvin. Fahrenheit offset
  is 45967/180 K. The code does not enforce a physical absolute-zero boundary.

## Adding definitions

Prefer explicit rational or exact terminating decimal factors. Name
ambiguous/historical variants with qualifiers. Review the dimension,
conversion factor and provenance independently; add tests against known
reference points, round trips and compositions. Provide a distinct interval
name for an affine point. Do not add contextual or nonlinear units as
ordinary scales.

The initial registry avoids silently carrying forward inconsistent
dimensions or misspelled historical definitions from the user-supplied
MOO table. A migration tool should produce a dependency and diagnostic report
before adding that table as a separately identified legacy library.
