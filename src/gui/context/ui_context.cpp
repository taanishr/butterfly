//
//  ui_context.cpp
//  gui
//
//  Created by Taanish Reja on 11/20/25.
//

#include "ui_context.hpp"
#include "gui/rendering/fragment_types.hpp"
#include "common/overloaded.hpp"
#include "gui/layout/sizing.hpp"
#include "gui/startup.hpp"
#include <algorithm>
#include <dlfcn.h>
#include <filesystem>
#include <optional>
#include <simd/vector_types.h>


namespace gui {

    // pipeline specific
    UIContext::UIContext(MTL::Device* device, MTK::View* view):
        device{device},
        view{view},
        allocator{DrawableBufferAllocator{device}},
        layoutEngine{},
        frameInfoBuffer{allocator.allocate(sizeof(FrameInfo))},
        frameIndex{0}
    {
        Dl_info library;
        dladdr(reinterpret_cast<const void*>(&bf_gui_main), &library);
        const std::string path = std::filesystem::path{library.dli_fname}.parent_path() / "default.metallib";
        NS::Error* error = nullptr;
        shaderLibrary = device->newLibrary(NS::String::string(path.c_str(), NS::UTF8StringEncoding), &error);

        auto frameDimensions = this->view->drawableSize();
        auto scale = AppKit_Extensions::getContentScaleFactor(reinterpret_cast<void*>(view));

        FrameInfo frameInfo {.width=static_cast<float>(frameDimensions.width)/2.0f, .height=static_cast<float>(frameDimensions.height)/2.0f, .scale = scale};

        this->frameInfo = frameInfo;
        std::memcpy(frameInfoBuffer.get()->contents(), &frameInfo, sizeof(FrameInfo));
    };

    UIContext::~UIContext() {
        shaderLibrary->release();
    }

    void UIContext::updateView() {
        auto frameDimensions = this->view->drawableSize();

        auto scale = AppKit_Extensions::getContentScaleFactor(reinterpret_cast<void*>(view));

        FrameInfo frameInfo {.width=static_cast<float>(frameDimensions.width)/2.0f, .height=static_cast<float>(frameDimensions.height)/2.0f, .scale = scale};
        this->frameInfo = frameInfo;

        std::memcpy(frameInfoBuffer.get()->contents(), &frameInfo, sizeof(FrameInfo));
    }

}
