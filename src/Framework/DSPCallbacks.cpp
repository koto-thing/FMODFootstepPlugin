#include "DSPCallbacks.h"

#include "FootstepInternalData.h"
#include "../InterfaceAdapter/ParameterDescs.h"
#include "../UseCase/FootstepEngine.h"

#include <algorithm>
#include <new>

namespace Footstep::Framework {
    FMOD_RESULT F_CALL Footstep_Create(FMOD_DSP_STATE *dsp_state) {
        if (!dsp_state) {
            return FMOD_ERR_INVALID_PARAM;
        }
        
        InterfaceAdapter::InitParameterDescs();
        
        if (!dsp_state->functions) {
            return FMOD_ERR_INTERNAL;
        }
        
        FMOD_MEMORY_ALLOC_CALLBACK alloc_callback = dsp_state->functions->alloc;
        if (!alloc_callback) {
            return FMOD_ERR_INTERNAL;
        }
        
        auto *state = (FootstepState*)alloc_callback(sizeof(FootstepState), FMOD_MEMORY_NORMAL, __FILE__);
        if (state == nullptr) {
            return FMOD_ERR_MEMORY;
        }
        
        new (state) FootstepState();
        
        int sampleRate = 48000;
        if (dsp_state->functions->getsamplerate) {
            dsp_state->functions->getsamplerate(dsp_state, &sampleRate);
        }
        
        void* engineMem = alloc_callback(sizeof(UseCase::FootstepEngine), FMOD_MEMORY_NORMAL, __FILE__);
        if (!engineMem) {
            state->~FootstepState();
            dsp_state->functions->free(state, FMOD_MEMORY_NORMAL, __FILE__);
            return FMOD_ERR_MEMORY;
        }
        
        state->engine = new (engineMem) UseCase::FootstepEngine(static_cast<float>(sampleRate), dsp_state);
        
        dsp_state->plugindata = state;
        
        return FMOD_OK;
    }
    
    FMOD_RESULT F_CALL Footstep_Release(FMOD_DSP_STATE *dsp_state) {
        if (!dsp_state) {
            return FMOD_ERR_INVALID_PARAM;
        }
        
        if (!dsp_state->functions) {
            return FMOD_ERR_INTERNAL;
        }
        
        FMOD_MEMORY_FREE_CALLBACK free_callback = dsp_state->functions->free;
        if (!free_callback) {
            return FMOD_ERR_INTERNAL;
        }
        
        auto *state = static_cast<FootstepState*>(dsp_state->plugindata);
        if (state) {
            if (state->engine) {
                state->engine->~FootstepEngine();
                free_callback(state->engine, FMOD_MEMORY_NORMAL, __FILE__);
            }
            
            state->~FootstepState();
            free_callback(state, FMOD_MEMORY_NORMAL, __FILE__);
        }
        
        dsp_state->plugindata = nullptr;
        
        return FMOD_OK;
    }
    
    FMOD_RESULT F_CALL Footstep_Reset(FMOD_DSP_STATE *dsp_state) {
        if (!dsp_state || !dsp_state->plugindata) {
            return FMOD_ERR_INVALID_PARAM;
        }
        
        auto *state = static_cast<FootstepState*>(dsp_state->plugindata);
        if (state->engine) {
            state->engine->Reset(); 
        }
        
        return FMOD_OK;
    }
    
    FMOD_RESULT F_CALL Footstep_Process(FMOD_DSP_STATE *dsp_state, unsigned int length,
        const FMOD_DSP_BUFFER_ARRAY *inBuffers, FMOD_DSP_BUFFER_ARRAY *outBuffers,
        FMOD_BOOL inputsIdle, FMOD_DSP_PROCESS_OPERATION op) {
        
        if (!dsp_state || !outBuffers) {
            return FMOD_ERR_INVALID_PARAM;
        }
        
        auto *state = static_cast<FootstepState*>(dsp_state->plugindata);
        if (!state || !state->engine) {
            return FMOD_ERR_INVALID_PARAM;
        }
        
        if (op == FMOD_DSP_PROCESS_QUERY) {
            const bool stereo = state->params.panningEnabled;
            outBuffers->speakermode = stereo ? FMOD_SPEAKERMODE_STEREO : FMOD_SPEAKERMODE_MONO;
            if (outBuffers->buffernumchannels) {
                outBuffers->buffernumchannels[0] = stereo ? 2 : 1;
            }
            
            if (outBuffers->bufferchannelmask) {
                outBuffers->bufferchannelmask[0] = stereo
                    ? FMOD_CHANNELMASK_FRONT_LEFT | FMOD_CHANNELMASK_FRONT_RIGHT
                    : FMOD_CHANNELMASK_MONO;
            }
            
            return FMOD_OK;
        }
        
        if (op != FMOD_DSP_PROCESS_PERFORM) {
            return FMOD_OK;
        }
        
        if (outBuffers->numbuffers == 0 || outBuffers->buffers == nullptr
            || outBuffers->buffers[0] == nullptr || outBuffers->buffernumchannels == nullptr) {
            return FMOD_OK;
        }
        
        float *out = outBuffers->buffers[0];
        int outChs = outBuffers->buffernumchannels[0];
        
        state->engine->Process(out, static_cast<int>(length), outChs, state->params);
        
        return FMOD_OK;
    }

    FMOD_RESULT F_CALL Footstep_ShouldProcess(FMOD_DSP_STATE *dsp_state, FMOD_BOOL inputsIdle,
        unsigned int length, FMOD_CHANNELMASK inMask, int inChannels, FMOD_SPEAKERMODE speakerMode) {
        if (!dsp_state || !dsp_state->plugindata) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<FootstepState*>(dsp_state->plugindata);
        if (!state || !state->engine) return FMOD_ERR_INVALID_PARAM;
        if (state->params.walk || state->params.triggerStep || state->engine->IsActive()) return FMOD_OK;
        return FMOD_ERR_DSP_DONTPROCESS;
    }
        
}
