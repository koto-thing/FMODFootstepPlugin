#include "../src/UseCase/FootstepEngine.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    constexpr int SampleRate = 48000;
    constexpr float Pi = 3.14159265358979323846f;

    struct Metrics {
        float peak = 0.0f;
        float rms = 0.0f;
        float crestDb = 0.0f;
        float spectralCentroidHz = 0.0f;
        float tailSeconds = 0.0f;
        float adjacentStepCorrelation = 0.0f;
        bool finite = true;
    };

    struct RenderCase {
        int surface;
        int shoe;
        float pace;
        float weight;
        int seed;
    };

    float StepInterval(float pace) {
        if (pace > 1.0f) return 0.36f - 0.20f * std::clamp(pace - 1.0f, 0.0f, 1.0f);
        return 0.85f - 0.47f * std::clamp(pace, 0.0f, 1.0f);
    }

    std::vector<float> Render(const RenderCase& renderCase, int stepCount, int blockSize = 0) {
        Footstep::UseCase::FootstepParameters params;
        params.walk = false;
        params.panningEnabled = false;
        params.pace = renderCase.pace;
        params.autoGait = true;
        params.weight = renderCase.weight;
        params.shoeType = renderCase.shoe;
        params.surfaceType = renderCase.surface;
        params.footLength = 0.5f;
        params.variationSeed = renderCase.seed;
        params.volumeDb = 0.0f;

        Footstep::UseCase::FootstepEngine engine(static_cast<float>(SampleRate), nullptr);
        const int intervalSamples = static_cast<int>(StepInterval(params.pace) * SampleRate);
        const int totalSamples = intervalSamples * std::max(1, stepCount - 1) + SampleRate * 2;
        std::vector<float> output(static_cast<std::size_t>(totalSamples), 0.0f);
        const auto processRange = [&](int start, int count) {
            int processed = 0;
            while (processed < count) {
                const int block = blockSize > 0 ? std::min(blockSize, count - processed) : count - processed;
                engine.Process(output.data() + start + processed, block, 1, params);
                processed += block;
            }
        };

        int cursor = 0;
        for (int step = 0; step < stepCount; ++step) {
            const int triggerSample = step * intervalSamples;
            if (triggerSample > cursor) {
                processRange(cursor, triggerSample - cursor);
                cursor = triggerSample;
            }

            Footstep::UseCase::StepEvent event;
            event.foot = (step & 1) == 0 ? Footstep::UseCase::Foot::Left : Footstep::UseCase::Foot::Right;
            const float normalizedPace = params.pace > 1.0f
                ? std::clamp(params.pace - 1.0f, 0.0f, 1.0f)
                : std::clamp(params.pace, 0.0f, 1.0f);
            event.gait = params.pace > 1.0f ? Footstep::UseCase::Gait::Run : Footstep::UseCase::Gait::Walk;
            event.impactVelocity = event.gait == Footstep::UseCase::Gait::Run
                ? 1.02f + 0.42f * normalizedPace
                : 0.82f + 0.38f * normalizedPace;
            event.normalizedForce = 1.0f;
            event.tangentialVelocity = 0.20f;
            engine.TriggerStep(event, params);
        }
        if (cursor < totalSamples) processRange(cursor, totalSamples - cursor);
        return output;
    }

    std::vector<float> RenderAutomatic(const RenderCase& renderCase, float durationSeconds,
        int blockSize, float variationAmount) {
        Footstep::UseCase::FootstepParameters params;
        params.walk = true;
        params.panningEnabled = false;
        params.pace = renderCase.pace;
        params.autoGait = true;
        params.weight = renderCase.weight;
        params.shoeType = renderCase.shoe;
        params.surfaceType = renderCase.surface;
        params.variationSeed = renderCase.seed;
        params.variation = variationAmount;
        params.scuffChance = 0.20f;

        Footstep::UseCase::FootstepEngine engine(static_cast<float>(SampleRate), nullptr);
        const int totalSamples = static_cast<int>(durationSeconds * SampleRate);
        std::vector<float> output(static_cast<std::size_t>(totalSamples), 0.0f);
        for (int cursor = 0; cursor < totalSamples; cursor += blockSize) {
            engine.Process(output.data() + cursor, std::min(blockSize, totalSamples - cursor), 1, params);
        }
        return output;
    }

    std::vector<int> DetectStepOnsets(const std::vector<float>& samples) {
        float peak = 0.0f;
        for (const float sample : samples) peak = std::max(peak, std::abs(sample));
        const float threshold = peak * 0.22f;
        const int refractorySamples = static_cast<int>(0.25f * SampleRate);
        std::vector<int> onsets;
        for (int i = 1; i < static_cast<int>(samples.size()); ++i) {
            if (std::abs(samples[i]) >= threshold && std::abs(samples[i - 1]) < threshold) {
                if (onsets.empty() || i - onsets.back() >= refractorySamples) onsets.push_back(i);
            }
        }
        return onsets;
    }

    void Fft(std::vector<std::complex<float>>& values) {
        const std::size_t count = values.size();
        for (std::size_t i = 1, j = 0; i < count; ++i) {
            std::size_t bit = count >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(values[i], values[j]);
        }
        for (std::size_t length = 2; length <= count; length <<= 1) {
            const float angle = -2.0f * Pi / static_cast<float>(length);
            const std::complex<float> root(std::cos(angle), std::sin(angle));
            for (std::size_t start = 0; start < count; start += length) {
                std::complex<float> factor(1.0f, 0.0f);
                for (std::size_t offset = 0; offset < length / 2; ++offset) {
                    const auto even = values[start + offset];
                    const auto odd = values[start + offset + length / 2] * factor;
                    values[start + offset] = even + odd;
                    values[start + offset + length / 2] = even - odd;
                    factor *= root;
                }
            }
        }
    }

    float SpectralCentroid(const std::vector<float>& samples) {
        constexpr std::size_t WindowSize = 4096;
        constexpr std::size_t HopSize = 2048;
        if (samples.size() < WindowSize) return 0.0f;

        double weightedFrequency = 0.0;
        double totalMagnitude = 0.0;
        std::vector<std::complex<float>> spectrum(WindowSize);
        for (std::size_t start = 0; start + WindowSize <= samples.size(); start += HopSize) {
            double windowEnergy = 0.0;
            for (std::size_t i = 0; i < WindowSize; ++i) {
                const float window = 0.5f - 0.5f * std::cos(2.0f * Pi * static_cast<float>(i) / static_cast<float>(WindowSize - 1));
                const float value = samples[start + i] * window;
                spectrum[i] = { value, 0.0f };
                windowEnergy += static_cast<double>(value) * value;
            }
            if (windowEnergy < 1.0e-10) continue;
            Fft(spectrum);
            for (std::size_t bin = 1; bin < WindowSize / 2; ++bin) {
                const double magnitude = std::abs(spectrum[bin]);
                const double frequency = static_cast<double>(bin) * SampleRate / WindowSize;
                weightedFrequency += frequency * magnitude;
                totalMagnitude += magnitude;
            }
        }
        return totalMagnitude > 0.0 ? static_cast<float>(weightedFrequency / totalMagnitude) : 0.0f;
    }

    Metrics Analyze(const std::vector<float>& samples, int stepCount, float interval) {
        Metrics metrics;
        double sumSquares = 0.0;
        for (const float sample : samples) {
            metrics.finite = metrics.finite && std::isfinite(sample);
            metrics.peak = std::max(metrics.peak, std::abs(sample));
            sumSquares += static_cast<double>(sample) * sample;
        }
        metrics.rms = std::sqrt(static_cast<float>(sumSquares / std::max<std::size_t>(1, samples.size())));
        metrics.crestDb = metrics.rms > 0.0f ? 20.0f * std::log10(metrics.peak / metrics.rms) : 0.0f;
        metrics.spectralCentroidHz = SpectralCentroid(samples);

        const float threshold = std::max(1.0e-6f, metrics.peak * 0.001f);
        std::size_t lastActive = 0;
        for (std::size_t i = 0; i < samples.size(); ++i) {
            if (std::abs(samples[i]) >= threshold) lastActive = i;
        }
        const float lastTrigger = std::max(0, stepCount - 1) * interval;
        metrics.tailSeconds = std::max(0.0f, static_cast<float>(lastActive) / SampleRate - lastTrigger);

        const int intervalSamples = static_cast<int>(interval * SampleRate);
        const int windowSamples = static_cast<int>(0.22f * SampleRate);
        double correlationSum = 0.0;
        int correlationCount = 0;
        for (int step = 0; step + 1 < stepCount; ++step) {
            const std::size_t firstStart = static_cast<std::size_t>(step * intervalSamples);
            const std::size_t secondStart = static_cast<std::size_t>((step + 1) * intervalSamples);
            if (secondStart + windowSamples > samples.size()) break;
            double dot = 0.0;
            double firstEnergy = 0.0;
            double secondEnergy = 0.0;
            for (int i = 0; i < windowSamples; ++i) {
                const double firstValue = samples[firstStart + i];
                const double secondValue = samples[secondStart + i];
                dot += firstValue * secondValue;
                firstEnergy += firstValue * firstValue;
                secondEnergy += secondValue * secondValue;
            }
            if (firstEnergy > 1.0e-12 && secondEnergy > 1.0e-12) {
                correlationSum += dot / std::sqrt(firstEnergy * secondEnergy);
                ++correlationCount;
            }
        }
        metrics.adjacentStepCorrelation = correlationCount > 0
            ? static_cast<float>(correlationSum / correlationCount) : 0.0f;
        return metrics;
    }

    template <typename T>
    void WriteLittleEndian(std::ofstream& stream, T value) {
        stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }

    void WriteWav(const std::filesystem::path& path, const std::vector<float>& samples) {
        std::ofstream stream(path, std::ios::binary);
        if (!stream) throw std::runtime_error("Could not open WAV output: " + path.string());
        const std::uint16_t channels = 1;
        const std::uint16_t bitsPerSample = 16;
        const std::uint32_t dataBytes = static_cast<std::uint32_t>(samples.size() * sizeof(std::int16_t));
        const std::uint32_t byteRate = SampleRate * channels * bitsPerSample / 8;
        const std::uint16_t blockAlign = channels * bitsPerSample / 8;

        stream.write("RIFF", 4); WriteLittleEndian(stream, 36u + dataBytes);
        stream.write("WAVEfmt ", 8); WriteLittleEndian(stream, 16u);
        WriteLittleEndian(stream, static_cast<std::uint16_t>(1));
        WriteLittleEndian(stream, channels); WriteLittleEndian(stream, static_cast<std::uint32_t>(SampleRate));
        WriteLittleEndian(stream, byteRate); WriteLittleEndian(stream, blockAlign); WriteLittleEndian(stream, bitsPerSample);
        stream.write("data", 4); WriteLittleEndian(stream, dataBytes);
        for (const float sample : samples) {
            const float limited = std::clamp(sample, -1.0f, 1.0f);
            const auto pcm = static_cast<std::int16_t>(std::lrint(limited * 32767.0f));
            WriteLittleEndian(stream, pcm);
        }
    }

    std::string CaseName(const RenderCase& renderCase) {
        static constexpr const char* surfaces[] = { "concrete", "wood", "metal", "wet_gravel" };
        static constexpr const char* shoes[] = { "hard", "soft", "barefoot" };
        const int pacePercent = static_cast<int>(std::round(renderCase.pace * 100.0f));
        const int weightPercent = static_cast<int>(std::round(renderCase.weight * 100.0f));
        return std::string(surfaces[renderCase.surface]) + "_" + shoes[renderCase.shoe]
            + "_p" + std::to_string(pacePercent) + "_w" + std::to_string(weightPercent)
            + "_s" + std::to_string(renderCase.seed);
    }

    bool SelfTest() {
        const RenderCase base { 0, 0, 0.5f, 0.5f, 1337 };
        const auto first = Render(base, 4);
        const auto second = Render(base, 4);
        if (first != second) {
            std::cerr << "FAIL: identical seeds did not render identically\n";
            return false;
        }
        if (first != Render(base, 4, 64) || first != Render(base, 4, 1024)) {
            std::cerr << "FAIL: render changed with DSP block size\n";
            return false;
        }
        const auto automatic64 = RenderAutomatic(base, 6.0f, 64, 1.0f);
        const auto automatic1024 = RenderAutomatic(base, 6.0f, 1024, 1.0f);
        if (automatic64 != automatic1024) {
            std::cerr << "FAIL: automatic gait changed with DSP block size\n";
            return false;
        }
        const auto onsets = DetectStepOnsets(automatic64);
        if (onsets.size() < 6) {
            std::cerr << "FAIL: automatic gait produced too few detectable steps\n";
            return false;
        }
        int minimumInterval = SampleRate * 10;
        int maximumInterval = 0;
        for (std::size_t i = 1; i < onsets.size(); ++i) {
            const int interval = onsets[i] - onsets[i - 1];
            minimumInterval = std::min(minimumInterval, interval);
            maximumInterval = std::max(maximumInterval, interval);
        }
        if (maximumInterval - minimumInterval < 4) {
            std::cerr << "FAIL: automatic cadence variation was not scheduled\n";
            return false;
        }
        RenderCase runCase = base;
        runCase.pace = 1.65f;
        const auto runAutomatic = RenderAutomatic(runCase, 4.0f, 64, 1.0f);
        const auto runOnsets = DetectStepOnsets(runAutomatic);
        if (runOnsets.size() < 10) {
            std::cerr << "FAIL: Auto Gait run produced too few detectable steps\n";
            return false;
        }
        const float walkMeanInterval = onsets.size() > 1
            ? static_cast<float>(onsets.back() - onsets.front()) / static_cast<float>(onsets.size() - 1)
            : 0.0f;
        const float runMeanInterval = runOnsets.size() > 1
            ? static_cast<float>(runOnsets.back() - runOnsets.front()) / static_cast<float>(runOnsets.size() - 1)
            : 0.0f;
        if (runMeanInterval <= 0.0f || runMeanInterval >= walkMeanInterval * 0.65f) {
            std::cerr << "FAIL: Auto Gait run cadence did not exceed walking cadence\n";
            return false;
        }
        RenderCase changed = base;
        changed.seed = 1338;
        if (first == Render(changed, 4)) {
            std::cerr << "FAIL: different seeds rendered identically\n";
            return false;
        }
        RenderCase softShoe = base;
        softShoe.shoe = 1;
        RenderCase barefoot = base;
        barefoot.shoe = 2;
        const auto softRender = Render(softShoe, 4);
        const auto barefootRender = Render(barefoot, 4);
        if (first == softRender || first == barefootRender || softRender == barefootRender) {
            std::cerr << "FAIL: shoe submodels rendered identically\n";
            return false;
        }
        Footstep::Domain::NaturalStepVariation variationA(4242u);
        Footstep::Domain::NaturalStepVariation variationB(4242u);
        float minimumCadence = 10.0f;
        float maximumCadence = -10.0f;
        for (int step = 0; step < 16; ++step) {
            const auto foot = (step & 1) == 0 ? Footstep::UseCase::Foot::Left : Footstep::UseCase::Foot::Right;
            const auto a = variationA.Next(foot, Footstep::UseCase::Gait::Walk, 1.0f, 0.25f);
            const auto b = variationB.Next(foot, Footstep::UseCase::Gait::Walk, 1.0f, 0.25f);
            if (a.forceScale != b.forceScale || a.timingScale != b.timingScale
                || a.cadenceScale != b.cadenceScale || a.scuffAmount != b.scuffAmount
                || a.toeAudible != b.toeAudible) {
                std::cerr << "FAIL: natural variation state is not deterministic\n";
                return false;
            }
            minimumCadence = std::min(minimumCadence, a.cadenceScale);
            maximumCadence = std::max(maximumCadence, a.cadenceScale);
        }
        if (maximumCadence - minimumCadence < 0.0001f) {
            std::cerr << "FAIL: correlated cadence variation did not evolve\n";
            return false;
        }
        Footstep::Domain::NaturalStepVariation disabledVariation(4242u);
        for (int step = 0; step < 8; ++step) {
            const auto value = disabledVariation.Next(Footstep::UseCase::Foot::Left,
                Footstep::UseCase::Gait::Walk, 0.0f, 1.0f);
            if (value.forceScale != 1.0f || value.timingScale != 1.0f
                || value.frictionScale != 1.0f || value.toeScale != 1.0f
                || value.cadenceScale != 1.0f || value.scuffAmount != 0.0f || !value.toeAudible) {
                std::cerr << "FAIL: Variation=0 did not disable natural variation\n";
                return false;
            }
        }
        for (int surface = 0; surface < 4; ++surface) {
            for (int shoe = 0; shoe < 3; ++shoe) {
                RenderCase test { surface, shoe, 0.75f, 1.0f, 42 };
                const Metrics metrics = Analyze(Render(test, 5), 5, StepInterval(test.pace));
                if (!metrics.finite || metrics.peak <= 1.0e-5f || metrics.peak > 1.001f) {
                    std::cerr << "FAIL: invalid render for surface=" << surface << " shoe=" << shoe
                              << " peak=" << metrics.peak << "\n";
                    return false;
                }
            }
        }
        for (const int sampleRate : { 44100, 48000, 96000 }) {
            Footstep::UseCase::FootstepParameters params;
            params.panningEnabled = false;
            params.volumeDb = 12.0f;
            Footstep::UseCase::FootstepEngine engine(static_cast<float>(sampleRate), nullptr);
            Footstep::UseCase::StepEvent event;
            engine.TriggerStep(event, params);
            std::vector<float> samples(static_cast<std::size_t>(sampleRate), 0.0f);
            for (int cursor = 0; cursor < sampleRate; cursor += 127) {
                engine.Process(samples.data() + cursor, std::min(127, sampleRate - cursor), 1, params);
            }
            float peak = 0.0f;
            for (const float sample : samples) {
                if (!std::isfinite(sample)) {
                    std::cerr << "FAIL: non-finite sample at " << sampleRate << " Hz\n";
                    return false;
                }
                peak = std::max(peak, std::abs(sample));
            }
            if (peak <= 1.0e-5f || peak > 1.001f || engine.IsActive()) {
                std::cerr << "FAIL: invalid peak at " << sampleRate << " Hz: " << peak << "\n";
                return false;
            }
        }
        std::cout << "PASS: deterministic shoe layers, correlated gait variation, and Auto Gait walk/run; block-invariant, finite, bounded renders at 44.1/48/96 kHz\n";
        return true;
    }
}

int main(int argc, char** argv) {
    try {
        std::filesystem::path outputDirectory = "output/audio/phase0";
        int stepCount = 6;
        bool fullMatrix = false;
        bool includeRun = false;
        bool selfTestOnly = false;
        for (int i = 1; i < argc; ++i) {
            const std::string argument = argv[i];
            if (argument == "--full") fullMatrix = true;
            else if (argument == "--include-run") includeRun = true;
            else if (argument == "--self-test") selfTestOnly = true;
            else if (argument == "--output" && i + 1 < argc) outputDirectory = argv[++i];
            else if (argument == "--steps" && i + 1 < argc) stepCount = std::max(1, std::stoi(argv[++i]));
            else if (argument == "--help") {
                std::cout << "OfflineRenderer [--full] [--include-run] [--output PATH] [--steps N] [--self-test]\n";
                return 0;
            }
        }

        if (!SelfTest()) return 1;
        if (selfTestOnly) return 0;
        std::filesystem::create_directories(outputDirectory);
        std::ofstream csv(outputDirectory / "metrics.csv");
        csv << "file,gait,surface,shoe,pace,weight,seed,peak,rms,crest_db,spectral_centroid_hz,tail_seconds,adjacent_step_correlation,finite\n";

        std::vector<float> paces = fullMatrix ? std::vector<float>{ 0.15f, 0.55f, 0.95f } : std::vector<float>{ 0.55f };
        if (includeRun) {
            if (fullMatrix) paces.insert(paces.end(), { 1.25f, 1.65f, 1.95f });
            else paces.push_back(1.65f);
        }
        const std::vector<float> weights = fullMatrix ? std::vector<float>{ 0.15f, 0.50f, 0.90f } : std::vector<float>{ 0.50f };
        int rendered = 0;
        for (int surface = 0; surface < 4; ++surface) {
            for (int shoe = 0; shoe < 3; ++shoe) {
                for (const float pace : paces) {
                    for (const float weight : weights) {
                        const RenderCase renderCase { surface, shoe, pace, weight, 1337 };
                        const auto samples = Render(renderCase, stepCount);
                        const Metrics metrics = Analyze(samples, stepCount, StepInterval(pace));
                        const std::string name = CaseName(renderCase);
                        WriteWav(outputDirectory / (name + ".wav"), samples);
                        csv << name << ".wav," << (pace > 1.0f ? "run" : "walk") << ','
                            << surface << ',' << shoe << ',' << pace << ',' << weight << ','
                            << renderCase.seed << ',' << metrics.peak << ',' << metrics.rms << ',' << metrics.crestDb << ','
                            << metrics.spectralCentroidHz << ',' << metrics.tailSeconds << ','
                            << metrics.adjacentStepCorrelation << ',' << (metrics.finite ? 1 : 0) << '\n';
                        ++rendered;
                    }
                }
            }
        }
        std::cout << "Rendered " << rendered << " WAV files to " << outputDirectory.string() << "\n";
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "ERROR: " << exception.what() << '\n';
        return 1;
    }
}
