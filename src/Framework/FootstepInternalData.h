#pragma once

#include "../UseCase/FootstepParameters.h"
#include "../UseCase/FootstepEngine.h"

namespace Footstep::Framework {
    struct FootstepState {
        UseCase::FootstepParameters params;
        UseCase::FootstepEngine* engine;
        
        FootstepState() : engine(nullptr) { }
    };
}
