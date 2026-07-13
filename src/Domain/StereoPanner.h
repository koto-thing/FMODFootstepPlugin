#pragma once

#include <cmath>

namespace Footstep::Domain {
    class StereoPanner {
    public:
        // Applies equal-power panning. panValue should be in the range [-1.0f, 1.0f]
        static void Pan(float input, float panValue, float& outL, float& outR) {
            // Map [-1.0f, 1.0f] to [0.0f, PI/2]
            float angle = (panValue + 1.0f) * 3.14159265f / 4.0f;
            outL = input * cosf(angle);
            outR = input * sinf(angle);
        }
    };
}
