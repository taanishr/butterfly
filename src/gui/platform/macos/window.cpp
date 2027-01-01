//
//  window.cpp
//  font-rendeirng
//
//  Created by Taanish Reja on 7/21/25.
//



#include "window.hpp"
#include "appkit_extensions.hpp"
#include "gui/input/events.hpp"
#include "gui/context/context_manager.hpp"
#include "gui/rendering/renderer.hpp"
#include "gui/rendering/renderer_constants.hpp"
#include "gui/server/message_thread.hpp"
#include "protocol/framing.hpp"
#include <CoreFoundation/CFCGTypes.h>
#include <memory>
#include <objc/message.h>
#include <objc/objc.h>
#include <print>
#include "gui/platform/macos/metal_imports.hpp"

// refactor objective c into a cleaner interface? maybe a struct with key funcs?
HandlerState hs {};

using gui::ContextManager;
using gui::EventType;
using gui::FocusPayload;
using gui::KeyboardPayload;
using gui::Modifiers;
using gui::MouseButton;
using gui::MousePayload;
using gui::ScrollPayload;
using tree::DirtyBits;

using KeyCodeFunc = unsigned short(*)(id, SEL);
using LocationFunc = CGPoint(*)(id, SEL);
using ScrollWheelFunc = CGFloat(*)(id, SEL);
using ModifierFlagsFunc = unsigned long(*)(id, SEL);
using ButtonNumberFunc = long(*)(id, SEL);

namespace {

constexpr unsigned long NSEventModifierFlagShift = 1UL << 17;
constexpr unsigned long NSEventModifierFlagControl = 1UL << 18;
constexpr unsigned long NSEventModifierFlagOption = 1UL << 19;
constexpr unsigned long NSEventModifierFlagCommand = 1UL << 20;

Modifiers modifiersFromEvent(id event) {
    ModifierFlagsFunc f = reinterpret_cast<ModifierFlagsFunc>(objc_msgSend);
    auto flags = f(event, sel_registerName("modifierFlags"));

    return Modifiers{
        .shift = (flags & NSEventModifierFlagShift) != 0,
        .ctrl = (flags & NSEventModifierFlagControl) != 0,
        .alt = (flags & NSEventModifierFlagOption) != 0,
        .meta = (flags & NSEventModifierFlagCommand) != 0
    };
}

MouseButton mouseButtonFromEvent(id event) {
    ButtonNumberFunc f = reinterpret_cast<ButtonNumberFunc>(objc_msgSend);
    auto buttonNumber = f(event, sel_registerName("buttonNumber"));

    if (buttonNumber == 1) return MouseButton::Right;
    if (buttonNumber == 2) return MouseButton::Middle;
    return MouseButton::Left;
}

simd_float2 toViewPoint(float x, float y, float height) {
    return simd_float2{x, height - y};
}

}

extern "C" bool acceptsFirstResponder(id self, SEL _cmd) {
    return true;
}

extern "C" void keyDown(id self, SEL _cmd, id event) {
    KeyCodeFunc f = reinterpret_cast<KeyCodeFunc>(objc_msgSend);
    hs.keyDownHandler(static_cast<int>(f(event, sel_registerName("keyCode"))), modifiersFromEvent(event));
}

extern "C" void keyUp(id self, SEL _cmd, id event) {
    KeyCodeFunc f = reinterpret_cast<KeyCodeFunc>(objc_msgSend);
    hs.keyUpHandler(static_cast<int>(f(event, sel_registerName("keyCode"))), modifiersFromEvent(event));
}

extern "C" void mouseDown(id self, SEL _cmd, id event) {
    LocationFunc f = reinterpret_cast<LocationFunc>(objc_msgSend);
    auto point = f(event, sel_registerName("locationInWindow"));
    
    hs.mouseDownHandler(point.x, point.y, mouseButtonFromEvent(event), modifiersFromEvent(event));
}

extern "C" void mouseUp(id self, SEL _cmd, id event) {
    LocationFunc f = reinterpret_cast<LocationFunc>(objc_msgSend);
    auto point = f(event, sel_registerName("locationInWindow"));

    hs.mouseUpHandler(point.x, point.y, mouseButtonFromEvent(event), modifiersFromEvent(event));
}

extern "C" void mouseMoved(id self, SEL _cmd, id event) {
    LocationFunc f = reinterpret_cast<LocationFunc>(objc_msgSend);
    auto point = f(event, sel_registerName("locationInWindow"));

    hs.mouseMovedHandler(point.x, point.y, modifiersFromEvent(event));
}

extern "C" void mouseDragged(id self, SEL _cmd, id event) {
    LocationFunc f = reinterpret_cast<LocationFunc>(objc_msgSend);
    auto point = f(event, sel_registerName("locationInWindow"));

    hs.mouseDraggedHandler(point.x, point.y, mouseButtonFromEvent(event), modifiersFromEvent(event));
}

extern "C" void scrollWheel(id self, SEL _cmd, id event) {
    ScrollWheelFunc f = reinterpret_cast<ScrollWheelFunc>(objc_msgSend);
    LocationFunc pointFunc = reinterpret_cast<LocationFunc>(objc_msgSend);
    auto deltaX = f(event, sel_registerName("scrollingDeltaX"));
    auto deltaY = f(event, sel_registerName("scrollingDeltaY"));
    auto point = pointFunc(event, sel_registerName("locationInWindow"));

    hs.scrollWheelHandler(deltaX, deltaY, point.x, point.y, modifiersFromEvent(event));
}

MTKViewDelegate::MTKViewDelegate(MTL::Device* device, MTK::View* view):
    view{view},
    renderer{new Renderer{device, view}},
    cv{},
    m{},
    ready{false}
{
    renderer->makeCurrent();
    resizeThread = std::thread(&MTKViewDelegate::resizeWatcher, this);
}

void MTKViewDelegate::resizeWatcher() {
    while (true) {
        std::unique_lock<std::mutex> lock(m);

        cv.wait_for(lock, std::chrono::milliseconds(100), [&] { return ready; });
        if (!ready) continue;

        ready = false;
        lock.unlock();
        ContextManager::getContext().updateView();
    }

}

void MTKViewDelegate::drawableSizeWillChange(MTK::View* view, CGSize frameSize) {
    std::lock_guard<std::mutex> lock(m);
    ready = true;
    cv.notify_one();
}


MTKViewDelegate::~MTKViewDelegate() {

    if (resizeThread.joinable()) {
        resizeThread.join();
    }
}


void MTKViewDelegate::drawInMTKView(MTK::View* view)
{
     renderer->draw();
}


AppDelegate::AppDelegate(transport::ConnectionManager& connections, transport::ConnectionID connection, transport::ConnectionID eventConnection):
    connections{connections},
    connection{connection},
    eventConnection{eventConnection}
{
}


AppDelegate::~AppDelegate()
{
    window->release();
    view->release();
    device->release();
}

void AppDelegate::applicationWillFinishLaunching(NS::Notification* notification)
{
    NS::Application* app = reinterpret_cast<NS::Application*>(notification->object());
    app->setActivationPolicy(NS::ActivationPolicyRegular);
}

void AppDelegate::sendEvent(const tree::TreeNode* target, EventType type, gui::EventPayload payload) {
    std::vector<messages::Known> candidates;
    std::vector<messages::Known> listening;
    for (const auto* node = target; node; node = node->parent) {
        candidates.push_back({node->id});
        if (node->listeners.contains(type)) {
            listening.push_back({node->id});
        }
    }

    messages::Event event{type, std::move(candidates), payload};
    if (inspector) {
        inspector->observe(event);
    }

    if (listening.empty()) {
        return;
    }
    event.candidates = std::move(listening);
    transport::append(connections, eventConnection, messages::frame(0, event));
}

void AppDelegate::setFocused(uint64_t nodeId) {
    if (focused == nodeId) {
        return;
    }

    auto& nodes = viewDelegate->renderer->rootTree.nodesById;
    const auto oldFocused = focused;
    focused = nodeId;

    if (oldFocused && nodes.contains(*oldFocused)) {
        sendEvent(nodes.at(*oldFocused), EventType::Blur, FocusPayload{});
    }

    if (nodes.contains(nodeId)) {
        sendEvent(nodes.at(nodeId), EventType::Focus, FocusPayload{});
    }
}

tree::TreeNode* AppDelegate::hitTest(float x, float y, simd_float2& testPoint) {
    auto frameInfo = viewDelegate->renderer->getFrameInfo();
    testPoint = toViewPoint(x, y, frameInfo.height);

    auto& currTree = viewDelegate->renderer->rootTree;
    auto* root = currTree.getRoot();
    if (!root) return nullptr;

    return currTree.hitTestRecursive(root, testPoint);
}

void AppDelegate::applicationDidFinishLaunching(NS::Notification* notification)
{
    constexpr CGFloat frameWidth = GUI_FRAME_WIDTH;
    constexpr CGFloat frameHeight = GUI_FRAME_HEIGHT;
    CGRect frame = CGRect{{0.0, 0.0}, {frameWidth, frameHeight}};
    
    window = NS::Window::alloc()->init(
                frame,
                NS::WindowStyleMaskClosable|NS::WindowStyleMaskTitled|NS::WindowStyleMaskMiniaturizable|NS::WindowStyleMaskResizable,
                NS::BackingStoreBuffered,
                false
            );
    
    device = MTL::CreateSystemDefaultDevice();

    view = MTK::View::alloc()->init(frame, device);
    

    //    view->setClearColor(MTL::ClearColor::Make(0.33,0.28,0.78,0.3));
        view->setClearColor(MTL::ClearColor::Make(0,0,0,0.3));
    //    view->setClearColor(MTL::ClearColor::Make(0.33,0.33,0.33,0.33));
    
    view->setColorPixelFormat(MTL::PixelFormat::PixelFormatRGBA8Unorm);
    AppKit_Extensions::setDepthStencilStorageMode(reinterpret_cast<void*>(view),  static_cast<uint32_t>(MTL::StorageModeMemoryless));
    view->setDepthStencilPixelFormat(MTL::PixelFormat::PixelFormatDepth32Float);
    AppKit_Extensions::setMaximumDrawableCount(reinterpret_cast<void*>(view), MaxOutstandingFrameCount);
    
    window->setContentView(view);

    gui::ContextManager::initContext(device, view);

    viewDelegate = std::make_unique<MTKViewDelegate>(device,view);

    if constexpr (GUI_INSPECTOR_ENABLED) {
        inspector.emplace();
    }

    auto& tree = viewDelegate->renderer->rootTree;
    std::thread{messageThread, std::ref(connections), connection, std::ref(tree.writeChannel), std::ref(tree.snapshotChannel)}.detach();

    view->setDelegate(viewDelegate.get());
    
    // adding input!!!
    id objcInstance = reinterpret_cast<id>(view);
    Class cls = object_getClass(objcInstance);

    
    hs.keyDownHandler = [this](int keyCode, Modifiers modifiers){
        auto& nodes = this->viewDelegate->renderer->rootTree.nodesById;
        if (this->focused && nodes.contains(*this->focused)) {
            this->sendEvent(nodes.at(*this->focused), EventType::KeyDown, KeyboardPayload{
                .keyCode = keyCode,
                .modifiers = modifiers
            });
        }
    };

    hs.keyUpHandler = [this](int keyCode, Modifiers modifiers){
        auto& nodes = this->viewDelegate->renderer->rootTree.nodesById;
        if (this->focused && nodes.contains(*this->focused)) {
            this->sendEvent(nodes.at(*this->focused), EventType::KeyUp, KeyboardPayload{
                .keyCode = keyCode,
                .modifiers = modifiers
            });
        }
    };

    hs.mouseDownHandler = [this](float x, float y, MouseButton button, Modifiers modifiers){
        simd_float2 testPoint{0.0f, 0.0f};
        auto* htnode = this->hitTest(x, y, testPoint);
        if (!htnode) {
            this->mouseDownTarget.reset();
            return;
        }

        this->mouseDownTarget = htnode->id;
        this->setFocused(htnode->id);
        this->sendEvent(htnode, EventType::MouseDown, MousePayload{
            .position = testPoint,
            .button = button,
            .modifiers = modifiers
        });
    };

    hs.mouseUpHandler = [this](float x, float y, MouseButton button, Modifiers modifiers){
        simd_float2 testPoint{0.0f, 0.0f};
        auto* htnode = this->hitTest(x, y, testPoint);
        if (!htnode) {
            this->mouseDownTarget.reset();
            return;
        }

        MousePayload payload{
            .position = testPoint,
            .button = button,
            .modifiers = modifiers
        };

        this->sendEvent(htnode, EventType::MouseUp, payload);

        if (this->mouseDownTarget == htnode->id) {
            this->sendEvent(htnode, EventType::Click, payload);
        }

        this->mouseDownTarget.reset();
    };

    hs.mouseMovedHandler = [this](float x, float y, Modifiers modifiers){
        simd_float2 testPoint{0.0f, 0.0f};
        auto* htnode = this->hitTest(x, y, testPoint);

        MousePayload payload{
            .position = testPoint,
            .button = MouseButton::None,
            .modifiers = modifiers
        };

        std::optional<uint64_t> hitId;
        if (htnode) {
            hitId = htnode->id;
        }

        if (this->hovered != hitId) {
            auto& nodes = this->viewDelegate->renderer->rootTree.nodesById;
            if (this->hovered && nodes.contains(*this->hovered)) {
                this->sendEvent(nodes.at(*this->hovered), EventType::MouseLeave, payload);
            }

            this->hovered = hitId;

            if (htnode) {
                this->sendEvent(htnode, EventType::MouseEnter, payload);
            }
        }

        if (htnode) {
            this->sendEvent(htnode, EventType::MouseMove, payload);
        }
    };

    hs.mouseDraggedHandler = [this](float x, float y, MouseButton button, Modifiers modifiers){
        auto& nodes = this->viewDelegate->renderer->rootTree.nodesById;
        if (!this->mouseDownTarget || !nodes.contains(*this->mouseDownTarget)) {
            return;
        }

        simd_float2 testPoint{0.0f, 0.0f};
        this->hitTest(x, y, testPoint);

        this->sendEvent(nodes.at(*this->mouseDownTarget), EventType::MouseDrag, MousePayload{
            .position = testPoint,
            .button = button,
            .modifiers = modifiers
        });
    };

    hs.scrollWheelHandler = [this](float dx, float dy, float x, float y, Modifiers modifiers) {
        simd_float2 testPoint{0.0f, 0.0f};
        auto* scrollNode = this->hitTest(x, y, testPoint);

        auto& currTree = this->viewDelegate->renderer->rootTree;
        auto* root = currTree.getRoot();
        if (!root) return;

        if (!scrollNode) {
            scrollNode = root;
        }

        this->sendEvent(scrollNode, EventType::ScrollWheel, ScrollPayload{
            .position = testPoint,
            .dx = dx,
            .dy = dy,
            .modifiers = modifiers
        });

        while (scrollNode && scrollNode->shared.overflow != style::Overflow::Scroll) {
            scrollNode = scrollNode->parent;
        }
        if (!scrollNode) return;

        const auto oldOffset = scrollNode->scrollOffset;
        const float maxScrollX = std::max(0.0f, scrollNode->scrollContentSize.x - scrollNode->scrollViewportSize.x);
        const float maxScrollY = std::max(0.0f, scrollNode->scrollContentSize.y - scrollNode->scrollViewportSize.y);
        scrollNode->scrollOffset.x = std::clamp(oldOffset.x - dx, 0.0f, maxScrollX);
        scrollNode->scrollOffset.y = std::clamp(oldOffset.y - dy, 0.0f, maxScrollY);

        if (oldOffset.x != scrollNode->scrollOffset.x || oldOffset.y != scrollNode->scrollOffset.y) {
            currTree.markDirty(scrollNode,
                DirtyBits::PostLayout | DirtyBits::Finalize);
        }
    };

    class_addMethod(cls, sel_registerName("acceptsFirstResponder"),
                    reinterpret_cast<IMP>(acceptsFirstResponder), "B@:");
    class_addMethod( cls , sel_registerName("keyDown:"), reinterpret_cast<IMP>(keyDown), "v@:@");
    class_addMethod( cls , sel_registerName("keyUp:"), reinterpret_cast<IMP>(keyUp), "v@:@");
    class_addMethod( cls , sel_registerName("mouseDown:"), reinterpret_cast<IMP>(mouseDown), "v@:@");
    class_addMethod( cls , sel_registerName("rightMouseDown:"), reinterpret_cast<IMP>(mouseDown), "v@:@");
    class_addMethod( cls , sel_registerName("otherMouseDown:"), reinterpret_cast<IMP>(mouseDown), "v@:@");
    class_addMethod( cls , sel_registerName("mouseUp:"), reinterpret_cast<IMP>(mouseUp), "v@:@");
    class_addMethod( cls , sel_registerName("rightMouseUp:"), reinterpret_cast<IMP>(mouseUp), "v@:@");
    class_addMethod( cls , sel_registerName("otherMouseUp:"), reinterpret_cast<IMP>(mouseUp), "v@:@");
    class_addMethod( cls , sel_registerName("mouseMoved:"), reinterpret_cast<IMP>(mouseMoved), "v@:@");
    class_addMethod( cls , sel_registerName("mouseDragged:"), reinterpret_cast<IMP>(mouseDragged), "v@:@");
    class_addMethod( cls , sel_registerName("rightMouseDragged:"), reinterpret_cast<IMP>(mouseDragged), "v@:@");
    class_addMethod( cls , sel_registerName("otherMouseDragged:"), reinterpret_cast<IMP>(mouseDragged), "v@:@");
    class_addMethod( cls , sel_registerName("scrollWheel:"), reinterpret_cast<IMP>(scrollWheel), "v@:@");

    using SetBoolFunc = void(*)(id, SEL, bool);
    auto setAcceptsMouseMovedEvents = reinterpret_cast<SetBoolFunc>(objc_msgSend);
    setAcceptsMouseMovedEvents(reinterpret_cast<id>(window), sel_registerName("setAcceptsMouseMovedEvents:"), true);


    
    
    // run some tests (no visual updates)
    // UIContext ctx {this->device, this->view};
    // index(ctx);
    
    
    // window->setTitle(NS::String::string("window", NS::StringEncoding::UTF8StringEncoding ));

    tree.writeChannel.ready.wait(false);
    window->makeKeyAndOrderFront(nullptr);
    view->draw();
    
    // AppKit_Extensions::setTitleBarTransparent(reinterpret_cast<void*>(window));
    // AppKit_Extensions::setWindowTransparent(reinterpret_cast<void*>(window));
    
    NS::Application* app = reinterpret_cast<NS::Application*>(notification->object());
    
    app->activateIgnoringOtherApps(true);
    
}

bool AppDelegate::applicationShouldTerminateAfterLastWindowClosed(NS::Application* sender)
{
    return true;
}
