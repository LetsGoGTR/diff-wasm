cmake_minimum_required(VERSION 3.10)
project(diff-wasm)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCE_FILES
    src/diff/DiffYaml.cc
    src/diff/DiffPython.cc
    src/diff/DiffText.cc
    src/diff/DiffTreeWasm.cc
    src/DiffService.cc
    src/bindings.cpp
)

# Use WASM-compiled yaml-cpp instead of system yaml-cpp
set(YAML_CPP_INCLUDE_DIR /root/yaml-cpp/include)
set(YAML_CPP_LIBRARY /root/yaml-cpp/build-wasm/libyaml-cpp.a)

# Create the WebAssembly module
add_executable(diff-wasm ${SOURCE_FILES})

# Include directories
target_include_directories(diff-wasm PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${YAML_CPP_INCLUDE_DIR}
)

# Link libraries - jsoncpp source files directly
set(JSONCPP_SRC
    /root/jsoncpp/src/lib_json/json_reader.cpp
    /root/jsoncpp/src/lib_json/json_value.cpp
    /root/jsoncpp/src/lib_json/json_writer.cpp
)

# Add jsoncpp sources to the build
target_sources(diff-wasm PRIVATE ${JSONCPP_SRC})

# Include jsoncpp headers
target_include_directories(diff-wasm PRIVATE /root/jsoncpp/include)

target_link_libraries(diff-wasm
    ${YAML_CPP_LIBRARY}
)

# Emscripten-specific flags
if(EMSCRIPTEN)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fexceptions")
    set_target_properties(diff-wasm PROPERTIES
        COMPILE_FLAGS "-fexceptions"
        LINK_FLAGS "\
            -lembind \
            -s WASM=1 \
            -s MODULARIZE=1 \
            -s EXPORT_NAME='DiffModule' \
            -s ALLOW_MEMORY_GROWTH=1 \
            -s EXPORTED_RUNTIME_METHODS='[\"ccall\",\"cwrap\"]' \
            -s ENVIRONMENT='web,worker,node' \
            -fexceptions \
            -O2 \
            --bind"
    )

    # Output files
    set_target_properties(diff-wasm PROPERTIES
        SUFFIX ".js"
        OUTPUT_NAME "diff-wasm"
    )
endif()

# Installation
install(TARGETS diff-wasm
    RUNTIME DESTINATION dist
)

# Install the generated .wasm file as well
if(EMSCRIPTEN)
    install(FILES "${CMAKE_BINARY_DIR}/diff-wasm.wasm"
        DESTINATION dist
        OPTIONAL
    )
endif()
