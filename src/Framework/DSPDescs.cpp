#include "DSPDescs.h"
#include "DSPCallbacks.h"
#include "../InterfaceAdapter/ParameterDescs.h"
#include "../InterfaceAdapter/ParameterIndex.h"

namespace Footstep::Framework {
    
    FMOD_DSP_DESCRIPTION footstepDescs = {
        FMOD_PLUGIN_SDK_VERSION,
        "Footstep",
        0x00010000,
        0,
        1,
        Footstep_Create,
        Footstep_Release,
        Footstep_Reset,
        nullptr,
        Footstep_Process,
        nullptr,
        InterfaceAdapter::NUM_PARAMETERS,
        InterfaceAdapter::s_Params,
        InterfaceAdapter::Footstep_SetParameterFloat,
        InterfaceAdapter::Footstep_SetParameterInt,
        InterfaceAdapter::Footstep_SetParameterBool,
        nullptr,
        InterfaceAdapter::Footstep_GetParameterFloat,
        InterfaceAdapter::Footstep_GetParameterInt,
        InterfaceAdapter::Footstep_GetParameterBool,
        nullptr,
        Footstep_ShouldProcess,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
    };
}

extern "C" {
    F_EXPORT FMOD_DSP_DESCRIPTION* FMODGetDSPDescription() {
        Footstep::InterfaceAdapter::InitParameterDescs();
        return &Footstep::Framework::footstepDescs;
    }
}
