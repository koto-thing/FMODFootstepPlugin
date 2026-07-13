#pragma once

namespace Footstep::Domain {
    class StressAccumulator {
    private:
        float mStress;
        float mThreshold;
        unsigned int mSeed;

        float RandomFloat() {
            mSeed = mSeed * 1664525u + 1013904223u;
            return static_cast<float>(mSeed) / 4294967295.0f; // 0.0 to 1.0
        }

    public:
        StressAccumulator() 
            : mStress(0.0f)
            , mThreshold(1.0f)
            , mSeed(987654321u)
        {
            Reset();
        }

        void Reset() {
            mStress = 0.0f;
            mThreshold = 1.0f;
            mSeed = 987654321u;
        }

        // Returns true if a micro-fracture / audio grain should be triggered.
        // forceInput represents the current footstep pressure/force curve (envelope).
        bool AccumulateAndCheck(float forceInput, float chargeRate, float dt) {
            if (forceInput <= 0.0f) {
                mStress *= 0.95f; // Dissipate stress slowly if there is no force
                return false;
            }

            // Stress accumulates proportionally to the input force
            mStress += forceInput * chargeRate * dt;

            if (mStress >= mThreshold) {
                // Incomplete stress drop (retains 10% to 30% of energy, mimicking long fault memory)
                float dropFactor = 0.7f + 0.2f * RandomFloat(); 
                mStress -= mThreshold * dropFactor;

                // Randomize next threshold to simulate material inhomogeneity (roughness)
                mThreshold = 0.8f + 0.4f * RandomFloat();
                return true;
            }

            return false;
        }

        float GetStress() const { return mStress; }
    };
}
