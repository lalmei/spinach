# Roadmap

## Implemented and tested

- [Exact amplitude search](../reference/search-cli.md) includes a stable massless expression codec, domain guards, greedy and bounded best-first reduction, and independent replay.
- Public massless phase-space evaluation supports exact complex rationals and arbitrary-precision floating spinors.
- Rational bracket expressions support `to_mandelstam` in sums, products, and powers. Matching integer multiplicities convert on either side of a fraction.
- Two exact rational massless four-point scattering fixtures check a four-gluon tree amplitude, Lorentz invariants, and a mixed bracket ratio. The fixtures live in `tests/test_amplitudes.cpp`.
- Explicit kinematic contexts supply diagonal mass-shell rules and Mandelstam relations for declared all-outgoing sets of massless momenta.
- Ordered chains support alternating-bracket expansion for massless slash insertions and four-dimensional Dirac traces of massless slashes.
- Single closed Dirac traces support symbolic dimension, off-shell slashes, free and summed indices, and two explicit gamma-five prescriptions.
- Lorentz dot products and metrics support exact massive-vector transversality and unique metric contractions into an explicit polarization-vector index.
- The Euclidean transverse metric and normalized rank-two angular moment support exact CDR contractions at `d_perp = 2 - 2 epsilon`.

## Open algebra work

- Open fermion chains and contractions across multiple fermion lines
- Additional massive spinor identities, vector normalization, and polarization sums
- Derivatives with respect to spinor variables
- Further dimensional-regularization identities beyond the transverse rank-two moment

## Open kinematics work

- Momentum-conservation reduction involving massive legs and configurable particle ordering
- Massive phase-space evaluation and optional finite-field evaluation

## Open compatibility work

- Additional interchange formats for signed cut momenta and complex coefficients
- Conventions and round-trip tests for SpinorHelicity4D-style notation and Antares-style stored terms
