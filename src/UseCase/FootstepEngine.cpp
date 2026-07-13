#include "FootstepEngine.h"
#include "../Domain/StereoPanner.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Footstep::UseCase {

    FootstepEngine::FootstepEngine(float sampleRate, FMOD_DSP_STATE* dspState)
        : mSampleRate(sampleRate)
        , mDspState(dspState)
        , mIsWalking(false)
        , mTimeSinceLastStep(0.0f)
        , mStepInterval(0.6f)
        , mIsLeftFoot(false)
        , mPreviousTrigger(false)
        , mCurrentSeed(1337)
        , mSmoothedGain(1.0f)
        , mStepVariation(1337u)
        , mContactExciter(sampleRate)
        , mShoeSynthesizer(sampleRate)
        , mSurfaceSynthesizer(sampleRate)
    {
        Reset();
    }

    FootstepEngine::~FootstepEngine() {
    }

    void FootstepEngine::Reset() {
        mContactExciter.Reset();
        mShoeSynthesizer.Reset();
        mSurfaceSynthesizer.Reset();
        ApplySeed(mCurrentSeed);

        mTimeSinceLastStep = 999.0f;
        mIsWalking = false;
        mIsLeftFoot = false;
        mPreviousTrigger = false;
        mSmoothedGain = 1.0f;
    }

    void FootstepEngine::ApplySeed(int seed) {
        mCurrentSeed = seed;
        const auto unsignedSeed = static_cast<std::uint32_t>(seed);
        mStepVariation.Reset(unsignedSeed);
        mShoeSynthesizer.SetSeed(unsignedSeed);
        mSurfaceSynthesizer.SetSeed(unsignedSeed);
    }

    Gait FootstepEngine::ResolveGait(const FootstepParameters& params) const {
        if (params.autoGait)
            return params.pace > 1.0f ? Gait::Run : Gait::Walk;
        return static_cast<Gait>(std::clamp(params.gait, 0, 2));
    }

    float FootstepEngine::NormalizedPace(const FootstepParameters& params, Gait gait) const {
        if (params.autoGait && gait == Gait::Run)
            return std::clamp(params.pace - 1.0f, 0.0f, 1.0f);
        return std::clamp(params.pace, 0.0f, 1.0f);
    }

    float FootstepEngine::SoftLimit(float sample) {
        constexpr float knee = 0.92f;
        const float magnitude = std::abs(sample);
        if (magnitude <= knee) return sample;
        const float limited = knee + (1.0f - knee)
            * tanhf((magnitude - knee) / (1.0f - knee));
        return std::copysign(std::min(limited, 1.0f), sample);
    }

    float FootstepEngine::CalculateStepInterval(const FootstepParameters& params) const {
        const Gait gait = ResolveGait(params);
        const float pace = NormalizedPace(params, gait);
        switch (gait) {
        case Gait::Run:  return 0.36f - 0.20f * pace;
        case Gait::Jump: return 0.90f - 0.42f * pace;
        case Gait::Walk:
        default:         return 0.85f - 0.47f * pace;
        }
    }

    StepEvent FootstepEngine::MakeAutomaticEvent(const FootstepParameters& params) const {
        StepEvent event;
        event.foot = mIsLeftFoot ? Foot::Left : Foot::Right;
        event.gait = ResolveGait(params);
        const float pace = NormalizedPace(params, event.gait);
        if (event.gait == Gait::Run) event.impactVelocity = 1.02f + 0.42f * pace;
        else if (event.gait == Gait::Jump) event.impactVelocity = 1.15f + 0.45f * pace;
        else event.impactVelocity = 0.82f + 0.38f * pace;
        event.normalizedForce = 1.0f;
        event.tangentialVelocity = event.gait == Gait::Walk ? 0.20f : 0.12f;
        return event;
    }

    void FootstepEngine::TriggerStep(const StepEvent& event, const FootstepParameters& params) {
        if (params.variationSeed != mCurrentSeed) {
            ApplySeed(params.variationSeed);
        }

        const auto surface = static_cast<Domain::SurfaceType>(std::clamp(params.surfaceType, 0, 3));
        mSurfaceSynthesizer.SetSurface(surface);
        const Domain::StepVariation variation = mStepVariation.Next(event.foot, event.gait,
            params.variation, params.scuffChance);
        mContactExciter.Trigger(event, NormalizedPace(params, event.gait),
            std::clamp(params.weight, 0.0f, 1.0f),
            std::clamp(params.footLength, 0.0f, 1.0f),
            std::clamp(params.shoeType, 0, 2), variation);
        mShoeSynthesizer.Trigger(params.shoeType, surface, params.shoeDetail, variation);
        mSurfaceSynthesizer.TriggerStep(params.variation);
        mSurfaceSynthesizer.TriggerDetail(variation.scuffAmount * params.shoeDetail);
        mStepInterval = CalculateStepInterval(params) * variation.cadenceScale;
    }

    void FootstepEngine::Process(float* outputBuffer, int length, int channels, const FootstepParameters& params) {
        if (!outputBuffer || length <= 0 || channels <= 0) return;

        // Clear output buffer first
        std::fill(outputBuffer, outputBuffer + (length * channels), 0.0f);

        if (!mIsWalking) mStepInterval = CalculateStepInterval(params);
        if (params.variationSeed != mCurrentSeed) {
            ApplySeed(params.variationSeed);
        }
        mSurfaceSynthesizer.SetSurface(
            static_cast<Domain::SurfaceType>(std::clamp(params.surfaceType, 0, 3)));

        const bool manualTrigger = params.triggerStep && !mPreviousTrigger;
        mPreviousTrigger = params.triggerStep;
        if (manualTrigger) {
            mIsLeftFoot = !mIsLeftFoot;
            TriggerStep(MakeAutomaticEvent(params), params);
            if (params.walk) {
                mIsWalking = true;
                mTimeSinceLastStep = 0.0f;
            }
        }

        float dt = 1.0f / mSampleRate;
        const float targetGain = powf(10.0f, std::clamp(params.volumeDb, -80.0f, 12.0f) / 20.0f);
        const float gainSmoothing = 1.0f - expf(-1.0f / (0.010f * mSampleRate));
        for (int i = 0; i < length; ++i) {
            if (params.walk) {
                if (!mIsWalking) {
                    mIsWalking = true;
                    mTimeSinceLastStep = mStepInterval; // Force immediate step
                }
                
                mTimeSinceLastStep += dt;
                
                if (mTimeSinceLastStep >= mStepInterval) {
                    mTimeSinceLastStep = 0.0f;
                    mIsLeftFoot = !mIsLeftFoot;
                    TriggerStep(MakeAutomaticEvent(params), params);
                }
            } else {
                mTimeSinceLastStep += dt;
                if (mIsWalking && !mContactExciter.IsActive()
                    && mShoeSynthesizer.TailEnergy() < 0.0001f
                    && mSurfaceSynthesizer.TailEnergy() < 0.0001f)
                    mIsWalking = false;
            }

            const Domain::ContactFrame contact = mContactExciter.Process();
            const Domain::ShoeFrame shoe = mShoeSynthesizer.Process(contact);
            float monoMix = mSurfaceSynthesizer.Process(shoe.surfaceImpact, shoe.surfaceFriction)
                + shoe.directSound;
            monoMix = tanhf(monoMix);
            mSmoothedGain += (targetGain - mSmoothedGain) * gainSmoothing;
            monoMix = SoftLimit(monoMix * mSmoothedGain);

            // Stereo Output with panning
            float sampleL = monoMix * 0.707f;
            float sampleR = monoMix * 0.707f;

            if (params.panningEnabled) {
                // Alternate left/right foot pan
                float targetPan = mIsLeftFoot ? -params.panningWidth : params.panningWidth;
                Domain::StereoPanner::Pan(monoMix, targetPan, sampleL, sampleR);
            }

            if (channels == 1) {
                outputBuffer[i] = monoMix;
            } else if (channels == 2) {
                outputBuffer[i * 2]     = sampleL;
                outputBuffer[i * 2 + 1] = sampleR;
            } else {
                // Multi-channel fallback
                for (int c = 0; c < channels; ++c) {
                    outputBuffer[i * channels + c] = (c % 2 == 0) ? sampleL : sampleR;
                }
            }
        }
    }

    bool FootstepEngine::IsActive() const {
        return mIsWalking || mContactExciter.IsActive()
            || mShoeSynthesizer.TailEnergy() >= 0.0001f
            || mSurfaceSynthesizer.TailEnergy() >= 0.0001f;
    }
}
