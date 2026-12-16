#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS 

#include <Volk/volk.h>
#include <SDL3/SDL_vulkan.h>
#include <shaderc/shaderc.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <vulkan/vulkan.hpp>
#include <VMA/vk_mem_alloc.h>

#include "FileReader.h"

struct WindowInstance;
struct FrameResources
{
	vk::CommandPool commandPool = nullptr;
	vk::CommandBuffer commandBuffer = nullptr;
	vk::Semaphore semaphore = nullptr;
};
struct Vertex
{
	glm::vec3 pos;
	glm::vec3 normal;
	glm::vec2 uv;
};

class VKRender
{
#pragma region constants
	constexpr static uint32_t VulkanVersion{ VK_API_VERSION_1_4 };
	constexpr static uint32_t SwapChainImageCount { 2 };
	constexpr static uint32_t MaxFrameInFlight { 2 };
	constexpr static vk::Format SwapchainFormat{ vk::Format::eB8G8R8A8Srgb };
	constexpr static vk::Format depthFormat{ vk::Format::eD32Sfloat };
	const static inline std::string ShaderDir = "shader/";
#pragma endregion
	
	static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
		vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		vk::DebugUtilsMessageTypeFlagsEXT messageType, 
		const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
		void* pUserDat);
public:

private:
	
	//Window
	WindowInstance* _windowInst = nullptr;
	
	//File Reader
	FileReader _fileReader;
	
	//Vulkan Core
	vk::Instance vulkanInstance = nullptr;
	vk::PhysicalDevice physicalDevice = nullptr;
	vk::Device device = nullptr;
	vk::SurfaceKHR surface = nullptr;
	VmaAllocator allocator = nullptr;
	
	//Queue related
	uint32_t gfxQueueFamilyIdx = UINT32_MAX;
	vk::Queue gfxQueue = nullptr;
	
	//Swapchain related
	uint32_t swapchainWidth = 0;
	uint32_t swapchainHeight = 0;
	vk::SwapchainKHR swapchain = nullptr;
	std::vector<vk::Image> swapchainImages;
	std::vector<vk::ImageView> swapchainImageViews;
	std::vector<vk::Semaphore> swapchainSemaphores;
	
	bool requireSwapChainRecreate = false;
	
	const static inline std::string vertShaderFileName = "shader.vert";
	const static inline std::string fragShaderFileName = "shader.frag";
	vk::ShaderModule vertShader = nullptr;
	vk::ShaderModule fragShader = nullptr;
	
	vk::PipelineLayout pipelineLayout;
	vk::Pipeline graphicsPipeline;
	
	vk::Image depthImage = nullptr;
	vk::ImageView depthImageView = nullptr;
	VmaAllocation depthImageAllocation = nullptr;
	
	//Frame and synchronization resources
	vk::Semaphore timelineSemaphore = nullptr;
	std::array<FrameResources, MaxFrameInFlight> frameResources;
	
	uint64_t frameIndex = 0;
	uint64_t nextSignalValue = MaxFrameInFlight + 1;

public:
	bool InitializeVulkan(WindowInstance* windowInstance);
	void Render();
	void Terminate();
private:
	
#pragma region Initializations methods
	
	bool CreateVulkanInstance();
	bool CreateSurface();
	bool FindGraphicsQueue();
	bool CreateDevice();
	bool InitializeVMA();
	vk::Pipeline CreateGraphicsPipeline();
	bool CreateSyncResources();
	bool CreateCommandBuffers();
	
#pragma endregion
	
	//shaders related
	bool CreateShaders();
	vk::ShaderModule CreateShaderModule(const std::string &filename, shaderc_shader_kind kind) const;
	
	//swapchain related
	bool CreateSwapchain();
	void DestroySwapchain();
	
	vk::PhysicalDevice FindPhysicalDevice() const;
	bool CheckSwapchainFormat() const;

};

