//
//  fragment_types.hpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#pragma once
#include "buffer_allocator.hpp"

struct Atom {
    Atom():
        atomBufferHandle{0},
        offset{0},
        length{0},
        width{0},
        height{0},
        ascent{0}
    {}

    BufferHandle atomBufferHandle; // local position buffer
    size_t offset;
    size_t length;
    
    float width;
    float height;
    float ascent;
};


struct AtomPlacement {
    BufferHandle placementBufferHandle;
    float x;
    float y;
};

template <typename T>
struct Uniforms {
    BufferHandle uniformsBufferHandle;
    T uniforms;
};
