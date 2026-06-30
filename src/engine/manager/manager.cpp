#include "engine/manager/GPU_manager.h"
#include "setting.h"
#include <cstdlib>

#ifdef NDEBUG
    constexpr bool bUseValidationLayers = false;
#else
    constexpr bool bUseValidationLayers = true;
#endif

const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

#pragma region GPU_manager
/*** INIT ***/
GPU_manager::GPU_manager() {
    init_Vulkan();
    init_DebugMessenger();
    init_Devices();
}
void GPU_manager::init_Vulkan() {
    if(bUseValidationLayers && !checkValidationLayerSupport()) {
        throw std::runtime_error("Validation layers requested, but not available!");
    }

    //application info
    VkApplicationInfo appInfo{ .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO };
    appInfo.pApplicationName = p_NAME;
    appInfo.applicationVersion = VK_MAKE_VERSION(std::atoi(p_VERSION_MAJOR), std::atoi(p_VERSION_MINOR), 0);
    appInfo.pEngineName = "No Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    //get needed Instance extentions
    std::vector<const char*> extensions;
    if (bUseValidationLayers) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
    extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);

    //the vulkan instance creation info
    VkInstanceCreateInfo createInfo{ .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    createInfo.pApplicationInfo = &appInfo;
    //define the extentions
    createInfo.enabledExtensionCount = (uint32_t) extensions.size();
    createInfo.ppEnabledExtensionNames = extensions.data();
    //for validation layers
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
    if (bUseValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();

        populateDebugMessengerCreateInfo(debugCreateInfo);
        createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &debugCreateInfo;
    } else {
        createInfo.enabledLayerCount = 0;

        createInfo.pNext = nullptr;
    }

    //create instance
    VK_CHECK(vkCreateInstance(&createInfo, nullptr, &_instance));
}
void GPU_manager::init_DebugMessenger() {
    if(!bUseValidationLayers) return;

    VkDebugUtilsMessengerCreateInfoEXT createInfo;
    populateDebugMessengerCreateInfo(createInfo);

    VK_CHECK(CreateDebugUtilsMessengerEXT(_instance, &createInfo, nullptr, &_debug_messenger));
}
void GPU_manager::init_Devices() {
    //get all devices
    uint32_t devicesCount = 0;
    vkEnumeratePhysicalDevices(_instance, &devicesCount, nullptr);
    if (devicesCount == 0) throw std::runtime_error("failed to find GPUs with Vulkan support!");
    std::vector<VkPhysicalDevice> phyDevices{devicesCount};
    vkEnumeratePhysicalDevices(_instance, &devicesCount, phyDevices.data());

    //start analysing all the devices  
    for(int i = 0; i < devicesCount; i++) { //analyse every devices
        //get device as reference
        auto& device = phyDevices[i];
        DeviceInfo dInfo;
        
        //get device settings
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(device, &deviceProperties);
        VkPhysicalDeviceFeatures deviceFeatures;
        vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

        dInfo._name = deviceProperties.deviceName;
        dInfo._physicalDevice = device;
        dInfo.deviceType = deviceProperties.deviceType;


        //analyse queues
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies{queueFamilyCount};
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

        for(auto& queueFamily : queueFamilies) {
            int value = 0;
            value += (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)? 100 : 0;
            value += (queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT)? 50 : 0;
            value += (queueFamily.queueFlags & VK_QUEUE_TRANSFER_BIT)? 1 : 0;

            if(value == 0) continue; //if the queue as other ability that we clearly do not care for, remove them

            dInfo.queuesFamilly.emplace(value, queueFamily);
        }
        
        //analyse result
        int value = 0;
        value += (dInfo.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 100 : 0; //can be use as main
        value += (deviceFeatures.multiDrawIndirect) ? 100 : 0; //can be use as main
        value += (int) dInfo.queuesFamilly.size();

        if(deviceFeatures.geometryShader) _devices.emplace(value, dInfo);
    }

    
}

/*** CLEANUP ***/
GPU_manager::~GPU_manager() {

}

/*** VALIDATION LAYER ***/
bool GPU_manager::checkValidationLayerSupport() {
    //get info
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    //look into info
    for (const char* layerName : validationLayers) {
    bool layerFound = false;

    for (const auto& layerProperties : availableLayers) {
        if (strcmp(layerName, layerProperties.layerName) == 0) {
            layerFound = true;
            break;
        }
    }

    if (!layerFound) {
        return false;
    }
}

return true;
}
void GPU_manager::populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo) {
    createInfo = {.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = GPU_manager::debugCallback;
}
VkResult GPU_manager::CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger) {
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) {
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    } else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}
VKAPI_ATTR VkBool32 VKAPI_CALL GPU_manager::debugCallback( VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
    
    fmt::println("validation layer: {}", pCallbackData->pMessage);

    return VK_FALSE;
}
#pragma endregion GPU_manager