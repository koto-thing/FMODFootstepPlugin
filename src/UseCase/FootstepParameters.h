#pragma once

namespace Footstep::UseCase {
    struct FootstepParameters {
        bool walk = false;
        float pace = 0.5f;        // 0.0-2.0; Auto Gait maps 0-1 to walk and 1-2 to run
        float weight = 0.5f;
        int shoeType = 0; // 0: Hard, 1: Soft, 2: Barefoot
        bool panningEnabled = false;
        float panningWidth = 0.3f; // 0.0 (center) to 1.0 (hard left/right)
        float volumeDb = 0.0f;     // -80.0dB to +12.0dB, default 0.0dB
        bool triggerStep = false;
        int gait = 0;              // 0: Walk, 1: Run, 2: Jump
        float footLength = 0.5f;
        int surfaceType = 0;       // 0: Concrete, 1: Wood, 2: Metal, 3: Wet Gravel
        int variationSeed = 1337;
        float variation = 0.65f;
        float scuffChance = 0.08f;
        float shoeDetail = 0.70f;
        bool autoGait = false;
    };
}
