#include "application.h"

#include <iostream>
#include <vector>

#define VOLK_IMPLEMENTATION
#include <volk.h>

void Application::error_callback(int error, const char* description) {
    fprintf(stderr, "Error: %s\n", description);
}

void Application::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

VKAPI_ATTR VkBool32 VKAPI_CALL Application::debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void *pUserData) {

        if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
            std::cerr << "Validation Layer: " << pCallbackData->pMessage << std::endl; 
        }

        return VK_FALSE;
    }

bool Application::initializeVulkan() {

    if (!createVulkanInstance()) {
        fprintf(stderr, "Could not create vulkan instance");
        return false;
    }

    if (!createSurface()) {
        fprintf(stderr, "Coudn't create window surface");
        return false;
    }

    if (physicalDevice = findPhysicalDevice(); !physicalDevice) {
        fprintf(stderr, "unable to find an appropriate physical device");
        return false;
    }

    if (!findGraphicsQueue()) {
        fprintf(stderr, "Unable to find a compatible graphics queue");
        return false;
    }

    return true;
}

bool Application::createVulkanInstance() {

    if(volkInitialize() != VK_SUCCESS) {
        fprintf(stderr, "Error Initializing Volk");
        return false;
    }

    VkApplicationInfo appInfo {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Vulkan Rendering Engine",
        .apiVersion = VulkanVersion
    };

    // Get list of extensions
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions;
    glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    std::vector<const char *> requestedLayers {
        "VK_LAYER_KHRONOS_validation"
    };

    VkDebugUtilsMessengerCreateInfoEXT debugInfo {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | 
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debugCallback
    };

    VkInstanceCreateInfo instCreateInfo {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = &debugInfo,
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = static_cast<uint32_t>(requestedLayers.size()),
        .ppEnabledLayerNames = requestedLayers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
        .ppEnabledExtensionNames = extensions.data()
    };

    if (vkCreateInstance(&instCreateInfo, nullptr, &vulkanInstance) != VK_SUCCESS) {
        return false;
    }

    volkLoadInstance(vulkanInstance);
    return true;
}

bool Application::createSurface() {
    if (glfwCreateWindowSurface(vulkanInstance, window, nullptr, &surface) != VK_SUCCESS) {
        return false;
    }

    return true;
}

VkPhysicalDevice Application::findPhysicalDevice() {
    // enumerate all physical devices
    uint32_t physDeviceCount = 0;
    vkEnumeratePhysicalDevices(vulkanInstance, &physDeviceCount, nullptr);
    std::vector<VkPhysicalDevice> physicalDevices(physDeviceCount);
    vkEnumeratePhysicalDevices(vulkanInstance, &physDeviceCount, physicalDevices.data());

    VkPhysicalDevice physicalDevice = nullptr;

    if (physDeviceCount) {
        // default to first GPU, probably your integrated GPU
        physicalDevice = physicalDevices[0];

        // look through the list and see if you have a descrete dGPU
        for (VkPhysicalDevice &pDev : physicalDevices) {
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(pDev, &props);
            if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                physicalDevice = pDev;
                break;
            }
        }
    }

    return physicalDevice;
}

bool Application::findGraphicsQueue() {
    // grab all of the queue families
    uint32_t queueFamCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamCount, nullptr);
    std::vector<VkQueueFamilyProperties2> queueFamProps(queueFamCount, {
        .sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2
    });
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamCount, queueFamProps.data());

    for (int currentFamIdx = 0; currentFamIdx < queueFamProps.size(); currentFamIdx++) {
        // ensure if has presentation support
        VkBool32 hasPresentSupport = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, currentFamIdx, surface, &hasPresentSupport);

        VkQueueFamilyProperties2 &props = queueFamProps[currentFamIdx];
        // ensure this is the grahphics queue with presentation support
        if (props.queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT && hasPresentSupport) {
            gfxQueueFamIdx = currentFamIdx;
            return true;
        }
    }

    return false;
}

void Application::render() {
    
}

bool Application::initialize() {

    glfwSetErrorCallback(error_callback);

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW");
        glfwTerminate();
        
        return false;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = glfwCreateWindow(width, height, "Vulkan Rendering Engine", nullptr, nullptr);

    if (!window) {
        fprintf(stderr, "Error creating GLFW window");
        glfwTerminate();

        return false;
    }

    glfwSetKeyCallback(window, key_callback);
    
    if (!initializeVulkan()) {
        fprintf(stderr, "Failed to initialize Vulkan");

        return false;
    }
    
    return true;
}

void Application::shutdown() {
    if (vulkanInstance) vkDestroyInstance(vulkanInstance, nullptr);
    volkFinalize();

    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

void Application::run() {
    while(!glfwWindowShouldClose(window)) {
        render();
        glfwPollEvents();
    }
}