//
//  renderer.cpp
//  font-rendering
//
//  Created by Taanish Reja on 7/21/25.
//

#include "renderer.hpp"
#include "gui/tree/element.hpp"
#include "gui/primitives/div.hpp"
#include "gui/primitives/svg.hpp"
#include "gui/tree/tree_manager.hpp"
#include "gui/layout/layout.hpp"
#include <simd/vector_types.h>
#include "index.hpp"
#include "gui/debug/inspector.hpp"
#include "gui/debug/instrumentation.hpp"



Renderer* Renderer::current = nullptr;

Renderer::Renderer(MTL::Device* device, MTK::View* view):
    device{device},
    view{view},
    commandQueue(device->newCommandQueue()),
    frameSemaphore{MaxOutstandingFrameCount},
    ctx{gui::ContextManager::getContext()},
    layoutEngine{},
    divProcessor{ctx},
    div{ctx},
    imgProcessor{ctx},
    txtProcessor{ctx},
    img{ctx},
    txt{ctx},
    rootTree{}
{
    auto rootElem = elements::Div(ctx);

    auto* rootNode = rootTree.createRoot(ctx, std::move(rootElem), gui::getDivProcessor(ctx));
    rootNode->shared.width = style::Size::percent(1.0);
    rootNode->shared.height = style::Size::percent(1.0);
    rootTree.markDirty();
    makeResources();
}

MTL::DepthStencilState* Renderer::getDefaultDepthStencilState()
{
    static MTL::DepthStencilState* defaultDepthStencilState = nullptr;
    
    if (!defaultDepthStencilState) {
        MTL::DepthStencilDescriptor* depthDescriptor = MTL::DepthStencilDescriptor::alloc()->init();
        depthDescriptor->setDepthCompareFunction(MTL::CompareFunctionLessEqual);
        depthDescriptor->setDepthWriteEnabled(true);
        defaultDepthStencilState = device->newDepthStencilState(depthDescriptor);
        depthDescriptor->release();
    }
    
    return defaultDepthStencilState;
}

void Renderer::makeResources()
{
    FT_Init_FreeType(&(this->ft));

    tree::TreeStack::pushTree(&rootTree);

    index();
}

void Renderer::registerInspector(Inspector::Inspector& inspector)
{
    if constexpr (GUI_INSPECTOR_ENABLED) {
        tree::TreeStack::pushTree(&rootTree);
        inspector.visualizer();
    }
}

void Renderer::draw() {
    rootTree.animationManager.advance(std::chrono::duration<double>(clock.now().time_since_epoch()).count());
    auto frameInfo = getFrameInfo();
    auto appliedWrites = rootTree.applyWrites(ctx);
    if (!rootTree.requiresFrame(frameInfo)) return;

    instrumentation::FrameTimer frameTimer{ctx.frameIndex};

    NS::AutoreleasePool* autoreleasePool = NS::AutoreleasePool::alloc()->init();
    
    {
        instrumentation::PhaseTimer timer{instrumentation::Phase::GpuWait};
        this->frameSemaphore.acquire();
    }

    MTL::CommandBuffer* commandBuffer = commandQueue->commandBuffer();
    MTL::RenderPassDescriptor* renderPassDescriptor = nullptr;
    
    // renderCommandEncoder->setDepthStencilState(getDefaultDepthStencilState());
    uint64_t frameIndex = ctx.frameIndex;

    auto ts1 = clock.now();
    
    {
        instrumentation::PhaseTimer timer{instrumentation::Phase::Update};
        rootTree.update(frameInfo, frameIndex);
    }
    appliedWrites.reset();
    
    {
        instrumentation::PhaseTimer timer{instrumentation::Phase::DrawableWait};
        renderPassDescriptor = view->currentRenderPassDescriptor();
    }

    MTL::RenderCommandEncoder* renderCommandEncoder = commandBuffer->renderCommandEncoder(renderPassDescriptor);
    
    {
        instrumentation::PhaseTimer timer{instrumentation::Phase::Render};
        rootTree.render(renderCommandEncoder);
    }

    auto ts2 = clock.now();
    auto micros = std::chrono::duration_cast<std::chrono::microseconds>(ts2 - ts1).count();

    windowSum -= samples[sampleIndex % WINDOW_SIZE];
    samples[sampleIndex % WINDOW_SIZE] = micros;
    windowSum += micros;

    ++sampleIndex;
    ++totalSamples;

    renderCommandEncoder->endEncoding();
    ctx.frameIndex = frameIndex + 1;
    
    std::function<void(MTL::CommandBuffer*)> completedHandler = [this](MTL::CommandBuffer* commandBuffer){
        this->frameSemaphore.release();
    };

  
    commandBuffer->addCompletedHandler(completedHandler);
    commandBuffer->presentDrawable(view->currentDrawable());
    commandBuffer->commit();
    
    autoreleasePool->release();
}

FrameInfo Renderer::getFramePixelSize() {
    auto frameDimensions = this->view->drawableSize();

    return {.width=static_cast<float>(frameDimensions.width), .height=static_cast<float>(frameDimensions.height)};
}

FrameInfo Renderer::getFrameInfo() {
    auto frameDimensions = this->view->drawableSize();
    auto scale = AppKit_Extensions::getContentScaleFactor(reinterpret_cast<void*>(this->view));

    return {.width=static_cast<float>(frameDimensions.width)/2.0f, .height=static_cast<float>(frameDimensions.height)/2.0f, .scale = scale};
}

void Renderer::makeCurrent() {
    current = this;
}

bool Renderer::hasActiveRenderer() {
    return current != nullptr;
}

Renderer& Renderer::active()
{
    return *current;
}


Renderer::~Renderer() {
    commandQueue->release();
    FT_Done_FreeType(ft);
}
