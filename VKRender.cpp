#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#define VMA_IMPLEMENTATION

#include "VKRender.h"
#include "SDLWindow.h"
#include "utils/debug.h"

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

vk::Bool32 VKRender::debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    vk::DebugUtilsMessageTypeFlagsEXT messageType, 
    const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData)
{
    if (messageSeverity >= vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning )
    {
        std::cerr << "Validation Layer; " << pCallbackData->pMessage << std::endl;
    }
    
    return VK_FALSE;
}

bool VKRender::InitializeVulkan(WindowInstance* windowInstance)
{
    _windowInst = windowInstance;
    
    if (!CreateVulkanInstance())
    {
        ShowError("Couldn't create vulkan instance");
        return false;
    }
    if (!CreateSurface())
    {
        ShowError("Couldn't create surface");
        return false;
    }
    if (physicalDevice = FindPhysicalDevice(); !physicalDevice)
    {
        ShowError("Unable to find an appropriate device");
        return false;
    }
    if (!FindGraphicsQueue())
    {
        ShowError("Unable to find queue");
        return false;
    }
    if (!CreateDevice())
    {
        ShowError("Unable to create Device");
        return false;
    }
    if (!InitializeVMA())
    {
        ShowError("Unable to create Vulkan Memory allocator");
        return false;
    }
    if (!CreateSwapchain())
    {
        ShowError("Unable to create the swapchain");
        return false;
    }
    
    return true;
}

void VKRender::Run()
{}

void VKRender::Terminate()
{
    //Cleanup Swapchain
    DestroySwapchain();
    
    //VMA
    if (allocator)
    {
        vmaDestroyAllocator(allocator);
    }
    
    //Cleanup Vulkan
    if (surface)
    {
        vulkanInstance.destroySurfaceKHR(surface);
    }
    if (device)
    {
        device.destroy();
    }
    
    if (vulkanInstance)
    {
        vkDestroyInstance(vulkanInstance, nullptr);
    }
    volkFinalize();
}

bool VKRender::CreateVulkanInstance()
{
    //Initialize Volk and load VK function pointers
    if (volkInitialize() != VK_SUCCESS)
    {
        ShowError("Error Initializing Volk");
        return false;
    }
    
    vk::detail::DynamicLoader dl;
    auto vkGetInstanceProcAddr = dl.getProcAddress<PFN_vkGetInstanceProcAddr>("vkGetInstanceProcAddr");
    VULKAN_HPP_DEFAULT_DISPATCHER.init(vkGetInstanceProcAddr);
    
    //Create Vulkan application instance 
    vk::ApplicationInfo appInfo 
    {
        .pApplicationName =  "VulkanApp",
        .applicationVersion = VK_MAKE_VERSION(1,4,0),
        .apiVersion = VulkanVersion,
    };
    
    //Find the required extensions for the platform and
    //Add debug for ourselves
    uint32_t instExtCount = 0;
    const char* const *extensions = SDL_Vulkan_GetInstanceExtensions(&instExtCount);
    std::vector<const char *> requestedExtensions
    {
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME
    };
    for (uint32_t i = 0; i < instExtCount; i++)
    {
        requestedExtensions.push_back(extensions[i]);
    }
    
    //Adding Validation Layer to debugging 
    std::vector<const char*> requestedLayers
    {
        "VK_LAYER_KHRONOS_validation"
    };
    
    vk::DebugUtilsMessengerCreateInfoEXT debugInfo
    {
        .messageSeverity = 
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo
            | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning 
            | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
        .messageType = 
            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
            |vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,
        .pfnUserCallback = debugCallback
        
    };
    
    vk::InstanceCreateInfo instCreateInfo
    {
        .pNext = &debugInfo,
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = static_cast<uint32_t>(requestedLayers.size()),
        .ppEnabledLayerNames = requestedLayers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(requestedExtensions.size()),
        .ppEnabledExtensionNames = requestedExtensions.data()
    };
    
    vulkanInstance = vk::createInstance(instCreateInfo, nullptr);
    volkLoadInstance(vulkanInstance);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(vulkanInstance);
    
    return true;
}

bool VKRender::CreateSurface()
{
    VkSurfaceKHR newSurface;
    if (!SDL_Vulkan_CreateSurface(_windowInst->Window, vulkanInstance, nullptr, &newSurface))
    {
        return false;
    }
    
    surface = static_cast<vk::SurfaceKHR>(newSurface);
    return true;
}

bool VKRender::FindGraphicsQueue()
{
    std::vector<vk::QueueFamilyProperties2> queueFamilyProperties = physicalDevice.getQueueFamilyProperties2();

    for (int i = 0; i < queueFamilyProperties.size(); ++i)
    {
        //ensure it has presentation support
        bool hasPresSupport = physicalDevice.getSurfaceSupportKHR(i, surface);
        
        if (!hasPresSupport)
            continue;
        
        if (queueFamilyProperties[i].queueFamilyProperties.queueFlags & vk::QueueFlagBits::eGraphics && hasPresSupport)
        {
            gfxQueueFamilyIdx = i;
            return true;
        }
    }
    return false;
}

bool VKRender::CreateDevice()
{
    //query supported features
    vk::PhysicalDeviceVulkan14Features supportedFeature14 {};
    vk::PhysicalDeviceVulkan13Features supportedFeature13 { .pNext = supportedFeature14 };
    vk::PhysicalDeviceVulkan12Features supportedFeature12 { .pNext = supportedFeature13 };
    vk::PhysicalDeviceFeatures2 deviceFeatures { .pNext = supportedFeature12 };
    physicalDevice.getFeatures2(&deviceFeatures);
    
    //check basic needs
    if (!supportedFeature13.dynamicRendering || !supportedFeature13.synchronization2 || !supportedFeature12.timelineSemaphore)
    {
        ShowError("Physical device doesn't meet the features requirements");
        return false;
    }
    
    vk::PhysicalDeviceVulkan14Features feature14 {};
    vk::PhysicalDeviceVulkan13Features feature13 {
        .pNext = feature14, 
        .synchronization2 = true, 
        .dynamicRendering = true,
    };
    vk::PhysicalDeviceVulkan12Features feature12 {
        .pNext = feature13,
        .timelineSemaphore = true,
    };
    
    vk::PhysicalDeviceFeatures2 features { .pNext = feature12 };
    
    //request the queues we'll be using
    std::vector<float> queuePriorities { 1.0f };
    vk::DeviceQueueCreateInfo gfxQueueInfo 
    {
        .queueFamilyIndex = gfxQueueFamilyIdx,
        .queueCount = 1,
        .pQueuePriorities = queuePriorities.data()
    };
    
    //device specific extensions
    const std::vector<const char*> deviceExtensions { vk::KHRSwapchainExtensionName };
    
    vk::DeviceCreateInfo deviceCreateInfo 
    {
        .pNext = &features,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &gfxQueueInfo,
        .enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
        .ppEnabledExtensionNames = deviceExtensions.data(),
        .pEnabledFeatures = nullptr
    };
    device = physicalDevice.createDevice(deviceCreateInfo);
    
    volkLoadDevice(device);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(device);
    
    if (!device)
        return false;
    
    //grab the VkQueue object finally
    gfxQueue = device.getQueue(gfxQueueFamilyIdx, 0);
    
    if (!gfxQueue)
        return false;
    
    return true;
}

bool VKRender::InitializeVMA()
{
    VmaVulkanFunctions vmaFunction {};
    VmaAllocatorCreateInfo vmaAllocatorInfo
    {
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = physicalDevice,
        .device = device,
        .pVulkanFunctions = &vmaFunction,
        .instance = vulkanInstance,
        .vulkanApiVersion = VulkanVersion
    };
    
    //volk import
    vmaImportVulkanFunctionsFromVolk(&vmaAllocatorInfo, &vmaFunction);
    
    if (vmaCreateAllocator(&vmaAllocatorInfo, &allocator) != VK_SUCCESS)
        return false;
    
    return true;
}

bool VKRender::CreateSwapchain()
{
    swapchainWidth = _windowInst->width;
    swapchainHeight = _windowInst->height;
    
    vk::SurfaceCapabilitiesKHR surfaceCap {};
    if (physicalDevice.getSurfaceCapabilitiesKHR(surface, &surfaceCap) != vk::Result::eSuccess)
    {
        ShowError("Couldn't get the surface capabilities");
        return false;
    }
    
    uint32_t requestedImageCount = std::max(SwapChainImageCount, surfaceCap.minImageCount);
    if (surfaceCap.maxImageCount > 0)
    {
        requestedImageCount = std::min(requestedImageCount, surfaceCap.maxImageCount);
    }
    
    if (!CheckSwapchainFormat()) return false;
    
    vk::SwapchainCreateInfoKHR swapchainInfos
    {
        .surface = surface,
        .minImageCount = requestedImageCount,
        .imageFormat = SwapchainFormat,
        .imageColorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        .imageExtent = {.width = swapchainWidth, .height = swapchainHeight},
        .imageArrayLayers = 1,
        .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
        .preTransform = surfaceCap.currentTransform,
        .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode = vk::PresentModeKHR::eFifo
    };
    
    swapchain = device.createSwapchainKHR(swapchainInfos);
    
    if (!swapchain)
    {
        ShowError("Error creating swapchain");
        return false;
    }
    
    //ask for swapchain images
    swapchainImages = device.getSwapchainImagesKHR(swapchain);
    
    //resize before accessing
    swapchainImageViews.resize(swapchainImages.size());
    
    //create the swapchain image view
    for (int i = 0; i < swapchainImages.size(); ++i)
    {
        vk::ImageViewCreateInfo imageViewInfos{
            .image = swapchainImages[i],
            .viewType = vk::ImageViewType::e2D,
            .format = SwapchainFormat,
            .subresourceRange = 
        {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };
        
        swapchainImageViews[i] = device.createImageView(imageViewInfos);
        if (!swapchainImageViews[i])
        {
            ShowError("Couldn't create the swapchain ImageView");
            return false;
        }
    }
    
    //Semaphores used to signal render completion
    swapchainSemaphores.resize(swapchainImages.size());
    for (auto &semaphore : swapchainSemaphores)
    {
        vk::SemaphoreCreateInfo semaphoreInfos {};
        vk::Semaphore newSemaphore = device.createSemaphore(semaphoreInfos);
        
        if (!newSemaphore)
        {
            ShowError("Unable to create swapchain semaphores");
            return false;
        }
        semaphore = newSemaphore;
    }
    
    //create depth image
    vk::ImageCreateInfo depthImageInfos{
        .imageType = vk::ImageType::e2D,
        .format = depthFormat,
        .extent = {.width = swapchainWidth, .height = swapchainHeight, .depth = 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
        .initialLayout = vk::ImageLayout::eUndefined
    };
    
    VmaAllocationCreateInfo allocInfos
    {
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    
    //due to VMA limitation, I shall do multiple cast to get back c structure and classes
    VkImageCreateInfo rawInfos = static_cast<VkImageCreateInfo>(depthImageInfos);
    VkImage newDepthImage = VK_NULL_HANDLE;
    if (!vmaCreateImage(allocator, &rawInfos, &allocInfos, &newDepthImage, &depthImageAllocation, nullptr))
    {
        ShowError(("Error allocating depth image"));
        return false;
    }
    depthImage = vk::Image(newDepthImage);
    
    vk::ImageViewCreateInfo depthImageViewInfos{
        .image = depthImage,
        .viewType = vk::ImageViewType::e2D,
        .format = depthFormat,
        .subresourceRange = { .aspectMask = vk::ImageAspectFlagBits::eDepth,.levelCount = 1,.layerCount = 1 }
    };
    
    depthImageView = device.createImageView(depthImageViewInfos);
    if (!depthImageView)
    {
        ShowError("Couldn't create depth image view");
        return false;
    }
    
    return true;
}

void VKRender::DestroySwapchain()
{
    //clear swapchain image views
    for (auto swapchainImageView : swapchainImageViews)
    {
        device.destroyImageView(swapchainImageView);
    }
    swapchainImageViews.clear();
    
    //destroy swapchain linked semaphores
    for (auto swapchainSemaphore : swapchainSemaphores)
    {
        device.destroySemaphore(swapchainSemaphore);
    }
    swapchainSemaphores.clear();
    
    if (swapchain)
    {
        device.destroySwapchainKHR(swapchain);
        swapchain = nullptr;
    }
    
    //destroy depth buffer along with the swapchain
    if (depthImageView)
    {
        device.destroyImageView(depthImageView);
        vmaDestroyImage(allocator, depthImage, depthImageAllocation);
        depthImageView = nullptr;
    }
}

vk::PhysicalDevice VKRender::FindPhysicalDevice() const
{
    //Enumerate physical devices
    std::vector<vk::PhysicalDevice> physicalDevices = vulkanInstance.enumeratePhysicalDevices();
    vk::PhysicalDevice physicalDevice = nullptr;
    
    if (!physicalDevices.empty())
    {
        //Set first by default
        physicalDevice = physicalDevices[0];

        for (auto &pDev : physicalDevices)
        {
            vk::PhysicalDeviceProperties properties = pDev.getProperties();
            if (properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
            {
                physicalDevice = pDev;
                break;
            }
        }
    }
    return physicalDevice;
    
}

bool VKRender::CheckSwapchainFormat() const
{
    //ensure the desired swapchain format is supported
    std::vector<vk::SurfaceFormatKHR> surfaceFormat = physicalDevice.getSurfaceFormatsKHR(surface);
    
    bool formatSupported = false;
    for (auto &surfFormat : surfaceFormat)
    {
        if (surfFormat.format == SwapchainFormat)
        {
            formatSupported = true;
            break;
        }
    }
    if (!formatSupported)
    {
        ShowError("Requested swapchain format is not supported by the swapchain");
        return false;
    }
    
    return true;
}
