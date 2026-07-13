#pragma once

#include "fmod.h"
#include "fmod_dsp.h"
#include <new>

namespace Footstep::Framework {
    
    template <class T>
    struct FMODAllocator {
        typedef T value_type;
        FMOD_DSP_STATE* dsp_state;
        
        FMODAllocator(FMOD_DSP_STATE *state) noexcept : dsp_state(state) { }
        
        template <class U> constexpr FMODAllocator(const FMODAllocator<U>& other) noexcept : dsp_state(other.dsp_state) { }
        
        [[nodiscard]] T* allocate(std::size_t n) {
            if (n > std::size_t(-1) / sizeof(T)) throw std::bad_alloc();
            if (dsp_state && dsp_state->functions && dsp_state->functions->alloc) {
                if (auto p = static_cast<T*>(dsp_state->functions->alloc(static_cast<unsigned int>(n * sizeof(T)), FMOD_MEMORY_NORMAL, __FILE__))) {
                    return p;
                }
            }
            
            throw std::bad_alloc();
        }
        
        void deallocate(T* p, std::size_t n) noexcept {
            if (p && dsp_state && dsp_state->functions && dsp_state->functions->free) {
                dsp_state->functions->free(p, FMOD_MEMORY_NORMAL, __FILE__);
            }
        }
    };
    
    template <class T, class U>
    bool operator==(const FMODAllocator<T>& a, const FMODAllocator<U>& b) {
        return a.dsp_state == b.dsp_state;
    }
}
