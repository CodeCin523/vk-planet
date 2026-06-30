find_package(Vulkan REQUIRED)
set(Vulkan_DIRS ${Vulkan_INCLUDE_DIRS})
set(Vulkan_LIBS ${Vulkan_LIBRARIES})

find_package(SDL3 REQUIRED CONFIG)
set(SDL_LIBS SDL3::SDL3)
