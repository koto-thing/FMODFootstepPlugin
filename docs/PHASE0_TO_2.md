# Phase 0-2 implementation

## Signal path

1. `FootstepEngine` schedules an automatic step or receives a `StepEvent`.
2. `ContactExciter` creates one continuous heel-midstance-toe force curve.
3. The positive force slope excites a surface modal bank; contact force and tangential velocity drive friction noise.
4. `ModalSurfaceSynthesizer` renders Concrete, Wood, Metal, or Wet Gravel with independent frequency, gain, and T60 values per mode.
5. Output gain is smoothed before writing mono/stereo buffers.

The production API can call `FootstepEngine::TriggerStep`. The FMOD instrument also exposes `Trigger Step`, which triggers on a false-to-true transition. `Walk` remains available as an audition-oriented automatic sequencer.

## Added FMOD controls

The original seven parameter indexes are unchanged. New parameters are appended:

- `Trigger Step`: one-shot rising-edge trigger
- `Gait`: Walk, Run, or Jump
- `Foot Length`: scales contact duration and heel-toe timing
- `Surface`: Concrete, Wood, Metal, or Wet Gravel
- `Seed`: deterministic step-to-step variation

## Offline baseline renderer

Build `FootstepOfflineRenderer.vcxproj`, then run:

```powershell
.\x64\Release\FootstepOfflineRenderer.exe --self-test
.\x64\Release\FootstepOfflineRenderer.exe
.\x64\Release\FootstepOfflineRenderer.exe --full
```

The quick matrix renders 9 files. The full matrix renders 81 combinations of surface, shoe, pace, and weight. Generated audio is ignored by Git under `output/audio/`.

The self-test checks:

- identical output for identical seeds
- different output for different seeds
- identical output at DSP block sizes 64, 1024, and unchunked
- finite and bounded output for all 9 surface/shoe pairs
- finite and bounded output at 44.1, 48, and 96 kHz

## Current scope

Phase 0-2 provides solid surfaces and uses shoe type to control contact attack and brightness. Detailed shoe layers such as squeak, sole compression, barefoot skin slap, and micro-clicks remain Phase 3 work.
