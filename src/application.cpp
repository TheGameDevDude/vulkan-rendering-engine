#include "application.h"

#include <iostream>
#include <vector>

#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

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

    if (!createDevice(physicalDevice)) {
        fprintf(stderr, "Couldn't create the logical GPU device");
        return false;
    }

    if (!initializeVMA()) {
        fprintf(stderr, "Unable to create Vulkan Memory Allocator");
        return false;
    }

    return true;
}

bool Application::createVulkanInstance() {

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
        // ensure this is the graphics queue with presentation support
        if (props.queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT && hasPresentSupport) {
            gfxQueueFamIdx = currentFamIdx;
            return true;
        }
    }

    return false;
}

bool Application::createDevice(VkPhysicalDevice physicalDevice) {
    // query supported features
    VkPhysicalDeviceVulkan14Features supportedFeatures14 { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES, .pNext = nullptr };
    VkPhysicalDeviceVulkan13Features supportedFeatures13 { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &supportedFeatures14 };
    VkPhysicalDeviceVulkan12Features supportedFeatures12 { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &supportedFeatures13 };
    VkPhysicalDeviceFeatures2 supportedFeatures { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &supportedFeatures12 };
    vkGetPhysicalDeviceFeatures2(physicalDevice, &supportedFeatures);

    // check if what we need is supported
    if (!supportedFeatures13.dynamicRendering || !supportedFeatures13.synchronization2 || !supportedFeatures12.timelineSemaphore) {
        fprintf(stderr, "Physical device doesn't meet the feature requirement");
        return false;
    }

    // produce a separate features struct chain for device creation
    VkPhysicalDeviceVulkan14Features features14 { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES, .pNext = nullptr };
    VkPhysicalDeviceVulkan13Features features13 { 
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, 
        .pNext = &features14, .synchronization2 = VK_TRUE, 
        .dynamicRendering = VK_TRUE
    };
    VkPhysicalDeviceVulkan12Features features12 { 
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, 
        .pNext = &features13, 
        .timelineSemaphore = VK_TRUE
    };
    VkPhysicalDeviceFeatures2 features { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &features12};

    // request the queues we'll be using
    std::vector<float> queuePriorities{ 1.0f };
    VkDeviceQueueCreateInfo gfxQueueInfo {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = gfxQueueFamIdx,
        .queueCount = 1,
        .pQueuePriorities = queuePriorities.data()
    };

    // device specific extensions
    const std::vector<const char*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VkDeviceCreateInfo devCreateInfo {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &gfxQueueInfo,
        .enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
        .ppEnabledExtensionNames = deviceExtensions.data(),
        .pEnabledFeatures = nullptr // features struct chain is set in pNext
    };

    if (vkCreateDevice(physicalDevice, &devCreateInfo, nullptr, &device) != VK_SUCCESS) {
        return false;
    }

    // grab the VkQueue object
    vkGetDeviceQueue(device, gfxQueueFamIdx, 0, &gfxQueue);
    if (!gfxQueue) {
        fprintf(stderr, "Couldn't get the graphics queue");
        return false;
    }

    return true;
}

bool Application::initializeVMA() {
    VmaAllocatorCreateInfo vmaAllocInfo {
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = physicalDevice,
        .device = device,
        .instance = vulkanInstance,
        .vulkanApiVersion = VulkanVersion
    };

    if (vmaCreateAllocator(&vmaAllocInfo, &vmaAllocator) != VK_SUCCESS) {
        return false;
    }

    return true;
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
    if (device) vkDestroyDevice(device, nullptr);
    if (surface) vkDestroySurfaceKHR(vulkanInstance, surface, nullptr);
    if (vulkanInstance) vkDestroyInstance(vulkanInstance, nullptr);

    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

void Application::run() {
    while(!glfwWindowShouldClose(window)) {
        render();
        glfwPollEvents();
    }
}