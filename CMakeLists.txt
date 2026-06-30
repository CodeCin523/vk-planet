cmake_minimum_required(VERSION 3.20)

#variables
set(NAME test)
set(VERSION_MAJOR 1)
set(VERSION_MINOR 2)

project(${NAME} VERSION ${VERSION_MAJOR}.${VERSION_MINOR})

include(Includes.cmake)

# GLM (header-only, fetch if not found)
find_package(glm QUIET)
if(NOT glm_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
    )
    FetchContent_MakeAvailable(glm)
endif()

file(GLOB SOURCES
#vendored single-header/single-file libraries (one level deep only, avoids fastgltf internals)
    includes/*/*.h
    includes/*/*.hpp
    includes/*/*.cpp
#imgui core
    includes/imgui-master/*.h
    includes/imgui-master/*.cpp
#imgui backends (SDL3 only)
    includes/imgui-master/backends/imgui_impl_sdl3.h
    includes/imgui-master/backends/imgui_impl_sdl3.cpp
    includes/imgui-master/backends/imgui_impl_vulkan.h
    includes/imgui-master/backends/imgui_impl_vulkan.cpp
#custom files
    src/*.h
    src/*.cpp
    src/*/*.h
    src/*/*.cpp
    src/*/*/*.h
    src/*/*/*.cpp
)

add_executable(${NAME} ${SOURCES})
set_property(TARGET ${NAME} PROPERTY CXX_STANDARD 20)
target_compile_definitions(${NAME} PRIVATE GLM_ENABLE_EXPERIMENTAL)

#configure the setting file
configure_file(src/setting.h.in setting.h)
#link the setting file
target_include_directories(${NAME} PUBLIC ${PROJECT_BINARY_DIR})

#directory
target_include_directories(${NAME} PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/worldGen"
    "${PROJECT_SOURCE_DIR}/includes"
    "${PROJECT_SOURCE_DIR}/includes/vulkan"
    "${PROJECT_SOURCE_DIR}/includes/imgui-master"
    "${PROJECT_SOURCE_DIR}/includes/fastgltf/include"
    ${Vulkan_DIRS}
)
add_subdirectory(includes/fastgltf EXCLUDE_FROM_ALL)
# GCC 15 added stricter template body checks; the bundled simdjson inside fastgltf triggers them
target_compile_options(fastgltf PRIVATE -Wno-template-body)
target_compile_options(fastgltf_simdjson PRIVATE -Wno-template-body)

# Copy assets to build dir at configure time (large files, infrequently changed)
file(COPY "${PROJECT_SOURCE_DIR}/assets" DESTINATION "${PROJECT_BINARY_DIR}")

# Copy shaders and worldGen after each build (small files, frequently changed)
add_custom_command(TARGET ${NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/shaders" "${PROJECT_BINARY_DIR}/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/worldGen" "${PROJECT_BINARY_DIR}/worldGen"
    COMMENT "Copying shaders and worldGen to build dir"
)

#link library
target_link_libraries(${NAME} PRIVATE
    ${Vulkan_LIBS}
    ${SDL_LIBS}
    fastgltf
    glm::glm
)
