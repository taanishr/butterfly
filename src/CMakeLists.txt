find_package(Freetype REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(PNG REQUIRED)
find_package(BZip2 REQUIRED)
find_package(ZLIB REQUIRED)

pkg_check_modules(HarfBuzz REQUIRED IMPORTED_TARGET harfbuzz)
pkg_check_modules(Resvg REQUIRED IMPORTED_TARGET resvg)
pkg_check_modules(SheenBidi REQUIRED IMPORTED_TARGET sheenbidi)

find_library(METAL_FRAMEWORK Metal REQUIRED)
find_library(METALKIT_FRAMEWORK MetalKit REQUIRED)
find_library(IMAGEIO_FRAMEWORK ImageIO REQUIRED)
find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
find_library(APPKIT_FRAMEWORK AppKit REQUIRED)
find_library(COCOA_FRAMEWORK Cocoa REQUIRED)

find_program(METAL_COMPILER
    NAMES metal
    HINTS "$ENV{MTL_TOOLS_PATH}"
)
find_program(METALLIB_LINKER
    NAMES metallib
    HINTS "$ENV{MTL_TOOLS_PATH}"
)

if(NOT METAL_COMPILER OR NOT METALLIB_LINKER)
    execute_process(
        COMMAND xcrun -sdk macosx --find metal
        OUTPUT_VARIABLE METAL_COMPILER
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )
    execute_process(
        COMMAND xcrun -sdk macosx --find metallib
        OUTPUT_VARIABLE METALLIB_LINKER
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

set(GUI_SOURCES
    abi/butterfly.cpp
    gui/context/context_manager.cpp
    gui/context/ui_context.cpp
    gui/debug/inspector.cpp
    gui/debug/inspector_runtime.cpp
    gui/debug/instrumentation.cpp
    gui/debug/printers.cpp
    gui/layout/block.cpp
    gui/layout/flex.cpp
    gui/layout/grid.cpp
    gui/layout/inline.cpp
    gui/layout/inline_formatting.cpp
    gui/layout/margin_resolution.cpp
    gui/layout/resolver.cpp
    gui/layout/sizing.cpp
    gui/platform/macos/mtk_texture_loader.cpp
    gui/platform/macos/swift_object.cpp
    gui/platform/macos/window.cpp
    gui/primitives/div.cpp
    gui/primitives/image.cpp
    gui/primitives/svg.cpp
    gui/primitives/text.cpp
    gui/rendering/buffer_allocator.cpp
    gui/rendering/color.cpp
    gui/rendering/renderer.cpp
    gui/rendering/sdf_helpers.cpp
    gui/server/interpreter.cpp
    gui/server/message_thread.cpp
    gui/server/properties.cpp
    gui/startup.cpp
    gui/text/bidi.cpp
    gui/text/glyph_cache.cpp
    gui/text/glyphs.cpp
    gui/text/text_bidi.cpp
    gui/text/text_shaper.cpp
    gui/tree/element.cpp
    gui/tree/render_tree.cpp
    gui/tree/tree_manager.cpp
    gui/tree/tree_node.cpp
    protocol/framing.cpp
    protocol/serialization.cpp
    transport/transport.cpp
)

set(METAL_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/gui/rendering/shaders")
set(METAL_SOURCES
    common.metal
    div_shaders.metal
    image_shaders.metal
    text_shaders.metal
)

set(METAL_AIR_FILES)
foreach(shader IN LISTS METAL_SOURCES)
    get_filename_component(shader_name "${shader}" NAME_WE)
    set(air_file "${PROJECT_BINARY_DIR}/shaders/${shader_name}.air")
    add_custom_command(
        OUTPUT "${air_file}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${PROJECT_BINARY_DIR}/shaders"
        COMMAND "${METAL_COMPILER}"
            -c "${METAL_SOURCE_DIR}/${shader}"
            -fmodules-cache-path="${PROJECT_BINARY_DIR}/module-cache"
            -o "${air_file}"
        DEPENDS
            "${METAL_SOURCE_DIR}/${shader}"
            "${METAL_SOURCE_DIR}/common.metal"
        VERBATIM
    )
    list(APPEND METAL_AIR_FILES "${air_file}")
endforeach()

set(GUI_METALLIB "${PROJECT_BINARY_DIR}/default.metallib")
add_custom_command(
    OUTPUT "${GUI_METALLIB}"
    COMMAND "${METALLIB_LINKER}" ${METAL_AIR_FILES} -o "${GUI_METALLIB}"
    DEPENDS ${METAL_AIR_FILES}
    VERBATIM
)
add_custom_target(gui_metallib DEPENDS "${GUI_METALLIB}")

add_library(butterfly SHARED ${GUI_SOURCES})
add_dependencies(butterfly gui_apple_extensions gui_metallib)
set_target_properties(butterfly PROPERTIES
    CXX_EXTENSIONS NO
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
)

add_executable(butterfly-gui gui/main.cpp)
target_compile_features(butterfly-gui PRIVATE cxx_std_26)
target_include_directories(butterfly-gui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(butterfly-gui PRIVATE butterfly)
set_target_properties(butterfly-gui PROPERTIES
    CXX_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
)

# NodeBuilder still includes GUI headers until it moves to the C ABI.
add_library(gui_config INTERFACE)
target_compile_features(gui_config INTERFACE cxx_std_26)
target_compile_definitions(gui_config INTERFACE
    GUI_ENABLE_INSPECTOR=$<BOOL:${GUI_ENABLE_INSPECTOR}>
    GUI_ENABLE_INSTRUMENTATION=$<BOOL:${GUI_ENABLE_INSTRUMENTATION}>
    GUI_FRAME_WIDTH=${GUI_FRAME_WIDTH}
    GUI_FRAME_HEIGHT=${GUI_FRAME_HEIGHT}
    _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE
)

target_compile_options(gui_config INTERFACE -fno-objc-arc)

if(GUI_PROFILE)
    target_compile_options(gui_config INTERFACE -fno-omit-frame-pointer)
endif()

if(GUI_ASAN)
    target_compile_options(gui_config INTERFACE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(gui_config INTERFACE -fsanitize=address)
endif()

target_include_directories(gui_config INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/include"
    "${METAL_CPP_ROOT}"
    "${METAL_CPP_EXTENSIONS_ROOT}"
)

target_link_libraries(gui_config INTERFACE
    PkgConfig::SheenBidi
    Freetype::Freetype
    PkgConfig::HarfBuzz
    PkgConfig::Resvg
    PNG::PNG
    BZip2::BZip2
    ZLIB::ZLIB
)

target_include_directories(butterfly PUBLIC "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(butterfly PRIVATE
    gui_config
    "${APPKIT_EXTENSIONS_LIBRARY}"
    "${MTK_EXTENSIONS_LIBRARY}"
    "${METAL_FRAMEWORK}"
    "${METALKIT_FRAMEWORK}"
    "${IMAGEIO_FRAMEWORK}"
    "${FOUNDATION_FRAMEWORK}"
    "${QUARTZCORE_FRAMEWORK}"
    "${APPKIT_FRAMEWORK}"
    "${COCOA_FRAMEWORK}"
    swiftCore
    swiftMetal
    swiftMetalKit
    swiftFoundation
    swiftQuartzCore
    swiftAppKit
)

target_link_directories(butterfly PRIVATE
    /usr/lib/swift
    /opt/homebrew/opt/llvm/lib/c++
)

target_link_options(butterfly PRIVATE
    "LINKER:-rpath,/usr/lib/swift"
    "LINKER:-rpath,/opt/homebrew/opt/llvm/lib/c++"
)
