cmake_minimum_required(VERSION 3.10)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(vulkan_rendering_engine VERSION 1.0)

find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED COMPONENTS shaderc_combined)
find_package(VulkanMemoryAllocator CONFIG REQUIRED)
find_package(glm REQUIRED)

file(GLOB_RECURSE SRC_FILES src/*.cpp)
add_executable(vulkan_rendering_engine main.cpp ${SRC_FILES})
target_include_directories(vulkan_rendering_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(vulkan_rendering_engine PRIVATE 
    glfw 
    Vulkan::Vulkan
    Vulkan::shaderc_combined
    glm::glm)

target_link_libraries(vulkan_rendering_engine PRIVATE GPUOpen::VulkanMemoryAllocator)