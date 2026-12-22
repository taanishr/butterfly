add_library(butterfly_cpp STATIC
    butterfly.hpp
    node_builder.cpp
    node_builder.hpp
)

set_target_properties(butterfly_cpp PROPERTIES CXX_EXTENSIONS NO)
target_include_directories(butterfly_cpp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(butterfly_cpp PUBLIC gui_config)
