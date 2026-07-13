#pragma once

#include "BiQuadFilter.h"
#include "DeterministicRandom.h"
#include "Envelope.h"
#include "NoiseGenerator.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Footstep::Domain {
    enum class SurfaceType : int {
        Concrete = 0,
        Wood = 1,
        Metal = 2,
        WetGravel = 3
    };

    struct ModalDefinition {
        float frequencyHz;
        float gain;
        float decaySeconds;
    };

    class DampedMode {
    private:
        float mCoefficient1 = 0.0f;
        float mCoefficient2 = 0.0f;
        float mGain = 0.0f;
        float mY1 = 0.0f;
        float mY2 = 0.0f;

    public:
        void Configure(const ModalDefinition& definition, float sampleRate) {
            const float frequency = std::clamp(definition.frequencyHz, 20.0f, sampleRate * 0.48f);
            const float decay = std::max(0.003f, definition.decaySeconds);
            // decaySeconds is T60: the time for a freely ringing mode to fall by 60 dB.
            const float radius = std::exp(std::log(0.001f) / (decay * sampleRate));
            const float omega = 2.0f * 3.14159265358979323846f * frequency / sampleRate;
            mCoefficient1 = 2.0f * radius * std::cos(omega);
            mCoefficient2 = -(radius * radius);
            // Normalize the impulse response so low-frequency modes do not become
            // disproportionately louder merely because sin(omega) is small.
            mGain = definition.gain * std::sin(omega);
        }

        float Process(float input) {
            float output = input * mGain + mCoefficient1 * mY1 + mCoefficient2 * mY2;
            if (!std::isfinite(output) || std::abs(output) < 1.0e-18f) output = 0.0f;
            mY2 = mY1;
            mY1 = output;
            return output;
        }

        void Reset() { mY1 = mY2 = 0.0f; }
        float Energy() const { return std::abs(mY1) + std::abs(mY2); }
    };

    class ModalSurfaceSynthesizer {
    private:
        static constexpr std::size_t MaxModes = 12;
        float mSampleRate;
        SurfaceType mSurface = SurfaceType::Concrete;
        std::array<DampedMode, MaxModes> mModes;
        std::size_t mModeCount = 0;
        BiQuadFilter mImpactNoiseFilter;
        BiQuadFilter mFrictionFilter;
        BiQuadFilter mCreakFilter;
        DecayEnvelope mCreakEnvelope;
        NoiseGenerator mNoise;
        DeterministicRandom mRandom;
        std::array<float, MaxModes> mModeExcitationScale {};
        float mOutputGain = 0.1f;
        float mImpactNoiseGain = 0.04f;
        float mFrictionGain = 0.03f;

        void ConfigureModes(const ModalDefinition* definitions, std::size_t count) {
            mModeCount = std::min(count, MaxModes);
            for (std::size_t i = 0; i < mModeCount; ++i) {
                mModes[i].Configure(definitions[i], mSampleRate);
            }
            for (std::size_t i = mModeCount; i < MaxModes; ++i) mModes[i].Reset();
        }

    public:
        explicit ModalSurfaceSynthesizer(float sampleRate)
            : mSampleRate(sampleRate), mRandom(0x7f4a7c15u) {
            mModeExcitationScale.fill(1.0f);
            mCreakEnvelope.SetDecayTime(0.11f, mSampleRate);
            SetSurface(SurfaceType::Concrete, true);
        }

        void SetSeed(unsigned int seed) {
            mNoise.SetSeed(seed ^ 0xa511e9b3u);
            mRandom.SetSeed(seed ^ 0x7f4a7c15u);
            mModeExcitationScale.fill(1.0f);
        }

        void SetSurface(SurfaceType surface, bool force = false) {
            if (!force && surface == mSurface) return;
            mSurface = surface;
            for (auto& mode : mModes) mode.Reset();
            mImpactNoiseFilter.Reset();
            mFrictionFilter.Reset();
            mCreakFilter.Reset();
            mCreakEnvelope.Reset();
            mModeExcitationScale.fill(1.0f);

            static constexpr ModalDefinition concrete[] = {
                { 92.0f, 0.030f, 0.100f }, { 137.0f, 0.026f, 0.090f },
                { 219.0f, 0.021f, 0.075f }, { 337.0f, 0.017f, 0.062f },
                { 512.0f, 0.013f, 0.050f }, { 785.0f, 0.010f, 0.040f },
                { 1210.0f, 0.007f, 0.030f }, { 1880.0f, 0.004f, 0.022f }
            };
            static constexpr ModalDefinition wood[] = {
                { 74.0f, 0.034f, 0.210f }, { 111.0f, 0.029f, 0.180f },
                { 168.0f, 0.025f, 0.150f }, { 254.0f, 0.020f, 0.120f },
                { 386.0f, 0.015f, 0.095f }, { 583.0f, 0.011f, 0.070f },
                { 876.0f, 0.007f, 0.050f }, { 1330.0f, 0.004f, 0.035f }
            };
            static constexpr ModalDefinition metal[] = {
                { 176.0f, 0.018f, 0.520f }, { 307.0f, 0.016f, 0.460f },
                { 493.0f, 0.014f, 0.390f }, { 811.0f, 0.012f, 0.320f },
                { 1277.0f, 0.010f, 0.260f }, { 1961.0f, 0.008f, 0.200f },
                { 2927.0f, 0.006f, 0.145f }, { 4217.0f, 0.004f, 0.100f }
            };
            static constexpr ModalDefinition wetGravel[] = {
                { 68.0f, 0.024f, 0.080f }, { 104.0f, 0.021f, 0.070f },
                { 159.0f, 0.018f, 0.060f }, { 243.0f, 0.016f, 0.050f },
                { 372.0f, 0.014f, 0.042f }, { 568.0f, 0.012f, 0.034f },
                { 870.0f, 0.010f, 0.027f }, { 1320.0f, 0.008f, 0.022f },
                { 2050.0f, 0.006f, 0.017f }, { 3180.0f, 0.004f, 0.013f }
            };

            switch (mSurface) {
            case SurfaceType::Wood:
                ConfigureModes(wood, std::size(wood));
                mImpactNoiseFilter.SetBandPass(1150.0f, 0.75f, mSampleRate);
                mFrictionFilter.SetBandPass(1450.0f, 0.85f, mSampleRate);
                mCreakFilter.SetBandPass(720.0f, 5.0f, mSampleRate);
                mOutputGain = 1.15f;
                mImpactNoiseGain = 0.035f;
                mFrictionGain = 0.038f;
                break;
            case SurfaceType::Metal:
                ConfigureModes(metal, std::size(metal));
                mImpactNoiseFilter.SetHighPass(2600.0f, 0.75f, mSampleRate);
                mFrictionFilter.SetBandPass(2300.0f, 1.0f, mSampleRate);
                mOutputGain = 0.90f;
                mImpactNoiseGain = 0.025f;
                mFrictionGain = 0.018f;
                break;
            case SurfaceType::WetGravel:
                ConfigureModes(wetGravel, std::size(wetGravel));
                mImpactNoiseFilter.SetBandPass(1250.0f, 0.55f, mSampleRate);
                mFrictionFilter.SetBandPass(720.0f, 0.65f, mSampleRate);
                mCreakFilter.SetBandPass(410.0f, 1.4f, mSampleRate);
                mOutputGain = 1.05f;
                mImpactNoiseGain = 0.072f;
                mFrictionGain = 0.070f;
                break;
            case SurfaceType::Concrete:
            default:
                ConfigureModes(concrete, std::size(concrete));
                mImpactNoiseFilter.SetBandPass(1800.0f, 0.75f, mSampleRate);
                mFrictionFilter.SetBandPass(1650.0f, 0.9f, mSampleRate);
                mOutputGain = 1.30f;
                mImpactNoiseGain = 0.045f;
                mFrictionGain = 0.030f;
                break;
            }
        }

        void TriggerDetail(float amount) {
            if (mSurface == SurfaceType::Wood && amount > 0.0f) {
                mCreakEnvelope.SetDecayTime(0.075f + 0.095f * amount, mSampleRate);
                mCreakEnvelope.Trigger(std::clamp(amount, 0.0f, 1.0f));
            } else if (mSurface == SurfaceType::WetGravel && amount > 0.0f) {
                mCreakEnvelope.SetDecayTime(0.040f + 0.085f * amount, mSampleRate);
                mCreakEnvelope.Trigger(std::clamp(amount * 0.85f, 0.0f, 1.0f));
            }
        }

        void TriggerStep(float variationAmount) {
            const float amount = std::clamp(variationAmount, 0.0f, 1.0f);
            for (std::size_t i = 0; i < mModeCount; ++i) {
                const float target = 1.0f + mRandom.NextSignedFloat() * 0.32f * amount;
                mModeExcitationScale[i] = mModeExcitationScale[i] * 0.48f + target * 0.52f;
            }
        }

        float Process(float impact, float friction) {
            float modal = 0.0f;
            for (std::size_t i = 0; i < mModeCount; ++i)
                modal += mModes[i].Process(impact * mModeExcitationScale[i]);

            const float noise = mNoise.Process();
            const float attackNoise = mImpactNoiseFilter.Process(noise * impact) * mImpactNoiseGain;
            const float frictionNoise = mFrictionFilter.Process(noise * friction) * mFrictionGain;
            const float creak = mCreakFilter.Process(noise * mCreakEnvelope.Process()) * 0.032f;
            return modal * mOutputGain + attackNoise + frictionNoise + creak;
        }

        float TailEnergy() const {
            float energy = 0.0f;
            for (std::size_t i = 0; i < mModeCount; ++i) energy += mModes[i].Energy();
            return energy * mOutputGain + mCreakEnvelope.GetValue();
        }

        void Reset() {
            for (auto& mode : mModes) mode.Reset();
            mImpactNoiseFilter.Reset();
            mFrictionFilter.Reset();
            mCreakFilter.Reset();
            mCreakEnvelope.Reset();
            mNoise.Reset();
            mModeExcitationScale.fill(1.0f);
        }
    };
}
