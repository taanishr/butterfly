//
//  window.hpp
//  gui
//
//  Created by Taanish Reja on 8/20/25.
//

#pragma once
#include <iostream>
#include <functional>
#include "gui/platform/macos/metal_imports.hpp"
#include "gui/rendering/renderer.hpp"
#include <ApplicationServices/ApplicationServices.h>
#include <objc/runtime.h>
#include "gui/debug/inspector.hpp"
#include "gui/input/events.hpp"
#include "transport/transport.hpp"
#include <mutex>
#include <condition_variable>
#include <optional>
#include <thread>

struct HandlerState {
    std::function<void(int keyCode, gui::Modifiers modifiers)> keyDownHandler;
    std::function<void(int keyCode, gui::Modifiers modifiers)> keyUpHandler;
    std::function<void(float x, float y, gui::MouseButton button, gui::Modifiers modifiers)> mouseDownHandler;
    std::function<void(float x, float y, gui::MouseButton button, gui::Modifiers modifiers)> mouseUpHandler;
    std::function<void(float x, float y, gui::Modifiers modifiers)> mouseMovedHandler;
    std::function<void(float x, float y, gui::MouseButton button, gui::Modifiers modifiers)> mouseDraggedHandler;
    std::function<void(float dx, float dy, float x, float y, gui::Modifiers modifiers)> scrollWheelHandler;
};


class MTKViewDelegate : public MTK::ViewDelegate {
public:
    MTKViewDelegate(MTL::Device* device, MTK::View* view);
    ~MTKViewDelegate();

    void resizeWatcher();

    void drawInMTKView(MTK::View* view) override;
    void drawableSizeWillChange(MTK::View* view, CGSize frameSize) override;
    MTK::View* view;
    std::unique_ptr<Renderer> renderer;
    std::condition_variable cv;
    std::mutex m;
    bool ready;
    std::thread resizeThread;
};

class AppDelegate : public NS::ApplicationDelegate {
public:
    AppDelegate(transport::ConnectionManager& connections, transport::ConnectionID connection, transport::ConnectionID eventConnection);
    ~AppDelegate();
    
    void applicationWillFinishLaunching(NS::Notification* notification) override;
    void applicationDidFinishLaunching(NS::Notification* notification) override;
    bool applicationShouldTerminateAfterLastWindowClosed(NS::Application* sender) override;
    void sendEvent(const tree::TreeNode* target, gui::EventType type, gui::EventPayload payload);
    void setFocused(uint64_t nodeId);
    tree::TreeNode* hitTest(float x, float y, simd_float2& testPoint);

    transport::ConnectionManager& connections;
    transport::ConnectionID connection;
    transport::ConnectionID eventConnection;
    NS::Window* window;
    MTK::View* view;
    MTL::Device* device;
    std::optional<uint64_t> focused;
    std::optional<uint64_t> hovered;
    std::optional<uint64_t> mouseDownTarget;
    std::unique_ptr<MTKViewDelegate> viewDelegate;
    std::optional<Inspector::Inspector> inspector;
};
