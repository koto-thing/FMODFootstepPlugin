#pragma once

#include "DeterministicRandom.h"
#include "../UseCase/FootstepEvent.h"
#include <algorithm>

namespace Footstep::Domain {
    struct StepVariation {
        float forceScale = 1.0f;
        float timingScale = 1.0f;
        float frictionScale = 1.0f;
        float toeScale = 1.0f;
        float cadenceScale = 1.0f;
        float scuffAmount = 0.0f;
        bool toeAudible = true;
    };

    class NaturalStepVariation {
    private:
        struct FootProfile {
            float force = 1.0f;
            float timing = 1.0f;
            float friction = 1.0f;
        };

        DeterministicRandom mRandom;
        FootProfile mLeft;
        FootProfile mRight;
        float mForceState = 0.0f;
        float mTimingState = 0.0f;
        float mFrictionState = 0.0f;
        float mToeState = 0.0f;
        float mCadenceState = 0.0f;

        float Advance(float& state) {
            state = state * 0.78f + mRandom.NextSignedFloat() * 0.22f;
            return state;
        }

    public:
        explicit NaturalStepVariation(unsigned int seed = 1337u) : mRandom(seed) {
            Reset(seed);
        }

        void Reset(unsigned int seed) {
            mRandom.SetSeed(seed ^ 0x68bc21ebu);
            mLeft.force = 1.0f + mRandom.NextSignedFloat() * 0.040f;
            mLeft.timing = 1.0f + mRandom.NextSignedFloat() * 0.018f;
            mLeft.friction = 1.0f + mRandom.NextSignedFloat() * 0.100f;
            mRight.force = 1.0f + mRandom.NextSignedFloat() * 0.040f;
            mRight.timing = 1.0f + mRandom.NextSignedFloat() * 0.018f;
            mRight.friction = 1.0f + mRandom.NextSignedFloat() * 0.100f;
            mForceState = mTimingState = mFrictionState = mToeState = mCadenceState = 0.0f;
        }

        StepVariation Next(UseCase::Foot foot, UseCase::Gait gait,
            float variationAmount, float scuffChance) {
            const float amount = std::clamp(variationAmount, 0.0f, 1.0f);
            const FootProfile& profile = foot == UseCase::Foot::Left ? mLeft : mRight;
            StepVariation result;
            const float footForce = 1.0f + (profile.force - 1.0f) * amount;
            const float footTiming = 1.0f + (profile.timing - 1.0f) * amount;
            const float footFriction = 1.0f + (profile.friction - 1.0f) * amount;
            result.forceScale = footForce * (1.0f + Advance(mForceState) * 0.085f * amount);
            result.timingScale = footTiming * (1.0f + Advance(mTimingState) * 0.030f * amount);
            result.frictionScale = footFriction * (1.0f + Advance(mFrictionState) * 0.180f * amount);
            result.toeScale = 1.0f + Advance(mToeState) * 0.140f * amount;
            result.cadenceScale = 1.0f + Advance(mCadenceState) * 0.028f * amount;

            const float toeDropProbability = gait == UseCase::Gait::Walk ? 0.055f * amount : 0.015f * amount;
            result.toeAudible = mRandom.NextFloat() >= toeDropProbability;
            const float eventChance = std::clamp(scuffChance, 0.0f, 1.0f) * amount;
            if (gait == UseCase::Gait::Walk && mRandom.NextFloat() < eventChance) {
                result.scuffAmount = amount * (0.35f + 0.65f * mRandom.NextFloat());
            }
            return result;
        }
    };
}
