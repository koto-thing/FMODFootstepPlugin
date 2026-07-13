#pragma once

#include "BiQuadFilter.h"
#include "Envelope.h"
#include "NoiseGenerator.h"
#include <cstdlib>

namespace Footstep::Domain {
    class SolidSurfaceSynthesizer {
    private:
        float mSampleRate;
        
        // Envelopes
        ADEnvelope mImpactEnv;
        ADEnvelope mClickEnv;
        ADEnvelope mFrictionEnv;
        
        // Filters
        BiQuadFilter mLowModalFilter1;
        BiQuadFilter mLowModalFilter2;
        BiQuadFilter mLowModalFilter3;
        BiQuadFilter mLowModalFilter4;
        BiQuadFilter mClickFilter;
        BiQuadFilter mFrictionFilter;
        
        // Noise source local to synthesizer for decorrelation
        NoiseGenerator mNoiseGen;
        
        // Excitation state
        float mExcitationPhase;
        float mExcitationDurSamples;
        bool mIsExciting;
        float mClickAmp;
        int mShoeType;

    public:
        SolidSurfaceSynthesizer(float sampleRate) 
            : mSampleRate(sampleRate)
            , mExcitationPhase(0.0f)
            , mExcitationDurSamples(0.0f)
            , mIsExciting(false)
            , mClickAmp(0.0f)
            , mShoeType(0)
        {
            Reset();
        }

        void Reset() {
            mImpactEnv.Reset();
            mClickEnv.Reset();
            mFrictionEnv.Reset();
            mLowModalFilter1.Reset();
            mLowModalFilter2.Reset();
            mLowModalFilter3.Reset();
            mLowModalFilter4.Reset();
            mClickFilter.Reset();
            mFrictionFilter.Reset();
            mNoiseGen.Reset();
            mIsExciting = false;
            mExcitationPhase = 0.0f;
            mExcitationDurSamples = 0.0f;
            mClickAmp = 0.0f;
            mShoeType = 0;
        }

        void Trigger(float intensity, float weight, float pace, int shoeType, bool isHeel) {
            mShoeType = shoeType;
            // Apply a small random jitter to each trigger for natural variation
            float jitter = (static_cast<float>(rand()) / RAND_MAX) * 0.1f - 0.05f; // -5% to +5%
            float randIntensity = intensity * (1.0f + jitter);

            float baseDecay = isHeel ? 0.05f : 0.07f;
            float baseFrictionDecay = isHeel ? 0.035f : 0.06f;
            float baseFrictionAmp = isHeel ? 0.5f : 0.7f;
            
            float paceDecayScale = 1.0f - 0.35f * pace;
            float paceAttackScale = 1.0f - 0.25f * pace;

            // Set up envelopes
            mImpactEnv.SetAttackTime((isHeel ? 0.002f : 0.003f) * paceAttackScale, mSampleRate);
            mImpactEnv.SetDecayTime((baseDecay + 0.03f * weight) * (1.0f + jitter) * paceDecayScale, mSampleRate);
            mImpactEnv.Trigger(randIntensity);

            mClickEnv.SetAttackTime(0.001f * paceAttackScale, mSampleRate);
            mClickEnv.SetDecayTime((isHeel ? 0.008f : 0.012f) * paceDecayScale, mSampleRate);
            mClickEnv.Trigger(randIntensity);

            mFrictionEnv.SetAttackTime((isHeel ? 0.004f : 0.006f) * paceAttackScale, mSampleRate);
            mFrictionEnv.SetDecayTime(baseFrictionDecay * paceDecayScale, mSampleRate);
            mFrictionEnv.Trigger(baseFrictionAmp * randIntensity);

            // Configure modal resonance frequencies for concrete
            float baseThump = (isHeel ? 120.0f : 140.0f) - 50.0f * weight;
            float thumpFreq1 = baseThump * (1.0f + jitter);
            float thumpFreq2 = baseThump * 1.66f * (1.0f - jitter);
            float thumpFreq3 = baseThump * 2.82f * (1.0f + 0.5f * jitter);
            float thumpFreq4 = baseThump * 4.11f * (1.0f - 0.5f * jitter);
            
            mLowModalFilter1.SetBandPass(thumpFreq1, isHeel ? 6.0f : 5.0f, mSampleRate);
            mLowModalFilter2.SetBandPass(thumpFreq2, isHeel ? 4.5f : 3.5f, mSampleRate);
            mLowModalFilter3.SetBandPass(thumpFreq3, isHeel ? 3.0f : 2.2f, mSampleRate);
            mLowModalFilter4.SetBandPass(thumpFreq4, isHeel ? 2.0f : 1.5f, mSampleRate);

            // High frequency click settings depending on shoe type
            float clickFreq = 3200.0f;
            float clickQ = 1.0f;
            if (shoeType == 1) { // Soft
                clickFreq = 1400.0f;
                clickQ = 0.8f;
            } else if (shoeType == 2) { // Barefoot
                clickFreq = 700.0f;
                clickQ = 0.6f;
            }
            mClickFilter.SetHighPass(clickFreq, clickQ, mSampleRate);

            // Friction noise bandpass filter
            mFrictionFilter.SetBandPass(1600.0f, 1.0f, mSampleRate);

            // Click volume levels
            mClickAmp = 0.4f;
            if (shoeType == 1)      mClickAmp = 0.12f;
            else if (shoeType == 2) mClickAmp = 0.01f;

            // Prepare smooth half-sine excitation pulse
            mIsExciting = true;
            mExcitationPhase = 0.0f;
            mExcitationDurSamples = mSampleRate * 0.002f; // 2ms pulse duration
        }

        float Process() {
            float hImp = mImpactEnv.Process();
            float hClick = mClickEnv.Process();
            float hFric = mFrictionEnv.Process();

            // Generate half-sine excitation pulse
            float excitation = 0.0f;
            if (mIsExciting && mExcitationDurSamples > 0.0f) {
                excitation = sinf(3.14159265f * mExcitationPhase / mExcitationDurSamples);
                mExcitationPhase += 1.0f;
                if (mExcitationPhase >= mExcitationDurSamples) {
                    mIsExciting = false;
                }
            }

            // Apply soft sole noise modulation to the impact excitation
            float modifiedExcitation = excitation;
            if (mShoeType == 1 && excitation > 0.0f) {
                // E * N: multiply impact excitation by noise component to simulate soft sole air compression
                float soleNoise = mNoiseGen.Process() * 0.25f; // Sneaker sole squish noise level
                modifiedExcitation = excitation * (1.0f + soleNoise);
            }

            // Quad resonant modal thump
            float thumpS1 = mLowModalFilter1.Process(modifiedExcitation);
            float thumpS2 = mLowModalFilter2.Process(modifiedExcitation);
            float thumpS3 = mLowModalFilter3.Process(modifiedExcitation);
            float thumpS4 = mLowModalFilter4.Process(modifiedExcitation);
            float thumpSignal = (thumpS1 * 0.45f + thumpS2 * 0.3f + thumpS3 * 0.15f + thumpS4 * 0.1f) * hImp;

            // Click transient
            float clickSignal = mClickFilter.Process(modifiedExcitation * mClickAmp) * hClick;

            // Generate dense noise and sparse shot noise internally.
            // Shot noise probability is scaled directly by the friction envelope hFric
            // so that grain density decays dynamically as the footstep fades out.
            float denseNoise = mNoiseGen.Process();
            float shotNoise = mNoiseGen.GetShotNoise(0.08f * hFric);

            // Blend dense noise with granular shot noise for friction
            float mixedNoise = denseNoise * 0.3f + shotNoise * 0.7f;
            float frictionSignal = mFrictionFilter.Process(mixedNoise) * hFric;

            // Mix and return (lowered scale to prevent digital clipping)
            return thumpSignal * 0.6f + clickSignal * 0.35f + frictionSignal * 0.2f;
        }

        float GetActiveEnvelopeSum() const {
            return mImpactEnv.GetValue() + mClickEnv.GetValue() + mFrictionEnv.GetValue();
        }
    };
}
