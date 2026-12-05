#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vk_mem_alloc.h>

class Application {
private:

    constexpr static uint32_t VulkanVersion {VK_API_VERSION_1_4};

    uint32_t width = 1280;
    uint32_t height = 720;
    GLFWwindow* window = nullptr;

    // vulkan core
    VkInstance vulkanInstance = nullptr;
    VkPhysicalDevice physicalDevice = nullptr;
    VkDevice device = nullptr;
    VkSurfaceKHR surface = nullptr;
    VmaAllocator vmaAllocator = nullptr;

    // queue related
    uint32_t gfxQueueFamIdx = UINT32_MAX;
    VkQueue gfxQueue = nullptr;

    static void error_callback(int error, const char* description);
    static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
        void *pUserData
    );

    bool initializeVulkan();
    bool createVulkanInstance();
    bool createSurface();
    VkPhysicalDevice findPhysicalDevice();
    bool findGraphicsQueue();
    bool createDevice(VkPhysicalDevice physicalDevice);
    bool initializeVMA();
    void render();
public:
    bool initialize();
    void shutdown();
    void run();
};