#include <engine/vk_engine.h>

int main(int argc, char* argv[])
{
	VulkanEngine engine;

	engine.init();	
	
	engine.run();	

	engine.cleanup();	

	return 0;
}


/*
#include <vulkan/vulkan.h>
#include <iostream>
#include <vector>

void printSupportedImageFormats(VkPhysicalDevice physicalDevice) {
    // Define the formats to check
    std::vector<VkFormat> formats = {
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_FORMAT_R16G16B16A16_SFLOAT,
		VK_FORMAT_R16G16B16_SFLOAT,
		VK_FORMAT_R32G32B32A32_SFLOAT,
        VK_FORMAT_R32G32B32_SFLOAT,
        VK_FORMAT_D32_SFLOAT,
        // Add more formats as needed
    };

    for (VkFormat format : formats) {
        VkImageFormatProperties imageFormatProperties;
        VkResult result = vkGetPhysicalDeviceImageFormatProperties(physicalDevice, format, VK_IMAGE_TYPE_2D,
            VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, 0, &imageFormatProperties);

        if (result == VK_SUCCESS) {
            std::cout << "Supported format: " << format << std::endl;
        } else {
            std::cout << "Format " << format << " not supported." << std::endl;
        }
    }
}

int main() {
    // Initialize Vulkan
    VkInstance instance;
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Image Format Query";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "No Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
        std::cerr << "Failed to create Vulkan instance!" << std::endl;
        return -1;
    }

    // Get the first physical device
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
        std::cerr << "No Vulkan-compatible GPU found!" << std::endl;
        return -1;
    }

    std::vector<VkPhysicalDevice> physicalDevices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, physicalDevices.data());

    // Print supported image formats for the first physical device
    printSupportedImageFormats(physicalDevices[0]);

    // Clean up
    vkDestroyInstance(instance, nullptr);
    return 0;
}
*/

/*
Things to consider :
-https://vkguide.dev/docs/new_chapter_2/vulkan_shader_code/
	each frame in flight having its own command pool is critical. Its not done in the tutorial, but its very common to have multiple command buffers in one frame. By having 1 pool per frame, you can delete all of them at once by resetting the command pool, and you can avoid using the VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT flag which can complicate the driver memory management (resetting pool only and not commands is recommended by both amd and nvidia).
-https://vkguide.dev/docs/new_chapter_3/resizing_window/
	the draw image will not get bigger, I will need to implement my own system for that
-https://vkguide.dev/docs/new_chapter_4/textures/#binding-images-to-shaders
	optimisation posible
	When we did the compute based rendering, we bound the image using a VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, which was the type we use for a read/write texture with no sampling logic. This is roughly equivalent to binding a buffer, just a multi-dimensional one with different memory layout. But when we do drawing, we want to use the fixed hardware in the GPU for accessing texture data, which needs the sampler. We have the option to either use VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, which packages an image and a sampler to use with that image, or to use 2 descriptors, and separate the two into VK_DESCRIPTOR_TYPE_SAMPLER and VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE. According to gpu vendors, the separated approach can be faster as there is less duplicated data. But its a bit harder to deal with so we wont be doing it for now. Instead, we will use the combined descriptor to make our shaders simpler.
*/

/*
	the deferred rendering is done on cpu, just need to change shader, pipeline and create the draw_deferred
*/