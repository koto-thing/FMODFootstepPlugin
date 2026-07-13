#pragma once

#include <algorithm>
#include <cmath>

namespace Footstep::Domain {
    class DecayEnvelope {
    private:
        float value = 0.0f;
        float coeff = 0.999f;
    public:
        void Trigger(float startValue) {
            value = startValue;
        }

        void SetDecayTime(float decayTimeSec, float sampleRate) {
            if (decayTimeSec <= 0.001f) {
                coeff = 0.0f;
            } else {
                coeff = expf(-1.0f / (decayTimeSec * sampleRate));
            }
        }

        float Process() {
            value *= coeff;
            // Prevent denormal float CPU overhead
            if (value < 0.0001f) {
                value = 0.0f;
            }
            return value;
        }

        float GetValue() const {
            return value;
        }

        void Reset() {
            value = 0.0f;
        }
    };

    class ADEnvelope {
    private:
        float value = 0.0f;
        float targetValue = 0.0f;
        float attackRate = 0.0f;
        float decayCoeff = 0.0f;
        
        enum State {
            STATE_IDLE,
            STATE_ATTACK,
            STATE_DECAY
        };
        State state = STATE_IDLE;

    public:
        void SetAttackTime(float attackTimeSec, float sampleRate) {
            if (attackTimeSec <= 0.001f) {
                attackRate = 1.0f;
            } else {
                attackRate = 1.0f / (attackTimeSec * sampleRate);
            }
        }

        void SetDecayTime(float decayTimeSec, float sampleRate) {
            if (decayTimeSec <= 0.001f) {
                decayCoeff = 0.0f;
            } else {
                decayCoeff = expf(-1.0f / (decayTimeSec * sampleRate));
            }
        }

        void Trigger(float peakValue) {
            targetValue = peakValue;
            if (targetValue <= 0.0f) {
                state = STATE_IDLE;
                value = 0.0f;
                return;
            }
            
            state = STATE_ATTACK;
            // If the current envelope value is already larger than the new peak,
            // immediately snap to the peak and transition to decay (avoids volume spikes/pops)
            if (value >= targetValue) {
                value = targetValue;
                state = STATE_DECAY;
            }
        }

        float Process() {
            if (state == STATE_ATTACK) {
                value += attackRate * targetValue;
                if (value >= targetValue) {
                    value = targetValue;
                    state = STATE_DECAY;
                }
            } else if (state == STATE_DECAY) {
                value *= decayCoeff;
                // Prevent denormals
                if (value < 0.0001f) {
                    value = 0.0f;
                    state = STATE_IDLE;
                }
            }
            return value;
        }

        float GetValue() const {
            return value;
        }

        void Reset() {
            value = 0.0f;
            targetValue = 0.0f;
            state = STATE_IDLE;
        }
    };
}
