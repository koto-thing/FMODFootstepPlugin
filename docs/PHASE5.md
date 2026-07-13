# Phase 5 implementation

## Auto Gait and extended Pace

`Pace` now ranges from 0.0 to 2.0. Existing explicit gait behavior is preserved by default.

When `Auto Gait` is enabled:

- Pace 0.0-1.0: walking, from 0.85 to 0.38 seconds between adjacent steps
- Pace 1.0-2.0: running, from 0.36 to 0.16 seconds between adjacent steps

The gait transition is applied at the next step boundary. Running uses a shorter contact curve, a shorter heel-to-toe delay, and greater impact velocity. Explicit Walk, Run, and Jump modes still accept the original 0.0-1.0 range; values above 1.0 clamp to their fastest explicit setting.

## FMOD output integration

- `Pan Enable=false` is now the default and declares a mono DSP output for the FMOD Spatializer.
- `Pan Enable=true` declares stereo and retains alternating left/right foot panning for non-spatialized or first-person audition.
- The output format is reported during `FMOD_DSP_PROCESS_QUERY`.
- The DSP `shouldiprocess` callback stops processing while idle and resumes for Walk, Trigger Step, or a remaining contact/shoe/surface tail.

## Gain and parameter safety

- Volume gain remains smoothed over 10 ms.
- A transparent final soft knee starts at 0.92 and bounds output to ±1.0, including the +12 dB parameter setting.
- All public float and integer parameters are clamped in their FMOD setter callbacks.
- Setter/getter callbacks validate DSP state and output pointers.

## Offline validation

Use `--include-run` to add running output:

```powershell
.\x64\Release\FootstepOfflineRenderer.exe --include-run --output output\audio\phase5
.\x64\Release\FootstepOfflineRenderer.exe --full --include-run --output output\audio\phase5-full
```

The self-test compares automatic walking and running cadence, validates tail completion, and checks bounded output at +12 dB for 44.1, 48, and 96 kHz.
