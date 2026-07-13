#pragma once

#include <algorithm>
#include <cmath>

namespace Footstep::Domain {
    class BiQuadFilter {
    private:
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float x1 = 0.0f, x2 = 0.0f;
        float y1 = 0.0f, y2 = 0.0f;

    public:
        BiQuadFilter() {
            Reset();
        }

        void Reset() {
            x1 = x2 = y1 = y2 = 0.0f;
        }

        float Process(float in) {
            float out = b0 * in + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            
            // Check for NaNs or denormals to keep audio clean and stable
            if (std::isnan(out) || std::isinf(out) || std::abs(out) < 1e-15f) {
                out = 0.0f;
            }

            x2 = x1;
            x1 = in;
            y2 = y1;
            y1 = out;
            return out;
        }

        void SetLowPass(float freq, float q, float sampleRate) {
            if (freq <= 0.0f) return;
            // Clamping frequency to Nyquist limit
            freq = std::min(freq, sampleRate * 0.49f);

            float w0 = 2.0f * 3.14159265f * freq / sampleRate;
            float alpha = sinf(w0) / (2.0f * q);
            float cosw0 = cosf(w0);

            float a0 = 1.0f + alpha;
            b0 = ((1.0f - cosw0) / 2.0f) / a0;
            b1 = (1.0f - cosw0) / a0;
            b2 = ((1.0f - cosw0) / 2.0f) / a0;
            a1 = (-2.0f * cosw0) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void SetHighPass(float freq, float q, float sampleRate) {
            if (freq <= 0.0f) return;
            freq = std::min(freq, sampleRate * 0.49f);

            float w0 = 2.0f * 3.14159265f * freq / sampleRate;
            float alpha = sinf(w0) / (2.0f * q);
            float cosw0 = cosf(w0);

            float a0 = 1.0f + alpha;
            b0 = ((1.0f + cosw0) / 2.0f) / a0;
            b1 = -(1.0f + cosw0) / a0;
            b2 = ((1.0f + cosw0) / 2.0f) / a0;
            a1 = (-2.0f * cosw0) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void SetBandPass(float freq, float q, float sampleRate) {
            if (freq <= 0.0f) return;
            freq = std::min(freq, sampleRate * 0.49f);

            float w0 = 2.0f * 3.14159265f * freq / sampleRate;
            float alpha = sinf(w0) / (2.0f * q);
            float cosw0 = cosf(w0);

            float a0 = 1.0f + alpha;
            b0 = alpha / a0;
            b1 = 0.0f;
            b2 = -alpha / a0;
            a1 = (-2.0f * cosw0) / a0;
            a2 = (1.0f - alpha) / a0;
        }
    };
}
