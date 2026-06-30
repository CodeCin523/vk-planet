#pragma once

#include "engine/vk_types.h"
#include <map>

struct DeviceInfo {
    //core
    std::string _name;
    VkPhysicalDevice _physicalDevice;
    VkDevice _device = VK_NULL_HANDLE;

    //settings and properties
    VkPhysicalDeviceType deviceType;
    bool doesSupportSwapChain;

    std::multimap<int, VkQueueFamilyProperties> queuesFamilly;
};

class GPU_manager {
//variables
    VkInstance _instance;// Vulkan library handle
	VkDebugUtilsMessengerEXT _debug_messenger;// Vulkan debug output handle

    std::multimap<int, DeviceInfo> _devices;

//func
    /*** INIT && cleanup ***/
public:
    GPU_manager();
    ~GPU_manager();
private:
    void init_Vulkan();
    void init_DebugMessenger();
    void init_Devices();

    /*** VALIDATION LAYER ***/
private:
    static bool checkValidationLayerSupport();
    static void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
    static VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger);
public:
    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData);

};