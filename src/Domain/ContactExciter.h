#pragma once

#include "DeterministicRandom.h"
#include "StepVariation.h"
#include "../UseCase/FootstepEvent.h"
#include <algorithm>
#include <cmath>

namespace Footstep::Domain {
    struct ContactFrame {
        float normalForce = 0.0f;
        float impact = 0.0f;
        float heelImpact = 0.0f;
        float toeImpact = 0.0f;
        float friction = 0.0f;
        bool active = false;
    };

    class ContactExciter {
    private:
        float mSampleRate;
        float mPosition = 0.0f;
        float mAttackEnd = 1.0f;
        float mMidTime = 2.0f;
        float mToeTime = 3.0f;
        float mReleaseTime = 4.0f;
        float mHeelPeak = 1.0f;
        float mMidLevel = 0.3f;
        float mToePeak = 0.7f;
        float mTangentialVelocity = 0.2f;
        float mPreviousForce = 0.0f;
        float mDerivativeGain = 64.0f;
        bool mActive = false;

        static float SmoothStep(float x) {
            x = std::clamp(x, 0.0f, 1.0f);
            return x * x * (3.0f - 2.0f * x);
        }

        static float Segment(float position, float start, float end, float from, float to) {
            if (end <= start) return to;
            const float phase = SmoothStep((position - start) / (end - start));
            return from + (to - from) * phase;
        }

    public:
        explicit ContactExciter(float sampleRate) : mSampleRate(sampleRate) { }

        void Reset() {
            mPosition = 0.0f;
            mPreviousForce = 0.0f;
            mActive = false;
        }

        void Trigger(const UseCase::StepEvent& event, float pace, float weight,
            float footLength, int shoeType, const StepVariation& variation) {
            const float forceVariation = variation.forceScale;
            const float timingVariation = variation.timingScale;
            const float shoeAttackScale = shoeType == 0 ? 0.65f : (shoeType == 1 ? 1.65f : 1.15f);
            const float bodyForce = 0.72f + 0.55f * std::clamp(weight, 0.0f, 1.0f);
            const float inputForce = std::clamp(event.normalizedForce, 0.05f, 2.0f);
            const float inputVelocity = std::clamp(event.impactVelocity, 0.05f, 2.0f);
            const float lengthScale = 0.88f + 0.24f * std::clamp(footLength, 0.0f, 1.0f);

            float attackSeconds = 0.004f;
            float toeSeconds = 0.115f;
            float releaseSeconds = 0.165f;
            float heelRatio = 1.0f;
            float toeRatio = 0.72f;
            float midRatio = 0.31f;

            switch (event.gait) {
            case UseCase::Gait::Run:
                attackSeconds = 0.0025f;
                toeSeconds = 0.032f - 0.010f * pace;
                releaseSeconds = toeSeconds + 0.035f;
                heelRatio = 1.15f;
                toeRatio = 0.92f;
                midRatio = 0.48f;
                break;
            case UseCase::Gait::Jump:
                attackSeconds = 0.002f;
                toeSeconds = 0.012f;
                releaseSeconds = 0.085f;
                heelRatio = 1.35f;
                toeRatio = 1.18f;
                midRatio = 0.72f;
                break;
            case UseCase::Gait::Walk:
            default:
                toeSeconds = (0.145f - 0.082f * pace) * lengthScale;
                releaseSeconds = toeSeconds + (0.048f - 0.012f * pace);
                break;
            }

            attackSeconds *= shoeAttackScale * timingVariation;
            toeSeconds *= timingVariation;
            releaseSeconds *= timingVariation;

            const float peak = bodyForce * inputForce * inputVelocity * forceVariation;
            mAttackEnd = std::max(1.0f, attackSeconds * mSampleRate);
            mToeTime = std::max(mAttackEnd + 2.0f, toeSeconds * mSampleRate);
            mMidTime = mAttackEnd + (mToeTime - mAttackEnd) * 0.48f;
            mReleaseTime = std::max(mToeTime + 2.0f, releaseSeconds * mSampleRate);
            mHeelPeak = peak * heelRatio;
            mMidLevel = peak * midRatio;
            mToePeak = variation.toeAudible ? peak * toeRatio * variation.toeScale : mMidLevel * 0.82f;
            mTangentialVelocity = std::clamp(event.tangentialVelocity * variation.frictionScale, 0.0f, 2.0f);
            mDerivativeGain = shoeType == 0 ? 72.0f : (shoeType == 1 ? 38.0f : 48.0f);
            mPosition = 0.0f;
            mPreviousForce = 0.0f;
            mActive = true;
        }

        ContactFrame Process() {
            if (!mActive) return {};

            float force = 0.0f;
            if (mPosition < mAttackEnd) {
                force = Segment(mPosition, 0.0f, mAttackEnd, 0.0f, mHeelPeak);
            } else if (mPosition < mMidTime) {
                force = Segment(mPosition, mAttackEnd, mMidTime, mHeelPeak, mMidLevel);
            } else if (mPosition < mToeTime) {
                force = Segment(mPosition, mMidTime, mToeTime, mMidLevel, mToePeak);
            } else if (mPosition < mReleaseTime) {
                force = Segment(mPosition, mToeTime, mReleaseTime, mToePeak, 0.0f);
            } else {
                mActive = false;
                mPreviousForce = 0.0f;
                return {};
            }

            const float positiveSlope = std::max(0.0f, force - mPreviousForce);
            const float impact = std::min(2.0f, positiveSlope * mDerivativeGain);
            const bool heelPhase = mPosition < mMidTime;
            const float heelImpact = heelPhase ? impact : 0.0f;
            const float toeImpact = heelPhase ? 0.0f : impact;
            const float frictionShape = std::sqrt(std::max(0.0f, force)) * mTangentialVelocity;
            mPreviousForce = force;
            mPosition += 1.0f;
            return { force, impact, heelImpact, toeImpact, frictionShape, true };
        }

        bool IsActive() const { return mActive; }
    };
}
