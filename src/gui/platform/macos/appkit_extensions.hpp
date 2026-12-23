#include <cstdint>

namespace AppKit_Extensions {
    extern "C" void setTitleBarTransparent(void* windowPtr);
    extern "C" void setWindowTransparent(void* windowPtr);
    extern "C" void setMaximumDrawableCount(void* viewPtr, int count);
    extern "C" void setDepthStencilStorageMode(void* viewPtr, uint32_t mode);
    extern "C" void setSyncEnabled(void* viewPtr, bool enabled);
    extern "C" float getContentScaleFactor(void* viewPtr);
    extern "C" bool openURL(const char* urlString);
}