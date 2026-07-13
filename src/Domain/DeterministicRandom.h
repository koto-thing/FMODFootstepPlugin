#pragma once

#include <cstdint>

namespace Footstep::Domain {
    class DeterministicRandom {
    private:
        std::uint32_t mState = 0x6d2b79f5u;

    public:
        explicit DeterministicRandom(std::uint32_t seed = 0x6d2b79f5u) {
            SetSeed(seed);
        }

        void SetSeed(std::uint32_t seed) {
            mState = seed == 0u ? 0x6d2b79f5u : seed;
        }

        std::uint32_t NextUInt() {
            std::uint32_t x = mState;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            mState = x;
            return x;
        }

        float NextFloat() {
            return static_cast<float>(NextUInt() >> 8) * (1.0f / 16777216.0f);
        }

        float NextSignedFloat() {
            return NextFloat() * 2.0f - 1.0f;
        }
    };
}
