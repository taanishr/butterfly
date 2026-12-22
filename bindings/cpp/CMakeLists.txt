add_library(butterfly_cpp STATIC
    butterfly.cpp
    butterfly.hpp
    node_builder.cpp
    node_builder.hpp
    runtime.cpp
    runtime.hpp
    types.hpp
)

set_target_properties(butterfly_cpp PROPERTIES CXX_EXTENSIONS NO)
target_include_directories(butterfly_cpp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(butterfly_cpp PUBLIC cxx_std_26)
target_link_libraries(butterfly_cpp PUBLIC butterfly)

add_subdirectory(examples)
