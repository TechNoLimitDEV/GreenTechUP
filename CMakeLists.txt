cmake_minimum_required(VERSION 3.25)

project(GreenTechUP
    VERSION 0.6.0
    DESCRIPTION "GreenTech RolePlay graphics diagnostics, WebGPU lab, and D3D9On12 research"
    LANGUAGES CXX
)

if(NOT WIN32)
    message(FATAL_ERROR "GreenTechUP currently supports Windows only.")
endif()

option(GREENTECHUP_ENABLE_CUDA "Build the optional CUDA / D3D11 interop diagnostic" OFF)

add_executable(GreenTechUPDiagnostics
    src/main.cpp
    src/graphics/d3d11on12_probe.cpp
    src/graphics/d3d9on12_probe.cpp
    src/diagnostics/window_discovery.cpp
    src/diagnostics/process_inspection.cpp
)

if(GREENTECHUP_ENABLE_CUDA)
    find_package(CUDAToolkit REQUIRED)
    target_sources(GreenTechUPDiagnostics PRIVATE src/diagnostics/cuda_d3d11_probe.cpp)
    target_compile_definitions(GreenTechUPDiagnostics PRIVATE GREENTECHUP_HAS_CUDA=1)
    target_link_libraries(GreenTechUPDiagnostics PRIVATE CUDA::cudart)
endif()

target_compile_features(GreenTechUPDiagnostics PRIVATE cxx_std_20)
target_compile_definitions(GreenTechUPDiagnostics PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    GREENTECHUP_VERSION=L\"${PROJECT_VERSION}\"
)

target_include_directories(GreenTechUPDiagnostics PRIVATE src)
target_link_libraries(GreenTechUPDiagnostics PRIVATE d3d9 d3d11 d3d12 dxgi)

set_target_properties(GreenTechUPDiagnostics PROPERTIES
    OUTPUT_NAME "GreenTechUP-Diagnostics"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(config Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config}" config_upper)
    set_target_properties(GreenTechUPDiagnostics PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/bin/${config}"
    )
endforeach()

if(MSVC)
    target_compile_options(GreenTechUPDiagnostics PRIVATE
        /W4
        /permissive-
        /EHsc
        /utf-8
        /Zc:__cplusplus
    )
endif()

include(FetchContent)
FetchContent_Declare(sdlvc
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.28/SDL3-devel-3.2.28-VC.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR unused)
FetchContent_MakeAvailable(sdlvc)
add_executable(GreenTechUP-Capture src/capture.cpp)
target_compile_features(GreenTechUP-Capture PRIVATE cxx_std_20)
target_compile_options(GreenTechUP-Capture PRIVATE /utf-8 /permissive- /bigobj /EHsc)
target_compile_definitions(GreenTechUP-Capture PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(GreenTechUP-Capture PRIVATE "${sdlvc_SOURCE_DIR}/include")
target_link_libraries(GreenTechUP-Capture PRIVATE windowsapp d3d11 "${sdlvc_SOURCE_DIR}/lib/x64/SDL3.lib")
set_target_properties(GreenTechUP-Capture PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin" MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_custom_command(TARGET GreenTechUP-Capture POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${sdlvc_SOURCE_DIR}/lib/x64/SDL3.dll" "$<TARGET_FILE_DIR:GreenTechUP-Capture>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${sdlvc_SOURCE_DIR}/LICENSE.txt" "$<TARGET_FILE_DIR:GreenTechUP-Capture>/SDL3-LICENSE.txt")

include(src/fx/shaders.cmake)

include(src/fx/temporal.cmake)
