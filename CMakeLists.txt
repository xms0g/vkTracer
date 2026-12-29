cmake_minimum_required(VERSION 3.23)
project(vkt CXX C)

set(CMAKE_CXX_STANDARD 23)

if (APPLE)
    add_compile_options(-gdwarf-4)
    add_definitions(-DVK_ENABLE_BETA_EXTENSIONS)
endif ()

find_package(SDL2 REQUIRED)
if (SDL2_FOUND)
    include_directories(${SDL2_INCLUDE_DIR})
endif()
find_package(Vulkan REQUIRED)
find_program(SLANGC_EXECUTABLE slangc REQUIRED)

set(OpenImageDenoise_DIR "${CMAKE_SOURCE_DIR}/libs/oidn/lib/cmake/OpenImageDenoise")
find_package(OpenImageDenoise REQUIRED)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/slangHelpers.cmake)

file(GLOB_RECURSE SRC "src/*")

set(LIBS_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/libs)

set(STB_IMAGE
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/image/stb_image.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/image/stb_image.h)

set(TINY_OBJ_LOADER
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/tol/tiny_obj_loader.cc
        ${CMAKE_CURRENT_SOURCE_DIR}/libs/tol/tiny_obj_loader.h)

add_executable(${PROJECT_NAME} ${SRC} ${STB_IMAGE} ${TINY_OBJ_LOADER})

target_include_directories(${PROJECT_NAME} PUBLIC ${LIBS_INCLUDE_DIRS} ${GLM_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PRIVATE ${SDL2_LIBRARIES} Vulkan::Vulkan OpenImageDenoise)

add_slang_shader_target(ShaderTarget
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/shaders/main.slang"
        OUTPUT_NAME "main.spv")
add_dependencies(${PROJECT_NAME} ShaderTarget)

target_compile_definitions(${PROJECT_NAME} PRIVATE
        SHADER_BINARY_DIR="${CMAKE_CURRENT_BINARY_DIR}/shaders/"
)
