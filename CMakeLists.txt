cmake_minimum_required(VERSION 3.25)

project(GreenTechUP
    VERSION 0.2.0
    DESCRIPTION "GreenTech RolePlay graphics diagnostics and native renderer research"
    LANGUAGES CXX
)

if(NOT WIN32)
    message(FATAL_ERROR "GreenTechUP currently supports Windows only.")
endif()

option(GREENTECHUP_ENABLE_CUDA "Build the optional CUDA / D3D11 interop diagnostic" OFF)

add_executable(GreenTechUP
    src/main.cpp
    src/graphics/d3d11on12_probe.cpp
    src/diagnostics/window_discovery.cpp
    src/diagnostics/process_inspection.cpp
)

if(GREENTECHUP_ENABLE_CUDA)
    find_package(CUDAToolkit REQUIRED)
    target_sources(GreenTechUP PRIVATE src/diagnostics/cuda_d3d11_probe.cpp)
    target_compile_definitions(GreenTechUP PRIVATE GREENTECHUP_HAS_CUDA=1)
    target_link_libraries(GreenTechUP PRIVATE CUDA::cudart)
endif()

target_compile_features(GreenTechUP PRIVATE cxx_std_20)
target_compile_definitions(GreenTechUP PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    GREENTECHUP_VERSION=L\"${PROJECT_VERSION}\"
)

target_include_directories(GreenTechUP PRIVATE src)
target_link_libraries(GreenTechUP PRIVATE d3d11 d3d12 dxgi)

set_target_properties(GreenTechUP PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(config Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config}" config_upper)
    set_target_properties(GreenTechUP PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/bin/${config}"
    )
endforeach()

if(MSVC)
    target_compile_options(GreenTechUP PRIVATE
        /W4
        /permissive-
        /EHsc
        /utf-8
        /Zc:__cplusplus
    )
endif()
