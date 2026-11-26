# Roadmap

Spinach should grow by adding narrow, testable algebra layers instead of trying to become a full spinor-helicity system in one step.

## Near term

- Add more amplitude-inspired rational expression fixtures
- ~~Extend `to_mandelstam` to sums of bracket products and mixed-term amplitude patterns~~
- ~~Add conservative Lorentz `dot` and `metric` objects with exact `epsv` transversality~~
- ~~Add an opt-in kinematic context for explicit mass-shell assumptions~~
- ~~Add unique Lorentz metric contractions into explicit `epsv` indices~~

## Algebra

- Context-aware momentum-conservation elimination
- Chain contractions and trace conversion
- Chain-to-spinor expansion
- Broader massive spinor identities, vector contractions beyond unique metric-`epsv` index replacement, and polarization sums
- Derivatives with respect to spinor variables

## Kinematics

- Numeric phase-space fixtures for regression tests
- Rational kinematic points for exact checks
- Massive spinor-helicity contexts and on-shell assumptions
- Optional finite-field evaluation hooks

## Compatibility

- Better expression import/export
- Stable text format for reconstructed rational terms
- Dimensional-regularization compatibility where appropriate
- Clear conventions for interop with SpinorHelicity4D-style notation and Antares-style stored terms
