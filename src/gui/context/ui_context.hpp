#pragma once

#include "gui/rendering/buffer_allocator.hpp"
#include "gui/rendering/frame_info.hpp"
#include "gui/text/fonts.hpp"
#include "gui/text/glyph_cache.hpp"
#include "gui/layout/layout.hpp"
#include "gui/platform/macos/metal_imports.hpp"
#include <atomic>
#include <cstdint>

namespace gui {
    struct UIContext {
        UIContext(MTL::Device* device, MTK::View* view);
        ~UIContext();

        void updateView();

        MTL::Device* device;
        MTK::View* view;
        MTL::Library* shaderLibrary;
        DrawableBufferAllocator allocator;
        layout::LayoutEngine layoutEngine;
        FontMap fontMap;
        GlyphCache glyphCache;
        FrameInfo frameInfo;
        DrawableBuffer frameInfoBuffer;
        std::atomic<uint64_t> frameIndex{0};
    };
}
