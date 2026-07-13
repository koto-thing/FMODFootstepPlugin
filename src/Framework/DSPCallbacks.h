#pragma once

#include "fmod.h"
#include "fmod_dsp.h"

namespace Footstep::Framework {
    FMOD_RESULT F_CALL Footstep_Create(FMOD_DSP_STATE *dsp_State);
    FMOD_RESULT F_CALL Footstep_Release(FMOD_DSP_STATE *dsp_state);
    FMOD_RESULT F_CALL Footstep_Reset(FMOD_DSP_STATE *dsp_state);
    FMOD_RESULT F_CALL Footstep_Process(FMOD_DSP_STATE *dsp_state, unsigned int length,
        const FMOD_DSP_BUFFER_ARRAY *inBuffers, FMOD_DSP_BUFFER_ARRAY *outBuffers,
        FMOD_BOOL inputsIdle, FMOD_DSP_PROCESS_OPERATION op);
    FMOD_RESULT F_CALL Footstep_ShouldProcess(FMOD_DSP_STATE *dsp_state, FMOD_BOOL inputsIdle,
        unsigned int length, FMOD_CHANNELMASK inMask, int inChannels, FMOD_SPEAKERMODE speakerMode);
}
