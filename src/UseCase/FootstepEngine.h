#pragma once

#include "FootstepEvent.h"
#include "FootstepParameters.h"
#include "../Domain/ContactExciter.h"
#include "../Domain/ModalSurfaceSynthesizer.h"
#include "../Domain/ShoeSynthesizer.h"
#include "../Domain/StepVariation.h"
#include "fmod.h"
#include "fmod_dsp.h"

namespace Footstep::UseCase {
    class FootstepEngine {
    private:
        float mSampleRate;
        FMOD_DSP_STATE* mDspState;

        bool mIsWalking;
        float mTimeSinceLastStep;
        float mStepInterval;
        bool mIsLeftFoot;
        bool mPreviousTrigger;
        int mCurrentSeed;
        float mSmoothedGain;

        Domain::NaturalStepVariation mStepVariation;
        Domain::ContactExciter mContactExciter;
        Domain::ShoeSynthesizer mShoeSynthesizer;
        Domain::ModalSurfaceSynthesizer mSurfaceSynthesizer;

    public:
        FootstepEngine(float sampleRate, FMOD_DSP_STATE* dspState);
        ~FootstepEngine();

        void Reset();
        void Process(float* outputBuffer, int length, int channels, const FootstepParameters& params);
        void TriggerStep(const StepEvent& event, const FootstepParameters& params);
        bool IsActive() const;

    private:
        float CalculateStepInterval(const FootstepParameters& params) const;
        StepEvent MakeAutomaticEvent(const FootstepParameters& params) const;
        void ApplySeed(int seed);
        Gait ResolveGait(const FootstepParameters& params) const;
        float NormalizedPace(const FootstepParameters& params, Gait gait) const;
        static float SoftLimit(float sample);
    };
}
