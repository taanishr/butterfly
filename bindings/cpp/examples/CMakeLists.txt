add_executable(example layout_test_scenes.cpp)
target_link_libraries(example PRIVATE butterfly_cpp)
set_target_properties(example PROPERTIES
    CXX_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
)
