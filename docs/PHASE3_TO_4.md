# Phase 3-4 implementation

## Shoe layer

`ShoeSynthesizer` now sits between the contact exciter and surface resonator. It separates floor excitation from shoe-local sound.

- Hard sole: efficient modal transmission, high-frequency heel/toe clicks, and deterministic micro-clicks
- Soft sole: damped floor transmission, low-frequency sole compression, and friction-driven squeak
- Barefoot: heel thud, forefoot slap, and band-limited skin friction

The interaction is surface-aware. Metal raises hard-click brightness, wood changes compression/squeak color, and barefoot slap changes on metal.

## Natural sequence variation

`NaturalStepVariation` maintains persistent left/right profiles and correlated state across steps. A fixed seed reproduces the complete sequence.

Per-step variables include:

- impact force
- heel-to-toe timing
- friction
- toe contribution and occasional omission
- cadence
- scuff/toe-slip details
- modal excitation balance without moving the surface resonant frequencies

`Variation=0` disables these differences. `Scuff Chance` is additionally scaled by Variation.

## Added FMOD controls

- `Variation`: strength of correlated gait and left/right differences
- `Scuff Chance`: chance of scuff, toe-slip, and wood detail events
- `Shoe Detail`: amount of local click, compression, squeak, slap, skin, and related detail layers

All Phase 0-2 and original parameter indexes remain unchanged; the new controls are appended.

## Validation

The offline self-test now also checks:

- distinct output from all three shoe submodels
- deterministic correlated variation state
- exact neutral values when Variation is zero
- automatic cadence variation
- automatic and manually triggered output invariance across DSP block sizes
- adjacent-step waveform correlation in `metrics.csv`
