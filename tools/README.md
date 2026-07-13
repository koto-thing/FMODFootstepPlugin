# Offline footstep renderer

Build the `FootstepOfflineRenderer` project, then run:

```powershell
.\x64\Release\FootstepOfflineRenderer.exe
```

The default quick matrix renders nine WAV files (three surfaces by three shoes) and `metrics.csv` to `output/audio/phase0`.

- `--full`: render pace and weight at three levels (81 WAV files)
- `--include-run`: append Auto Gait running renders (Pace 1.65, or 1.25/1.65/1.95 with `--full`)
- `--output PATH`: change the output directory
- `--steps N`: change the number of steps per file
- `--self-test`: only run determinism, finite-output, and peak-bound tests

All renders use a fixed seed. The CSV reports peak, RMS, crest factor, spectral centroid, tail duration, adjacent-step waveform correlation, and finite-value status. The self-test also covers shoe-layer separation and correlated automatic-gait variation.
