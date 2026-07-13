#pragma once

namespace Footstep::UseCase {
    enum class Foot : int {
        Left = 0,
        Right = 1
    };

    enum class Gait : int {
        Walk = 0,
        Run = 1,
        Jump = 2
    };

    struct StepEvent {
        Foot foot = Foot::Right;
        Gait gait = Gait::Walk;
        float impactVelocity = 1.0f;
        float normalizedForce = 1.0f;
        float tangentialVelocity = 0.2f;
    };
}
