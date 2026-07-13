#pragma once

namespace Footstep::Domain {
    class NoiseGenerator {
    private:
        unsigned int seed;
    public:
        NoiseGenerator() : seed(123456789u) {}

        void SetSeed(unsigned int newSeed) {
            seed = newSeed == 0u ? 123456789u : newSeed;
        }

        void Reset() {
            seed = 123456789u;
        }
        
        float Process() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>(static_cast<int>(seed)) / 2147483648.0f;
        }

        /**
         * Generates a pulse wave stochastically
         * @param probability probability between 0.0 and 1.0
         * @return stochastically triggered pulse value
         */
        float GetShotNoise(float probability) {
            seed = seed * 1664525u + 1013904223u;
            float raw = static_cast<float>(seed) / 4294967295.0f; // Normalized to 0.0 ~ 1.0
            if (raw < probability) {
                return Process(); // Return random amplitude pulse
            }
            
            return 0.0f;
        }
    };
}
