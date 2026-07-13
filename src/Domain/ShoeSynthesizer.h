#pragma once

#include "BiQuadFilter.h"
#include "ContactExciter.h"
#include "DeterministicRandom.h"
#include "Envelope.h"
#include "ModalSurfaceSynthesizer.h"
#include "NoiseGenerator.h"
#include "StepVariation.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Footstep::Domain {
    struct ShoeFrame {
        float surfaceImpact = 0.0f;
        float surfaceFriction = 0.0f;
        float directSound = 0.0f;
    };

    class ShoeSynthesizer {
    private:
        float mSampleRate;
        int mShoeType = 0;
        SurfaceType mSurface = SurfaceType::Concrete;
        float mDetail = 0.7f;
        float mScuffAmount = 0.0f;
        bool mToeSeen = false;
        DeterministicRandom mRandom;
        NoiseGenerator mNoise;
        BiQuadFilter mHardClickFilter;
        BiQuadFilter mCompressionFilter;
        BiQuadFilter mSqueakFilter;
        BiQuadFilter mBarefootThudFilter;
        BiQuadFilter mBarefootSlapFilter;
        BiQuadFilter mSkinFilter;
        DecayEnvelope mScuffEnvelope;
        std::array<int, 3> mMicroClickDelay { -1, -1, -1 };
        std::array<float, 3> mMicroClickGain { 0.0f, 0.0f, 0.0f };

        void ScheduleMicroClicks() {
            const int count = 1 + static_cast<int>(mRandom.NextUInt() % 3u);
            for (int i = 0; i < 3; ++i) {
                if (i < count) {
                    mMicroClickDelay[i] = static_cast<int>(mSampleRate * (0.0015f + 0.010f * mRandom.NextFloat()));
                    mMicroClickGain[i] = 0.015f + 0.025f * mRandom.NextFloat();
                } else {
                    mMicroClickDelay[i] = -1;
                    mMicroClickGain[i] = 0.0f;
                }
            }
        }

    public:
        explicit ShoeSynthesizer(float sampleRate)
            : mSampleRate(sampleRate), mRandom(0x93c467e3u) {
            mScuffEnvelope.SetDecayTime(0.075f, mSampleRate);
        }

        void SetSeed(unsigned int seed) {
            mRandom.SetSeed(seed ^ 0x93c467e3u);
            mNoise.SetSeed(seed ^ 0x4f1bbcdcu);
        }

        void Reset() {
            mHardClickFilter.Reset();
            mCompressionFilter.Reset();
            mSqueakFilter.Reset();
            mBarefootThudFilter.Reset();
            mBarefootSlapFilter.Reset();
            mSkinFilter.Reset();
            mScuffEnvelope.Reset();
            mToeSeen = false;
            mScuffAmount = 0.0f;
            mMicroClickDelay.fill(-1);
            mMicroClickGain.fill(0.0f);
        }

        void Trigger(int shoeType, SurfaceType surface, float detail, const StepVariation& variation) {
            mShoeType = std::clamp(shoeType, 0, 2);
            mSurface = surface;
            mDetail = std::clamp(detail, 0.0f, 1.0f);
            mScuffAmount = variation.scuffAmount;
            mToeSeen = false;
            mScuffEnvelope.SetDecayTime(0.055f + 0.070f * mScuffAmount, mSampleRate);

            const bool wetGravel = surface == SurfaceType::WetGravel;
            const float hardCutoff = surface == SurfaceType::Metal ? 3100.0f : (wetGravel ? 1900.0f : 2300.0f);
            mHardClickFilter.SetHighPass(hardCutoff, 0.75f, mSampleRate);
            mCompressionFilter.SetLowPass(surface == SurfaceType::Wood ? 650.0f : (wetGravel ? 520.0f : 850.0f), 0.70f, mSampleRate);
            mSqueakFilter.SetBandPass(surface == SurfaceType::Wood ? 1850.0f : (wetGravel ? 1180.0f : 2350.0f), wetGravel ? 2.2f : 5.5f, mSampleRate);
            mBarefootThudFilter.SetLowPass(280.0f, 0.72f, mSampleRate);
            mBarefootSlapFilter.SetBandPass(surface == SurfaceType::Metal ? 1250.0f : (wetGravel ? 620.0f : 900.0f), 0.80f, mSampleRate);
            mSkinFilter.SetBandPass(wetGravel ? 950.0f : 1750.0f, wetGravel ? 0.85f : 1.1f, mSampleRate);

            if (mShoeType == 0) ScheduleMicroClicks();
            else {
                mMicroClickDelay.fill(-1);
                mMicroClickGain.fill(0.0f);
            }
        }

        ShoeFrame Process(const ContactFrame& contact) {
            const float noise = mNoise.Process();
            const float detail = mDetail;
            ShoeFrame result;

            if (!mToeSeen && contact.toeImpact > 0.008f) {
                mToeSeen = true;
                if (mScuffAmount > 0.0f) mScuffEnvelope.Trigger(mScuffAmount);
            }

            float microClicks = 0.0f;
            for (int i = 0; i < 3; ++i) {
                if (mMicroClickDelay[i] > 0) --mMicroClickDelay[i];
                else if (mMicroClickDelay[i] == 0) {
                    microClicks += mMicroClickGain[i] * (0.6f + 0.4f * noise);
                    mMicroClickDelay[i] = -1;
                }
            }

            const float scuff = mScuffEnvelope.Process();
            const float surfaceCoupling = mSurface == SurfaceType::Metal ? 0.85f
                : (mSurface == SurfaceType::WetGravel ? 1.18f : 1.0f);
            switch (mShoeType) {
            case 1: { // Soft sole: damped transmission, compression noise and occasional squeak.
                result.surfaceImpact = contact.heelImpact * 0.56f + contact.toeImpact * 0.48f;
                result.surfaceFriction = contact.friction * (0.82f + 0.45f * scuff);
                const float compression = mCompressionFilter.Process(noise * contact.normalForce) * 0.042f;
                const float squeakDrive = contact.friction * 0.35f + scuff;
                const float squeak = mSqueakFilter.Process(noise * squeakDrive) * 0.032f * surfaceCoupling;
                result.directSound = (compression + squeak) * detail;
                break;
            }
            case 2: { // Barefoot: heel thud, forefoot slap and skin friction.
                result.surfaceImpact = contact.heelImpact * 0.70f + contact.toeImpact * 0.40f;
                result.surfaceFriction = contact.friction * (0.62f + 0.55f * scuff);
                const float thud = mBarefootThudFilter.Process(contact.heelImpact) * 0.060f;
                const float slap = mBarefootSlapFilter.Process(contact.toeImpact) * 0.052f;
                const float skin = mSkinFilter.Process(noise * (contact.friction + scuff * 0.8f)) * 0.026f;
                result.directSound = (thud + slap + skin) * detail;
                break;
            }
            case 0:
            default: { // Hard sole: efficient transmission, sharp click and micro-clicks.
                result.surfaceImpact = contact.heelImpact + contact.toeImpact * 1.04f;
                result.surfaceFriction = contact.friction * (0.58f + 0.35f * scuff);
                const float clickDrive = contact.heelImpact * 0.75f + contact.toeImpact;
                const float click = mHardClickFilter.Process(noise * clickDrive + microClicks) * 0.052f * detail;
                result.directSound = click;
                break;
            }
            }
            return result;
        }

        float TailEnergy() const { return mScuffEnvelope.GetValue(); }
    };
}
