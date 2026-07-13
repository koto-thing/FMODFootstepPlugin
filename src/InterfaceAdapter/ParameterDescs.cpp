#include "ParameterDescs.h"
#include "../Framework/FootstepInternalData.h"

#include <cstring>
#include <cstdio>
#include <algorithm>

namespace Footstep::InterfaceAdapter {
    FMOD_DSP_PARAMETER_DESC* s_Params[NUM_PARAMETERS];
    
    static FMOD_DSP_PARAMETER_DESC p_walk;
    static FMOD_DSP_PARAMETER_DESC p_pace;
    static FMOD_DSP_PARAMETER_DESC p_weight;
    static FMOD_DSP_PARAMETER_DESC p_shoe_type;
    static FMOD_DSP_PARAMETER_DESC p_panning_enabled;
    static FMOD_DSP_PARAMETER_DESC p_panning_width;
    static FMOD_DSP_PARAMETER_DESC p_volume;
    static FMOD_DSP_PARAMETER_DESC p_trigger_step;
    static FMOD_DSP_PARAMETER_DESC p_gait;
    static FMOD_DSP_PARAMETER_DESC p_foot_length;
    static FMOD_DSP_PARAMETER_DESC p_surface_type;
    static FMOD_DSP_PARAMETER_DESC p_variation_seed;
    static FMOD_DSP_PARAMETER_DESC p_variation;
    static FMOD_DSP_PARAMETER_DESC p_scuff_chance;
    static FMOD_DSP_PARAMETER_DESC p_shoe_detail;
    static FMOD_DSP_PARAMETER_DESC p_auto_gait;

    void InitParameterDescs() {
        static bool initialized = false;
        if (initialized) return;
        
        FMOD_DSP_INIT_PARAMDESC_BOOL(p_walk, "Walk", "", "Continuous walk toggle", false, nullptr);
        s_Params[PARAM_WALK] = &p_walk;
        
        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_pace, "Pace", "", "Speed: Auto Gait uses 0-1 walk and 1-2 run", 0.0f, 2.0f, 0.5f);
        s_Params[PARAM_PACE] = &p_pace;
        
        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_weight, "Weight", "", "Walker's weight impact", 0.0f, 1.0f, 0.5f);
        s_Params[PARAM_WEIGHT] = &p_weight;
        
        FMOD_DSP_INIT_PARAMDESC_INT(p_shoe_type, "Shoe Type", "", "0: Hard, 1: Soft, 2: Barefoot", 0, 2, 0, false, nullptr);
        s_Params[PARAM_SHOE_TYPE] = &p_shoe_type;
        
        FMOD_DSP_INIT_PARAMDESC_BOOL(p_panning_enabled, "Pan Enable", "", "Stereo foot pan; off outputs mono for FMOD spatialization", false, nullptr);
        s_Params[PARAM_PANNING_ENABLED] = &p_panning_enabled;
        
        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_panning_width, "Pan Width", "", "Alternate panning width", 0.0f, 1.0f, 0.3f);
        s_Params[PARAM_PANNING_WIDTH] = &p_panning_width;
        
        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_volume, "Volume", "dB", "Output volume fader", -80.0f, 12.0f, 0.0f);
        s_Params[PARAM_VOLUME] = &p_volume;

        FMOD_DSP_INIT_PARAMDESC_BOOL(p_trigger_step, "Trigger Step", "", "Trigger one step on a rising edge", false, nullptr);
        s_Params[PARAM_TRIGGER_STEP] = &p_trigger_step;

        FMOD_DSP_INIT_PARAMDESC_INT(p_gait, "Gait", "", "0: Walk, 1: Run, 2: Jump", 0, 2, 0, false, nullptr);
        s_Params[PARAM_GAIT] = &p_gait;

        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_foot_length, "Foot Length", "", "Relative foot length and contact duration", 0.0f, 1.0f, 0.5f);
        s_Params[PARAM_FOOT_LENGTH] = &p_foot_length;

        FMOD_DSP_INIT_PARAMDESC_INT(p_surface_type, "Surface", "", "0: Concrete, 1: Wood, 2: Metal, 3: Wet Gravel", 0, 3, 0, false, nullptr);
        s_Params[PARAM_SURFACE_TYPE] = &p_surface_type;

        FMOD_DSP_INIT_PARAMDESC_INT(p_variation_seed, "Seed", "", "Deterministic step variation seed", 1, 999999, 1337, false, nullptr);
        s_Params[PARAM_VARIATION_SEED] = &p_variation_seed;

        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_variation, "Variation", "", "Correlated step and left-right variation", 0.0f, 1.0f, 0.65f);
        s_Params[PARAM_VARIATION] = &p_variation;

        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_scuff_chance, "Scuff Chance", "", "Probability of scuff and toe-slip details", 0.0f, 1.0f, 0.08f);
        s_Params[PARAM_SCUFF_CHANCE] = &p_scuff_chance;

        FMOD_DSP_INIT_PARAMDESC_FLOAT(p_shoe_detail, "Shoe Detail", "", "Level of click, compression, squeak, slap and skin layers", 0.0f, 1.0f, 0.70f);
        s_Params[PARAM_SHOE_DETAIL] = &p_shoe_detail;

        FMOD_DSP_INIT_PARAMDESC_BOOL(p_auto_gait, "Auto Gait", "", "Pace 0-1 walks and 1-2 runs", false, nullptr);
        s_Params[PARAM_AUTO_GAIT] = &p_auto_gait;
        
        initialized = true;
    }

    FMOD_RESULT F_CALL Footstep_SetParameterFloat(FMOD_DSP_STATE* dsp_state, int index, float value) {
        if (!dsp_state || !dsp_state->plugindata) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_PACE:
            state->params.pace = std::clamp(value, 0.0f, 2.0f);
            return FMOD_OK;
        case PARAM_WEIGHT:
            state->params.weight = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        case PARAM_PANNING_WIDTH:
            state->params.panningWidth = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        case PARAM_VOLUME:
            state->params.volumeDb = std::clamp(value, -80.0f, 12.0f);
            return FMOD_OK;
        case PARAM_FOOT_LENGTH:
            state->params.footLength = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        case PARAM_VARIATION:
            state->params.variation = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        case PARAM_SCUFF_CHANCE:
            state->params.scuffChance = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        case PARAM_SHOE_DETAIL:
            state->params.shoeDetail = std::clamp(value, 0.0f, 1.0f);
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    FMOD_RESULT F_CALL Footstep_SetParameterInt(FMOD_DSP_STATE* dsp_state, int index, int value) {
        if (!dsp_state || !dsp_state->plugindata) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_SHOE_TYPE:
            state->params.shoeType = std::clamp(value, 0, 2);
            return FMOD_OK;
        case PARAM_GAIT:
            state->params.gait = std::clamp(value, 0, 2);
            return FMOD_OK;
        case PARAM_SURFACE_TYPE:
            state->params.surfaceType = std::clamp(value, 0, 3);
            return FMOD_OK;
        case PARAM_VARIATION_SEED:
            state->params.variationSeed = std::clamp(value, 1, 999999);
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    FMOD_RESULT F_CALL Footstep_SetParameterBool(FMOD_DSP_STATE* dsp_state, int index, FMOD_BOOL value) {
        if (!dsp_state || !dsp_state->plugindata) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_WALK:
            state->params.walk = (value != 0);
            return FMOD_OK;
        case PARAM_PANNING_ENABLED:
            state->params.panningEnabled = (value != 0);
            return FMOD_OK;
        case PARAM_TRIGGER_STEP:
            state->params.triggerStep = (value != 0);
            return FMOD_OK;
        case PARAM_AUTO_GAIT:
            state->params.autoGait = (value != 0);
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    FMOD_RESULT F_CALL Footstep_GetParameterFloat(FMOD_DSP_STATE* dsp_state, int index, float* value, char* valuestr) {
        if (!dsp_state || !dsp_state->plugindata || !value) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_PACE:
            *value = state->params.pace;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.pace);
            return FMOD_OK;
        case PARAM_WEIGHT:
            *value = state->params.weight;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.weight);
            return FMOD_OK;
        case PARAM_PANNING_WIDTH:
            *value = state->params.panningWidth;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.panningWidth);
            return FMOD_OK;
        case PARAM_VOLUME:
            *value = state->params.volumeDb;
            if (valuestr) sprintf(valuestr, "%.1f dB", state->params.volumeDb);
            return FMOD_OK;
        case PARAM_FOOT_LENGTH:
            *value = state->params.footLength;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.footLength);
            return FMOD_OK;
        case PARAM_VARIATION:
            *value = state->params.variation;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.variation);
            return FMOD_OK;
        case PARAM_SCUFF_CHANCE:
            *value = state->params.scuffChance;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.scuffChance);
            return FMOD_OK;
        case PARAM_SHOE_DETAIL:
            *value = state->params.shoeDetail;
            if (valuestr) sprintf(valuestr, "%.2f", state->params.shoeDetail);
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }
    
    FMOD_RESULT F_CALL Footstep_GetParameterInt(FMOD_DSP_STATE* dsp_state, int index, int* value, char* valuestr) {
        if (!dsp_state || !dsp_state->plugindata || !value) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_SHOE_TYPE:
            *value = state->params.shoeType;
            if (valuestr) {
                if (state->params.shoeType == 0) strcpy(valuestr, "Hard");
                else if (state->params.shoeType == 1) strcpy(valuestr, "Soft");
                else strcpy(valuestr, "Barefoot");
            }
            return FMOD_OK;
        case PARAM_GAIT:
            *value = state->params.gait;
            if (valuestr) {
                if (state->params.gait == 0) strcpy(valuestr, "Walk");
                else if (state->params.gait == 1) strcpy(valuestr, "Run");
                else strcpy(valuestr, "Jump");
            }
            return FMOD_OK;
        case PARAM_SURFACE_TYPE:
            *value = state->params.surfaceType;
            if (valuestr) {
                if (state->params.surfaceType == 0) strcpy(valuestr, "Concrete");
                else if (state->params.surfaceType == 1) strcpy(valuestr, "Wood");
                else if (state->params.surfaceType == 2) strcpy(valuestr, "Metal");
                else strcpy(valuestr, "Wet Gravel");
            }
            return FMOD_OK;
        case PARAM_VARIATION_SEED:
            *value = state->params.variationSeed;
            if (valuestr) sprintf(valuestr, "%d", state->params.variationSeed);
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    FMOD_RESULT F_CALL Footstep_GetParameterBool(FMOD_DSP_STATE* dsp_state, int index, FMOD_BOOL* value, char* valuestr) {
        if (!dsp_state || !dsp_state->plugindata || !value) return FMOD_ERR_INVALID_PARAM;
        auto *state = static_cast<Framework::FootstepState*>(dsp_state->plugindata);
        if (!state) return FMOD_ERR_INVALID_PARAM;
        
        switch (index) {
        case PARAM_WALK:
            *value = state->params.walk;
            if (valuestr) strcpy(valuestr, state->params.walk ? "Walking" : "Idle");
            return FMOD_OK;
        case PARAM_PANNING_ENABLED:
            *value = state->params.panningEnabled;
            if (valuestr) strcpy(valuestr, state->params.panningEnabled ? "On" : "Off");
            return FMOD_OK;
        case PARAM_TRIGGER_STEP:
            *value = state->params.triggerStep;
            if (valuestr) strcpy(valuestr, state->params.triggerStep ? "Trigger" : "Ready");
            return FMOD_OK;
        case PARAM_AUTO_GAIT:
            *value = state->params.autoGait;
            if (valuestr) strcpy(valuestr, state->params.autoGait ? "Auto" : "Manual");
            return FMOD_OK;
        default:
            return FMOD_ERR_INVALID_PARAM;
        }
    }
}
