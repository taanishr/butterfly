add_executable(example wikipedia.cpp)
target_link_libraries(example PRIVATE butterfly_cpp)
set_target_properties(example PROPERTIES
    CXX_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
)
