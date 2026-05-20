# Roadmap

Spinach should grow by adding narrow, testable algebra layers instead of trying to become a full spinor-helicity system in one step.

## Near term

- Improve printing so expressions display in bracket notation
- Add a structured representation for spinor chains
- Add tests for chain placeholders and future chain expansion
- Add more amplitude-inspired rational expression fixtures
- Extend `to_mandelstam` to sums of bracket products and mixed-term amplitude patterns

## Algebra

- Schouten identities
- Momentum-conservation contexts
- Chain sorting and chain simplification
- Chain-to-spinor expansion
- Trace conversion
- Derivatives with respect to spinor variables

## Kinematics

- Numeric phase-space fixtures for regression tests
- Rational kinematic points for exact checks
- Massive spinor-helicity building blocks
- Optional finite-field evaluation hooks

## Compatibility

- Better expression import/export
- Stable text format for reconstructed rational terms
- Dimensional-regularization compatibility where appropriate
- Clear conventions for interop with SpinorHelicity4D-style notation and Antares-style stored terms
