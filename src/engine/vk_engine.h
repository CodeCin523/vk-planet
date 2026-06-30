// vulkan_guide.h : Include file for standard system include files,
// or project specific include files.

#pragma once

#include <engine/vk_types.h>
#include <engine/vk_descriptors.h>
#include <engine/vk_loader.h>

#include <engine/camera.h>

#include <resourceHandler.h>

namespace Push {
	struct ComputePushConstants {
		glm::vec4 data1;
		glm::vec4 data2;
		glm::vec4 data3;
		glm::vec4 data4;
	};

}

struct FrameData {

	VkCommandPool _commandPool;
	VkCommandBuffer _mainCommandBuffer;

	VkSemaphore _swapchainSemaphore, _renderSemaphore;
	VkFence _renderFence;

	DescriptorAllocatorGrowable _frameDescriptors;

	DeletionQueue _deletionQueue;
};

constexpr unsigned int FRAME_OVERLAP = 2;

struct ComputeEffect {
    const char* name;

	VkPipeline pipeline;
	VkPipelineLayout layout;

	Push::ComputePushConstants data;
};

class VulkanEngine {
public:
//var
	bool _isInitialized{ false };
	int _frameNumber {0};
	bool stop_rendering{ false };
	VkExtent2D _windowExtent{ 1700 , 900 };

	VkInstance _instance;// Vulkan library handle
	VkDebugUtilsMessengerEXT _debug_messenger;// Vulkan debug output handle
	VkPhysicalDevice _chosenGPU;// GPU chosen as the default device
	VkDevice _device; // Vulkan device for commands
	VkSurfaceKHR _surface;// Vulkan window surface

	VkQueue _graphicsQueue;			//if you have multiple of those, you can use one to send data to the gpu at the same time as rendering
	uint32_t _graphicsQueueFamily;	//the created command pool will be init with those param, so to add another, you will need another thing like frame data
	VkQueue _computeQueue;
	uint32_t _computeQueueFamily;

	VkSwapchainKHR _swapchain;
	VkFormat _swapchainImageFormat;

	std::vector<VkImage> _swapchainImages;
	std::vector<VkImageView> _swapchainImageViews;
	VkExtent2D _swapchainExtent;

	FrameData _frames[FRAME_OVERLAP];
	FrameData& get_current_frame() { return _frames[_frameNumber % FRAME_OVERLAP]; };

	VmaAllocator _allocator;

	bool updateRH = true;
	int renderSubjectRH = 0;
	ResourceHandler* RH;

	DeletionQueue _mainDeletionQueue;

	//draw resources
	//AllocatedImage _drawImage[3];
	VkExtent3D drawImageExtent;
	VkImage _drawImage[3];
	VkImageView _drawImageView[3];
	VmaAllocation _drawImageAllocation[3];
	VkFormat _drawImageFormat[3];

	VkExtent2D _drawExtent;
	AllocatedImage _depthImage;

	//descriptor layout
	DescriptorAllocator globalDescriptorAllocator;

	VkDescriptorSet _drawImageDescriptors;
	VkDescriptorSetLayout _drawImageDescriptorLayout;

	GPUSceneData sceneData;
	VkDescriptorSetLayout _gpuSceneDataDescriptorLayout;

	VkDescriptorSetLayout _singleImageDescriptorLayout;

	VkDescriptorSetLayout _deferredDescriptorLayout;

	//pipeline stuff && layout
	/*
	VkPipelineLayout _gradientPipelineLayout;

	std::vector<ComputeEffect> backgroundEffects;
	int currentBackgroundEffect{0};
	*/
	VkPipelineLayout _meshPipelineLayout;
	VkPipeline _meshPipeline;
	//VkPipelineLayout _terrainPipelineLayout; use the same as mesh
	VkPipeline _terrainPipeline;

	VkPipelineLayout _deferredPipelineLayout;
	VkPipeline _deferredPipeline;

		//here you stupid fool
	VkPipelineLayout _linePipelineLayout;
	VkPipeline _linePipeline;

	GPUMeshBuffers rectangle;
	std::vector<std::shared_ptr<MeshAsset>> testMeshes;

	// immediate submit structures
    VkFence _immFence;
    VkCommandBuffer _immCommandBuffer;
    VkCommandPool _immCommandPool;

	//images
	AllocatedImage _whiteImage;
	AllocatedImage _blackImage;
	AllocatedImage _greyImage;
	AllocatedImage _errorCheckerboardImage;

    VkSampler _defaultSamplerLinear;
	VkSampler _defaultSamplerNearest;

	//resize
	bool resize_requested;

	//object
	Camera mainCamera;
	glm::vec3 testPos{};


//func
	struct SDL_Window* _window{ nullptr };

	static VulkanEngine& Get();

	//initializes everything in the engine
	void init();

	//shuts down the engine
	void cleanup();

	//draw loop
	void draw();
	/*void draw_background(VkCommandBuffer cmd);*/
	void draw_geometry(VkCommandBuffer cmd);
	void draw_deferred(VkCommandBuffer cmd, VkImageView targetImageView);
	void draw_line(VkCommandBuffer cmd, VkImageView targetImageView);
	
	void draw_imgui(VkCommandBuffer cmd, VkImageView targetImageView);

	//better if in another queue
	void immediate_submit(std::function<void(VkCommandBuffer cmd)>&& function);

	//run main loop
	void run();
	void update_scene();

	GPUMeshBuffers uploadMesh(std::span<uint32_t> indices, std::span<Vertex> vertices);

private:
	void init_vulkan();
	void init_swapchain();
	void init_commands();
	void init_sync_structures();
	void init_descriptors();
	void init_pipelines();
	/*void init_background_pipelines();*/
	void init_mesh_pipeline();
	void init_deferred_pipeline();
	void init_line_pipeline();
	void init_imgui();

	void init_default_data();

	AllocatedBuffer create_buffer(size_t allocSize, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage);
	void destroy_buffer(const AllocatedBuffer& buffer);

	AllocatedImage create_image(VkExtent3D size, VkFormat format, VkImageUsageFlags usage, bool mipmapped = false);
	AllocatedImage create_image(void* data, VkExtent3D size, VkFormat format, VkImageUsageFlags usage, bool mipmapped = false);
	void destroy_image(const AllocatedImage& img);


	void create_swapchain(uint32_t width, uint32_t height);
	void destroy_swapchain();

	void resize_swapchain();
};
