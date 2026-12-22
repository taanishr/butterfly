//
//  renderer.hpp
//  font-rendeirng
//
//  Created by Taanish Reja on 7/21/25.
//

#pragma once
#include <semaphore>
#include "frame_info.hpp"
#include "gui/layout/layout.hpp"
#include "gui/primitives/div.hpp"
#include "gui/primitives/image.hpp"
#include <chrono>
#include "gui/primitives/text.hpp"
#include "gui/tree/element.hpp"
#include "renderer_constants.hpp"
#include "gui/context/context_manager.hpp"
#include "gui/tree/tree_manager.hpp"
#include "gui/platform/macos/appkit_extensions.hpp"
#include "gui/layout/sizing.hpp"

namespace Inspector {
    struct Inspector;
}

class Renderer {
public:
    Renderer(MTL::Device* device, MTK::View* view);
    ~Renderer();
    MTL::DepthStencilState* getDefaultDepthStencilState();
    void updateConstants();
    void makeResources();
    void registerInspector(Inspector::Inspector& inspector);
    void draw();
    FrameInfo getFramePixelSize();
    FrameInfo getFrameInfo();
    
    void makeCurrent();
    static bool hasActiveRenderer();
    static Renderer& active();

    
    MTL::Device* device;
    MTK::View* view;
    FT_Library ft;
    gui::UIContext& ctx;
    layout::LayoutEngine layoutEngine;
    elements::DivProcessor<> divProcessor;
    elements::ImageProcessor<> imgProcessor;
    elements::TextProcessor<> txtProcessor;
    elements::Div<> div;
    elements::Image<> img;
    elements::Text<> txt;
    tree::RenderTree rootTree;

    std::chrono::high_resolution_clock clock {};
    
    static constexpr int WINDOW_SIZE = 100;
    std::array<long long, WINDOW_SIZE> samples{};
    int sampleIndex = 0;
    long long windowSum = 0;
    int totalSamples = 0;
    
    static Renderer* current;
private:
    MTL::CommandQueue* commandQueue;
    std::counting_semaphore<MaxOutstandingFrameCount> frameSemaphore;
};
