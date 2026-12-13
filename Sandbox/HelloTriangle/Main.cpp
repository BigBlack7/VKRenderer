#ifndef NOMINMAX
#define NOMINMAX
#endif

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <vulkan/vulkan_raii.hpp>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cstring>
#include <string>
#include <cstdint>
#include <vector>
#include <utility>
#include <optional>
#include <ranges>
#include <limits>
#include <filesystem>
#include <fstream>
#include <array>

constexpr int kWindowWidth = 800;
constexpr int kWindowHeight = 600;
constexpr uint64_t kAcquireTimeoutNs = 1'000'000'000ULL;
constexpr uint64_t kPresentFenceTimeoutNs = 10'000'000'000ULL;

#ifdef NDEBUG
constexpr bool kEnableValidationLayers = false;
#else
constexpr bool kEnableValidationLayers = true;
#endif

/*
OpenGL 与 Vulkan 的默认坐标约定差异:
    OpenGL:
        - NDC X, Y, Z 范围均为 [-1, 1]
        - Window Coordinates 默认以左下角为原点
        - X 向右, Y 向上

    Vulkan:
        - NDC X, Y 范围为 [-1, 1]
        - NDC Z 范围为 [0, 1]
        - Framebuffer Coordinates 以左上角为原点
        - X 向右, Y 向下
        - 正高度 Viewport 将 NDC Y 正方向映射向下
        - 负高度 Viewport 可以反转 Y 方向映射

    注意：
        - 两种 API 均不强制应用采用特定的世界坐标系左右手约定
        - NDC 与 Framebuffer Coordinates 是不同的坐标空间
        - Front Face 由 Pipeline 状态显式指定
        - OpenGL 和 Vulkan 均存在调整默认坐标约定的机制

Instance
  |
  +--- Surface -------------------- GLFW Window
  |        ^
  |        |
  |     Swapchain
  |
  +--- Physical Device
            |
            v
        Logical Device
            |
            +--- Graphics/Present Queue
            |
            +--- Swapchain
                      |
                      v
                Swapchain Images


SPIR-V 二进制文件的结构
    SPIR-V 物理结构 · 前 5 个 Word
    Word 0: Magic Number (0x07230203)
    Word 1: Version Number (例如 SPIR-V 1.4 为 0x00010400)
    Word 2: Generator 生成工具标识(例如 glslangValidator, SPIRV-Cross 等)
    Word 3: Bound 所有结果 ID 的排他上界
    Word 4: Schema (保留字段, 当前版本为 0)

视口变换
    Xf = X0 + (Xndc + 1) * W / 2
    Yf = Y0 + (Yndc + 1) * H / 2
    Zf = Zmin + Zndc * (Zmax - Zmin)
*/

/*  Command Buffer 生命周期
 *                             Allocate
 *                                │
 *                                ▼
 *                  ┌──────────────────────────┐
 *                  │         Initial          │◀┄┄┄┄┄┄┄┄┄┐
 *                  │         初始状态         │           ┆
 *                  └──────────────────────────┘           ┆
 *                                │                        ┆
 *                                │ begin()                ┆ Reset
 *                                ▼                        ┆ 满足重置条件
 *                  ┌──────────────────────────┐           ┆
 *                  │        Recording         │┄┄┄┄┄┄┄┄┄┄┄┤
 *                  │         录制状态         │           ┆
 *                  └──────────────────────────┘           ┆
 *                                │                        ┆
 *                                │ end()                  ┆
 *                                ▼                        ┆
 *                  ┌──────────────────────────┐           ┆
 *    ┌───────────▶│        Executable        │┄┄┄┄┄┄┄┄┄┄┄┤
 *    │             │        可执行状态        │           ┆
 *    │             └──────────────────────────┘           ┆
 *    │                           │                        ┆
 *    │ 普通提交完成              │ Submit                 ┆
 *    │                           ▼                        ┆
 *    │             ┌──────────────────────────┐           ┆
 *    └─────────────│         Pending          │           ┆ Pending
 *                  │        执行未完成        │           ┆ 禁止重置
 *                  └──────────────────────────┘           ┆
 *                                │                        ┆
 *                                │ 完成 · OneTimeSubmit   ┆
 *                                ▼                        ┆
 *                  ┌──────────────────────────┐           ┆
 *                  │         Invalid          │┄┄┄┄┄┄┄┄┄┄┄┘
 *                  │         失效状态         │
 *                  └──────────────────────────┘
 *
 * 主要生命周期路径: 省略隐式重置, 引用对象销毁导致失效, Secondary 生命周期联动及特殊重复提交等分支
 */

class HelloTriangleApplication
{
    // ========================Member variables========================
private:
    GLFWwindow *mWindow{nullptr};
    vk::raii::Context mContext;
    vk::raii::Instance mInstance{nullptr};
    vk::raii::DebugUtilsMessengerEXT mDebugMessenger{nullptr};
    vk::raii::SurfaceKHR mSurface{nullptr};
    vk::raii::PhysicalDevice mPhysicalDevice{nullptr};
    vk::raii::Device mDevice{nullptr};
    vk::raii::Queue mGraphicsQueue{nullptr};
    uint32_t mGraphicsPresentFamilyIndex{VK_QUEUE_FAMILY_IGNORED};
    vk::raii::SwapchainKHR mSwapChain{nullptr};

    std::vector<vk::Image> mSwapChainImages;
    std::vector<vk::raii::ImageView> mSwapChainImageViews;

    vk::SurfaceFormatKHR mSwapChainSurfaceFormat{};
    vk::Extent2D mSwapChainExtent{};

    vk::raii::PipelineLayout mPipelineLayout{nullptr};
    vk::raii::Pipeline mGraphicsPipeline{nullptr};

    vk::raii::CommandPool mCommandPool{nullptr};
    vk::raii::CommandBuffer mCommandBuffer{nullptr};

    vk::raii::Semaphore mImageAvailableSemaphore{nullptr};
    std::vector<vk::raii::Semaphore> mRenderFinishedSemaphores; // 数量与 Swapchain Images 数量相同
    vk::raii::Fence mInFlightFence{nullptr};

    std::vector<vk::raii::Fence> mPresentFences;
    // 记录每个 Fence 是否对应一次尚未被 Host 确认完成的 Present
    // 1. 刚创建, 还没有关联任何 Present 2.已经关联 Present, 但尚未完成
    // 如果退出时无条件等待全部 Fence, 就可能等待一个从来没有被任何操作使用过的 Fence, 造成永久等待
    std::vector<uint8_t> mPresentFencePending;

    // ========================Member functions========================
public:
    void run()
    {
        try
        {
            initWindow();
            initVulkan();
            mainLoop();
        }
        catch (...)
        {
            cleanup();
            throw;
        }

        const bool deviceOk = finishOutstandingWork();
        cleanup();
        if (!deviceOk)
        {
            throw std::runtime_error("Device lost during shutdown");
        }
    }

private:
    [[nodiscard]] static std::filesystem::path getExecutableDirectory()
    {
        std::wstring buffer(260, L'\0');

        while (true)
        {
            const DWORD length = GetModuleFileNameW(
                nullptr,
                buffer.data(),
                static_cast<DWORD>(buffer.size()));

            if (length == 0)
            {
                throw std::runtime_error("Failed to get executable path");
            }

            if (length < buffer.size())
            {
                buffer.resize(length);

                return std::filesystem::path(buffer).parent_path();
            }

            if (buffer.size() >= 32768)
            {
                throw std::runtime_error("Executable path is too long");
            }

            buffer.resize(std::min(buffer.size() * 2, std::size_t{32768}));
        }
    }

    [[nodiscard]] static std::vector<uint32_t> readSpirv(const std::filesystem::path &path)
    {
        // 1. 打开 SPIR-V 文件, 并以二进制模式读取文件内容, 同时将文件指针移动到文件末尾以获取文件大小
        // Windows 文本模式可能进行换行等转换, 而 SPIR-V 必须保留原始二进制内容, 不能使用普通文本读取方式
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            throw std::runtime_error("Failed to open SPIR-V file");
        }

        const std::streamoff fileSize = file.tellg();
        constexpr std::streamoff kSpirvWordSize = sizeof(uint32_t);
        constexpr std::streamoff kSpirvHeaderSize = 5 * kSpirvWordSize;
        // 2. 检查文件大小查询结果
        if (!file || fileSize < 0)
        {
            throw std::runtime_error("Failed to determine SPIR-V file size");
        }
        // 3. 检查是否包含完整 Header
        if (fileSize < kSpirvHeaderSize)
        {
            throw std::runtime_error("SPIR-V file is too small");
        }
        // 4. 检查是否由完整的 32-bit Words 组成
        if (fileSize % kSpirvWordSize != 0)
        {
            throw std::runtime_error("SPIR-V file size is not a multiple of 4");
        }
        // 5. 检查文件大小是否能由 size_t 和 streamsize 表示
        if (!std::in_range<std::size_t>(fileSize) || !std::in_range<std::streamsize>(fileSize))
        {
            throw std::runtime_error("SPIR-V file is too large");
        }
        std::vector<uint32_t> code(static_cast<std::size_t>(fileSize) / sizeof(uint32_t));

        // 6. 将文件指针移动到文件开头, 并读取整个文件内容到 code 向量中
        if (!file.seekg(0, std::ios::beg) || !file.read(reinterpret_cast<char *>(code.data()), static_cast<std::streamsize>(fileSize)))
        {
            throw std::runtime_error("Failed to read complete SPIR-V file");
        }

        // 7. 检查 SPIR-V 文件的魔数是否正确, 以确保文件格式有效
        constexpr uint32_t kSpirvMagicNumber = 0x07230203;
        if (code.front() != kSpirvMagicNumber)
        {
            throw std::runtime_error("Invalid SPIR-V magic number");
        }
        return code;
    }

    void initWindow()
    {
        if (glfwInit() != GLFW_TRUE)
        {
            throw std::runtime_error("Failed to initialize GLFW");
        }

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        mWindow = glfwCreateWindow(kWindowWidth, kWindowHeight, "Vulkan", nullptr, nullptr);
        if (!mWindow)
        {
            throw std::runtime_error("Failed to create GLFW window");
        }
    }

    void initVulkan()
    {
        createInstance();
        setupDebugMessenger();
        createSurface();
        pickPhysicalDevice();
        createLogicalDevice();
        createSwapChain();
        createImageViews();
        createGraphicsPipeline();

        createCommandPool();
        createCommandBuffer();
        createSyncObjects();

#ifndef NDEBUG
        testDrawCommandRecording();
        testSyncObjects();
#endif
    }

    void mainLoop()
    {
        while (!glfwWindowShouldClose(mWindow))
        {
            glfwPollEvents();
            if (glfwWindowShouldClose(mWindow))
            {
                break;
            }
            drawFrame();
        }
    }

    void cleanup() noexcept
    {
        mCommandBuffer.clear();
        mPresentFencePending.clear();
        mPresentFences.clear();
        mRenderFinishedSemaphores.clear();
        mSwapChainImageViews.clear();
        mSwapChainImages.clear();
        mSwapChain.clear();
        mSurface.clear(); // 先释放 Surface, 再销毁其对应的 GLFW Window
        if (mWindow)
        {
            glfwDestroyWindow(mWindow);
            mWindow = nullptr;
        }
        glfwTerminate();
    }

    [[nodiscard]] bool finishOutstandingWork() noexcept
    {
        if (!*mDevice)
        {
            return true;
        }

        try
        {
            // 等待所有普通队列工作
            mDevice.waitIdle();

            // 遍历 mPresentFencePending
            // 调用 waitForPresentFence(i)
            for (size_t i = 0; i < mPresentFencePending.size(); ++i)
            {
                if (mPresentFencePending[i] != 0)
                {
                    waitForPresentFence(i);
                }
            }

            return true;
        }
        catch (const vk::DeviceLostError &)
        {
            return false;
        }
        catch (...)
        {
            // 没有取得资源安全销毁证明
            std::abort();
        }
    }

    void createInstance()
    {
        // 获取所需的 Extension 列表及其数量, 并检查当前运行环境是否支持这些 Extension, 缺少任何 Extension 则抛出异常
        const std::vector<const char *> extensions = getRequiredInstanceExtensions();
        const std::vector<vk::ExtensionProperties> availableExtensions = mContext.enumerateInstanceExtensionProperties();
        for (const char *required : extensions)
        {
            const bool supported = std::ranges::any_of(
                availableExtensions, [required](const vk::ExtensionProperties &extension)
                { return std::strcmp(extension.extensionName, required) == 0; });

            if (!supported)
            {
                throw std::runtime_error(std::string("Missing required Vulkan instance extension: ") + required);
            }
        }

        // 获取当前运行环境可枚举的 Instance Layer 信息并检查是否包含所需的验证层, 缺少任何验证层则抛出异常
        std::vector<const char *> requiredLayers{};
        if (kEnableValidationLayers)
        {
            requiredLayers.emplace_back("VK_LAYER_KHRONOS_validation");
        }
        if (!requiredLayers.empty())
        {
            const std::vector<vk::LayerProperties> availableLayers = mContext.enumerateInstanceLayerProperties();
            for (const char *required : requiredLayers)
            {
                const bool layerFound = std::ranges::any_of(
                    availableLayers, [required](const vk::LayerProperties &layer)
                    { return std::strcmp(layer.layerName, required) == 0; });

                if (!layerFound)
                {
                    throw std::runtime_error(std::string("Missing required Vulkan validation layer: ") + required);
                }
            }
        }

        constexpr vk::ApplicationInfo appInfo{
            .pApplicationName = "Hello Triangle",
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName = "No Engine",
            .engineVersion = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion = vk::ApiVersion14};

        vk::InstanceCreateInfo createInfo{
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
            .ppEnabledLayerNames = requiredLayers.data(),
            .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
            .ppEnabledExtensionNames = extensions.data()};

        mInstance = vk::raii::Instance(mContext, createInfo);
    }

    std::vector<const char *> getRequiredInstanceExtensions()
    {
        std::vector<const char *> extensions{};

        // 获取 GLFW 所需的 Vulkan 实例扩展及其数量
        uint32_t glfwExtensionCount = 0;
        const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        if (!glfwExtensions || glfwExtensionCount == 0)
        {
            throw std::runtime_error("Failed to get required GLFW extensions");
        }
        // 将 GLFW 所需的扩展添加到 extensions 向量中
        extensions.insert(extensions.end(), glfwExtensions, glfwExtensions + glfwExtensionCount);

        // 当启用验证层时, 追加 VK_EXT_debug_utils 扩展
        if (kEnableValidationLayers)
        {
            extensions.emplace_back(vk::EXTDebugUtilsExtensionName);
        }

        // 供给 Presentation Fence 以在合理的时机销毁对应 Swapchain
        extensions.emplace_back(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
        extensions.emplace_back(VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME);

        return extensions;
    }

    static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type,
        const vk::DebugUtilsMessengerCallbackDataEXT *callbackData, void *userData)
    {
        (void *)userData; // Unused parameter
        std::cerr << "Type: " << vk::to_string(type) << ", Severity: " << vk::to_string(severity) << ", Message: " << callbackData->pMessage << std::endl;
        return VK_FALSE;
    }

    void setupDebugMessenger()
    {
        if (!kEnableValidationLayers)
            return;

        vk::DebugUtilsMessengerCreateInfoEXT messengerInfo{
            .messageSeverity =
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,

            .messageType =
                vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,

            .pfnUserCallback = &debugCallback};

        mDebugMessenger = mInstance.createDebugUtilsMessengerEXT(messengerInfo);
    }

    void createSurface()
    {
        VkSurfaceKHR surface = VK_NULL_HANDLE;
        if (glfwCreateWindowSurface(static_cast<VkInstance>(*mInstance), mWindow, nullptr, &surface) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to create window surface");
        }
        mSurface = vk::raii::SurfaceKHR(mInstance, surface);
    }

    void pickPhysicalDevice()
    {
        // 枚举-筛选-保存可用的物理设备, 并选择一个合适的物理设备
        std::vector<vk::raii::PhysicalDevice> physicalDevices = mInstance.enumeratePhysicalDevices();
        if (physicalDevices.empty())
        {
            throw std::runtime_error("Failed to find GPUs with Vulkan support");
        }

        // 使用 std::ranges::find_if 查找第一个满足 isDeviceSuitable 条件的物理设备, 如果没有找到则抛出异常
        const auto it = std::ranges::find_if(physicalDevices, [this](const vk::raii::PhysicalDevice &device)
                                             { return isDeviceSuitable(device); });
        if (it == physicalDevices.end())
        {
            throw std::runtime_error("Failed to find a suitable GPU");
        }
        else
        {
            std::cout << "Selected GPU: " << it->getProperties().deviceName << std::endl;
        }
        mPhysicalDevice = std::move(*it);
    }

    bool isDeviceSuitable(const vk::raii::PhysicalDevice &device) const
    {
        // 检查物理设备是否满足应用程序的需求, 返回 true 表示适合, false 表示不适合
        const vk::PhysicalDeviceProperties properties = device.getProperties();

#ifndef NDEBUG
        std::cout << "===================================================================\n";
        std::cout << "Device Name: " << properties.deviceName << "\n";
        std::cout << "Device Type: " << vk::to_string(properties.deviceType) << "\n";
        std::cout << "API Version: " << VK_VERSION_MAJOR(properties.apiVersion) << "."
                  << VK_VERSION_MINOR(properties.apiVersion) << "."
                  << VK_VERSION_PATCH(properties.apiVersion) << "\n";
#endif

        // 检查 Vulkan API 版本是否满足要求, 要求至少支持 Vulkan 1.4
        const bool supportsRequiredApi = properties.apiVersion >= vk::ApiVersion14;
        if (!supportsRequiredApi)
        {
            std::cerr << "Device does not support required Vulkan API version 1.4\n";
            return false;
        }

        const std::vector<vk::QueueFamilyProperties> queueFamilies = device.getQueueFamilyProperties();
        if (queueFamilies.empty())
        {
            std::cerr << "Device has no queue families\n";
            return false;
        }

#ifndef NDEBUG
        std::cout << "Queue Family Count: " << queueFamilies.size() << "\n";
        for (const auto &queueFamily : queueFamilies)
        {
            std::cout << "..............................................................\n";
            std::cout << "Queue Family Index: " << &queueFamily - &queueFamilies[0] << "\n";
            std::cout << "Queue Count: " << queueFamily.queueCount << "\n";
            std::cout << "Queue Flags: " << vk::to_string(queueFamily.queueFlags) << "\n";
        }
        std::cout << "===================================================================\n";
#endif

        // 检查物理设备是否支持所需的队列族, 需要至少同时支持图形&呈现(现阶段避免跨队列同步)
        const bool supports = std::ranges::any_of(std::views::iota(size_t{0}, queueFamilies.size()), [&](size_t i)
                                                  { return (queueFamilies[i].queueFlags & vk::QueueFlagBits::eGraphics) && device.getSurfaceSupportKHR(static_cast<uint32_t>(i), *mSurface); });
        if (!supports)
        {
            std::cerr << "Device does not support required queue families for graphics and present\n";
            return false;
        }

        // 检查物理设备是否支持所需的扩展, 需要至少支持 VK_KHR_swapchain 扩展
        const std::vector<vk::ExtensionProperties> requiredExtensions = device.enumerateDeviceExtensionProperties();
        constexpr std::array minimumExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME};
        const bool supportsRequiredExtensions = std::ranges::all_of(minimumExtensions, [&](const char *required)
                                                                    { return std::ranges::any_of(requiredExtensions, [required](const vk::ExtensionProperties &extension)
                                                                                                 { return std::strcmp(extension.extensionName, required) == 0; }); });
        if (!supportsRequiredExtensions)
        {
            std::cerr << "Device does not support required extension: " << VK_KHR_SWAPCHAIN_EXTENSION_NAME << "\n";
            return false;
        }

        // 检查物理设备是否支持所需的特性, 需要至少支持 shaderDrawParameters、dynamicRendering, synchronization2 和 extendedDynamicState 特性
        const auto features = device.getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceVulkan11Features,
            vk::PhysicalDeviceVulkan13Features,
            vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
            vk::PhysicalDeviceSwapchainMaintenance1FeaturesKHR>();
        const bool supportsRequiredFeatures =
            features.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
            features.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
            features.get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
            features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
            features.get<vk::PhysicalDeviceSwapchainMaintenance1FeaturesKHR>().swapchainMaintenance1;
        if (!supportsRequiredFeatures)
        {
            std::cerr << "Device does not support required features: shaderDrawParameters, dynamicRendering, synchronization2, extendedDynamicState\n";
            return false;
        }
        return true;
    }

    void createLogicalDevice()
    {
        // 获取支持图形操作&呈现的队列族索引, 以及队列信息
        const std::vector<vk::QueueFamilyProperties> queueFamilies = mPhysicalDevice.getQueueFamilyProperties();
        std::optional<uint32_t> graphicsPresentFamilyIndex;
        for (uint32_t index = 0; index < queueFamilies.size(); ++index)
        {
            const bool graphics = static_cast<bool>(queueFamilies[index].queueFlags & vk::QueueFlagBits::eGraphics);
            const bool present = graphics && mPhysicalDevice.getSurfaceSupportKHR(index, *mSurface);
            if (present)
            {
                graphicsPresentFamilyIndex = index;
                break;
            }
        }
        if (!graphicsPresentFamilyIndex)
        {
            throw std::runtime_error("Failed to find a graphics and present queue family");
        }
        mGraphicsPresentFamilyIndex = graphicsPresentFamilyIndex.value();

#ifndef NDEBUG
        std::cout << "Graphics/Present Queue Family Index: " << mGraphicsPresentFamilyIndex << '\n';
#endif

        const float queuePriority = 0.5f;
        vk::DeviceQueueCreateInfo queueCreateInfo{
            .queueFamilyIndex = mGraphicsPresentFamilyIndex,
            .queueCount = 1,
            .pQueuePriorities = &queuePriority};

        // 使用 StructureChain 在创建逻辑设备时启用所需的特性
        vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
                           vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
                           vk::PhysicalDeviceSwapchainMaintenance1FeaturesKHR>
            featureChain = {{},
                            {.shaderDrawParameters = true},
                            {.synchronization2 = true,
                             .dynamicRendering = true},
                            {.extendedDynamicState = true},
                            {.swapchainMaintenance1 = true}};

        // 指定所需的设备扩展, 这里仅启用 VK_KHR_swapchain 扩展
        const std::vector<const char *> requiredDeviceExtensions{vk::KHRSwapchainExtensionName, vk::KHRSwapchainMaintenance1ExtensionName};

        vk::DeviceCreateInfo deviceCreateInfo{
            .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &queueCreateInfo,
            .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size()),
            .ppEnabledExtensionNames = requiredDeviceExtensions.data()};

        mDevice = vk::raii::Device(mPhysicalDevice, deviceCreateInfo);
#ifndef NDEBUG
        std::cout << "Synchronization2 Enabled: " << (featureChain.get<vk::PhysicalDeviceVulkan13Features>().synchronization2 ? "Yes" : "No") << '\n';
        std::cout << "Swapchain Maintenance1 Enabled: " << (featureChain.get<vk::PhysicalDeviceSwapchainMaintenance1FeaturesKHR>().swapchainMaintenance1 ? "Yes" : "No") << '\n';
#endif
        mGraphicsQueue = vk::raii::Queue(mDevice, mGraphicsPresentFamilyIndex, 0);
    }

    void createSwapChain()
    {
        // 图像数量, 尺寸, 用途等限制
        const vk::SurfaceCapabilitiesKHR capabilities = mPhysicalDevice.getSurfaceCapabilitiesKHR(*mSurface);

        // 可以使用什么像素格式与颜色空间
        const std::vector<vk::SurfaceFormatKHR> formats = mPhysicalDevice.getSurfaceFormatsKHR(*mSurface);

        // 图像如何排队等待呈现
        const std::vector<vk::PresentModeKHR> presentModes = mPhysicalDevice.getSurfacePresentModesKHR(*mSurface);

        // 选择交换链的图像数量, 尺寸, 像素格式与颜色空间, 呈现模式
        const uint32_t imageCount = chooseSwapMinImageCount(capabilities);
        mSwapChainSurfaceFormat = chooseSwapSurfaceFormat(formats);
        mSwapChainExtent = chooseSwapExtent(capabilities);
        if (mSwapChainExtent.width == 0 || mSwapChainExtent.height == 0)
        {
            throw std::runtime_error("Cannot create swapchain with zero extent");
        }
        const vk::PresentModeKHR presentMode = chooseSwapPresentMode(presentModes);

        // 检查所选的复合 Alpha 模式是否受支持, 如果不受支持则从 ePreMultiplied、ePostMultiplied、eInherit 中选出一个受支持的模式
        const auto supported = capabilities.supportedCompositeAlpha;
        vk::CompositeAlphaFlagBitsKHR compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
        if (!static_cast<bool>(supported & compositeAlpha))
        {
            if (static_cast<bool>(supported & vk::CompositeAlphaFlagBitsKHR::ePreMultiplied))
            {
                compositeAlpha = vk::CompositeAlphaFlagBitsKHR::ePreMultiplied;
            }
            else if (static_cast<bool>(supported & vk::CompositeAlphaFlagBitsKHR::ePostMultiplied))
            {
                compositeAlpha = vk::CompositeAlphaFlagBitsKHR::ePostMultiplied;
            }
            else if (static_cast<bool>(supported & vk::CompositeAlphaFlagBitsKHR::eInherit))
            {
                compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eInherit;
            }
            else
            {
                throw std::runtime_error("No supported composite alpha mode found");
            }
        }

        vk::SwapchainCreateInfoKHR swapChainCreateInfo{
            .surface = *mSurface,
            .minImageCount = imageCount,
            .imageFormat = mSwapChainSurfaceFormat.format,
            .imageColorSpace = mSwapChainSurfaceFormat.colorSpace,
            .imageExtent = mSwapChainExtent,
            .imageArrayLayers = 1,
            .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
            .imageSharingMode = vk::SharingMode::eExclusive, // 资源采用独占队列族所有权, 当前无需跨队列族转移
            .preTransform = capabilities.currentTransform,   // 不进行额外的变换, 直接使用当前 Surface 的变换
            .compositeAlpha = compositeAlpha,
            .presentMode = presentMode,
            .clipped = VK_TRUE};

        mSwapChain = vk::raii::SwapchainKHR(mDevice, swapChainCreateInfo);
        mSwapChainImages = mSwapChain.getImages();

#ifndef NDEBUG
        std::cout << "===================================================================\n";
        std::cout << "Surface Min Image Count: " << capabilities.minImageCount << ", Max Image Count:" << capabilities.maxImageCount << '\n';
        std::cout << "Surface Current Extent: " << capabilities.currentExtent.width << "x" << capabilities.currentExtent.height << '\n';
        std::cout << "Selected Swapchain Format: " << vk::to_string(mSwapChainSurfaceFormat.format) << '\n';
        std::cout << "Selected Color Space: " << vk::to_string(mSwapChainSurfaceFormat.colorSpace) << '\n';
        std::cout << "Selected Present Mode: " << vk::to_string(presentMode) << '\n';
        std::cout << "Selected Swapchain Extent: " << mSwapChainExtent.width << "x" << mSwapChainExtent.height << '\n';
        std::cout << "Selected Composite Alpha: " << vk::to_string(compositeAlpha) << '\n';
        std::cout << "Requested Image Count: " << imageCount << '\n';
        std::cout << "Actual Swapchain Image Count: " << mSwapChainImages.size() << '\n';
#endif
    }

    uint32_t chooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR &capabilities) const
    {
        // 根据 Vulkan 规范, minImageCount 尽量请求至少三张图像
        uint32_t count = std::max(3u, capabilities.minImageCount);
        if (capabilities.maxImageCount != 0 && count > capabilities.maxImageCount)
        {
            count = capabilities.maxImageCount;
        }
        return count;
    }

    vk::SurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR> &formats) const
    {
        // 优先选择 VK_FORMAT_B8G8R8A8_SRGB 和 VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
        for (const auto &format : formats)
        {
            if (format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear)
            {
                return format;
            }
        }
        // 如果没有找到, 则返回第一个可用的格式
        return formats[0];
    }

    vk::PresentModeKHR chooseSwapPresentMode(const std::vector<vk::PresentModeKHR> &modes) const
    {
        // 优先 Mailbox, 不支持即回退 FIFO
        for (const auto &mode : modes)
        {
            if (mode == vk::PresentModeKHR::eMailbox)
            {
                return mode;
            }
        }
        return vk::PresentModeKHR::eFifo;
    }

    vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR &capabilities) const
    {
        // Surface 已规定尺寸
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        {
            return capabilities.currentExtent;
        }

        // Surface 允许应用选择尺寸
        int width = 0, height = 0;
        glfwGetFramebufferSize(mWindow, &width, &height);
        vk::Extent2D actualExtent = {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
        actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
        return actualExtent;
    }

    void createImageViews()
    {
        mSwapChainImageViews.reserve(mSwapChainImages.size());
        for (const auto &image : mSwapChainImages)
        {
            vk::ImageViewCreateInfo createInfo{
                .image = image,
                .viewType = vk::ImageViewType::e2D,
                .format = mSwapChainSurfaceFormat.format,
                .components = vk::ComponentMapping{
                    .r = vk::ComponentSwizzle::eIdentity,
                    .g = vk::ComponentSwizzle::eIdentity,
                    .b = vk::ComponentSwizzle::eIdentity,
                    .a = vk::ComponentSwizzle::eIdentity},
                .subresourceRange = vk::ImageSubresourceRange{.aspectMask = vk::ImageAspectFlagBits::eColor, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}};

            mSwapChainImageViews.emplace_back(mDevice, createInfo);
        }
#ifndef NDEBUG
        std::cout << "Created ImageView Count: " << mSwapChainImageViews.size() << '\n';
#endif
    };

    [[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<uint32_t> &code) const
    {
        const vk::ShaderModuleCreateInfo createInfo{
            .codeSize = code.size() * sizeof(uint32_t),
            .pCode = code.data()};

        return vk::raii::ShaderModule(mDevice, createInfo);
    }

    void createGraphicsPipeline()
    {
        // 读取 SPIR-V 文件并创建 Shader Module
        const auto shaderPath = getExecutableDirectory() / "shaders" / "HelloTriangle.spv";
        const std::vector<uint32_t> shaderCode = readSpirv(shaderPath);
        vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);

        const vk::PipelineShaderStageCreateInfo vertShaderStageInfo{
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = *shaderModule,
            .pName = "vertMain"};

        const vk::PipelineShaderStageCreateInfo fragShaderStageInfo{
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = *shaderModule,
            .pName = "fragMain"};

        const std::array shaderStages{vertShaderStageInfo, fragShaderStageInfo};
#ifndef NDEBUG
        std::cout << "SPIR-V Byte Size: " << shaderCode.size() * sizeof(uint32_t) << " bytes\n";
        std::cout << "SPIR-V Word Count: " << shaderCode.size() << " words\n";
        std::cout << "Shader Module created successfully\n";
        std::cout << "Prepared Shader Stage Count:" << shaderStages.size() << '\n';
        std::cout << "Vertex Shader Entry Point: " << vertShaderStageInfo.pName << '\n';
        std::cout << "Fragment Shader Entry Point: " << fragShaderStageInfo.pName << '\n';
#endif

        // 设置动态状态, 顶点输入状态, 输入装配状态等固定管线状态
        const std::array dynamicStates{vk::DynamicState::eViewport, vk::DynamicState::eScissor};
        vk::PipelineDynamicStateCreateInfo dynamicStateInfo{
            .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
            .pDynamicStates = dynamicStates.data()};

        vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
            .vertexBindingDescriptionCount = 0,
            .pVertexBindingDescriptions = nullptr,
            .vertexAttributeDescriptionCount = 0,
            .pVertexAttributeDescriptions = nullptr};

        vk::PipelineInputAssemblyStateCreateInfo inputAssemblyInfo{
            .topology = vk::PrimitiveTopology::eTriangleList,
            .primitiveRestartEnable = VK_FALSE};
#ifndef NDEBUG
        std::cout << "Prepared Dynamic State Count: " << dynamicStates.size() << '\n';
        std::cout << "Vertex Binding Description Count: " << vertexInputInfo.vertexBindingDescriptionCount << '\n';
        std::cout << "Vertex Attribute Description Count: " << vertexInputInfo.vertexAttributeDescriptionCount << '\n';
        std::cout << "Primitive Topology: " << vk::to_string(inputAssemblyInfo.topology) << '\n';
        std::cout << "Primitive Restart Enabled: " << (inputAssemblyInfo.primitiveRestartEnable ? "Yes" : "No") << '\n';
#endif

        // 设置视口状态, 光栅化状态等固定管线状态
        vk::PipelineViewportStateCreateInfo viewportState{
            .viewportCount = 1,
            .scissorCount = 1};

        vk::PipelineRasterizationStateCreateInfo rasterizer{
            .depthClampEnable = VK_FALSE,
            .rasterizerDiscardEnable = VK_FALSE,
            .polygonMode = vk::PolygonMode::eFill,
            .cullMode = vk::CullModeFlagBits::eBack,
            .frontFace = vk::FrontFace::eClockwise, // 当前顶点经过正高度 Viewport 变换后呈顺时针绕序
            .depthBiasEnable = VK_FALSE,
            .lineWidth = 1.0f};
#ifndef NDEBUG
        std::cout << "Prepared Viewport Count: " << viewportState.viewportCount << '\n';
        std::cout << "Prepared Scissor Count: " << viewportState.scissorCount << '\n';
        std::cout << "Polygon Mode: " << vk::to_string(rasterizer.polygonMode) << '\n';
        std::cout << "Cull Mode: " << vk::to_string(rasterizer.cullMode) << '\n';
        std::cout << "Front Face: " << vk::to_string(rasterizer.frontFace) << '\n';
        std::cout << "Depth Clamp Enabled: " << (rasterizer.depthClampEnable ? "Yes" : "No") << '\n';
        std::cout << "Rasterizer Discard Enabled: " << (rasterizer.rasterizerDiscardEnable ? "Yes" : "No") << '\n';
        std::cout << "Depth Bias Enabled: " << (rasterizer.depthBiasEnable ? "Yes" : "No") << '\n';
        std::cout << "Line Width: " << rasterizer.lineWidth << '\n';
#endif

        // 设置多重采样状态, 颜色混合状态等固定管线状态
        vk::PipelineMultisampleStateCreateInfo multisampling{
            .rasterizationSamples = vk::SampleCountFlagBits::e1,
            .sampleShadingEnable = VK_FALSE};

        const vk::PipelineColorBlendAttachmentState colorBlendAttachment{
            .blendEnable = VK_FALSE,
            .colorWriteMask =
                vk::ColorComponentFlagBits::eR |
                vk::ColorComponentFlagBits::eG |
                vk::ColorComponentFlagBits::eB |
                vk::ColorComponentFlagBits::eA};

        vk::PipelineColorBlendStateCreateInfo colorBlending{
            .logicOpEnable = VK_FALSE,
            .logicOp = vk::LogicOp::eCopy,
            .attachmentCount = 1,
            .pAttachments = &colorBlendAttachment};
#ifndef NDEBUG
        std::cout << "Rasterization Samples: " << vk::to_string(multisampling.rasterizationSamples) << '\n';
        std::cout << "Sample Shading Enabled: " << (multisampling.sampleShadingEnable ? "Yes" : "No") << '\n';
        std::cout << "Color Blend Enabled: " << (colorBlendAttachment.blendEnable ? "Yes" : "No") << '\n';
        std::cout << "Color Write Mask: " << vk::to_string(colorBlendAttachment.colorWriteMask) << '\n';
        std::cout << "Color Blend Attachment Count: " << colorBlending.attachmentCount << '\n';
        std::cout << "Logic Op Enabled: " << (colorBlending.logicOpEnable ? "Yes" : "No") << '\n';
#endif

        // 创建 Pipeline Layout, 这里不使用 Descriptor Set 和 Push Constant
        const vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
            .setLayoutCount = 0,
            .pSetLayouts = nullptr,
            .pushConstantRangeCount = 0,
            .pPushConstantRanges = nullptr};

        mPipelineLayout = vk::raii::PipelineLayout(mDevice, pipelineLayoutInfo);
#ifndef NDEBUG
        std::cout << "Pipeline Layout created successfully" << '\n';
        std::cout << "Descriptor Set Layout Count: " << pipelineLayoutInfo.setLayoutCount << '\n';
        std::cout << "Push Constant Range Count: " << pipelineLayoutInfo.pushConstantRangeCount << '\n';
#endif

        // 使用 StructureChain 组装 Graphics Pipeline 创建参数, 采用 Dynamic Rendering, 不使用传统 RenderPass
        vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
            // Graphics Pipeline Create Info
            {.stageCount = static_cast<uint32_t>(shaderStages.size()),
             .pStages = shaderStages.data(),

             .pVertexInputState = &vertexInputInfo,
             .pInputAssemblyState = &inputAssemblyInfo,
             .pViewportState = &viewportState,
             .pRasterizationState = &rasterizer,
             .pMultisampleState = &multisampling,
             .pDepthStencilState = nullptr,
             .pColorBlendState = &colorBlending,
             .pDynamicState = &dynamicStateInfo,

             .layout = *mPipelineLayout,
             .renderPass = nullptr},
            // Pipeline Rendering Create Info
            {.viewMask = 0,
             .colorAttachmentCount = 1,
             .pColorAttachmentFormats = &mSwapChainSurfaceFormat.format,
             .depthAttachmentFormat = vk::Format::eUndefined,
             .stencilAttachmentFormat = vk::Format::eUndefined}};
#ifndef NDEBUG
        const auto &renderingInfo = pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>();
        const auto &graphicsInfo = pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>();
        std::cout << "Dynamic Rendering Color Attachment Count: " << renderingInfo.colorAttachmentCount << '\n';
        std::cout << "Color Attachment Format: " << vk::to_string(renderingInfo.pColorAttachmentFormats[0]) << '\n';
        std::cout << "Depth Attachment Format: " << vk::to_string(renderingInfo.depthAttachmentFormat) << '\n';
        std::cout << "Stencil Attachment Format: " << vk::to_string(renderingInfo.stencilAttachmentFormat) << '\n';
        std::cout << "Traditional RenderPass Used: " << (graphicsInfo.renderPass ? "Yes" : "No") << '\n';
        std::cout << "Pipeline Rendering Info Linked: " << (graphicsInfo.pNext == &renderingInfo ? "Yes" : "No") << '\n';
#endif

        mGraphicsPipeline = vk::raii::Pipeline(mDevice, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
#ifndef NDEBUG
        std::cout << "Graphics Pipeline created successfully\n";
#endif
    }

    void createCommandPool()
    {
        const vk::CommandPoolCreateInfo poolInfo{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = mGraphicsPresentFamilyIndex};

        mCommandPool = vk::raii::CommandPool(mDevice, poolInfo);

#ifndef NDEBUG
        std::cout << "Command Pool created successfully\n";
        std::cout << "Command Pool Queue Family Index: " << poolInfo.queueFamilyIndex << '\n';
        std::cout << "Command Pool Flags: " << vk::to_string(poolInfo.flags) << '\n';
#endif
    }

    void createCommandBuffer()
    {
        // 1. Initial State — 初始状态
        const vk::CommandBufferAllocateInfo allocInfo{
            .commandPool = *mCommandPool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = 1};
        vk::raii::CommandBuffers commandBuffers(mDevice, allocInfo);
        mCommandBuffer = std::move(commandBuffers.front());

#ifndef NDEBUG
        // 4. 输出实际分配信息
        std::cout << "Command Buffer allocated successfully\n";
        std::cout << "Command Buffer Level: " << vk::to_string(allocInfo.level) << '\n';
        std::cout << "Allocated Command Buffer Count: " << commandBuffers.size() << '\n';
#endif
    }

    void createSyncObjects()
    {
        // 作为 Image Available Semaphore
        const vk::SemaphoreCreateInfo semaphoreInfo{};
        mImageAvailableSemaphore = vk::raii::Semaphore(mDevice, semaphoreInfo);

        // 创建对应数量的 Render Finished Semaphore
        const uint32_t semaphoreCount = static_cast<uint32_t>(mSwapChainImages.size());
        mRenderFinishedSemaphores.reserve(semaphoreCount);
        for (uint32_t i = 0; i < semaphoreCount; ++i)
        {
            mRenderFinishedSemaphores.emplace_back(mDevice, semaphoreInfo);
        }

        // 创建初始状态为 Signaled 的 Fence, 使第一帧等待 Fence 时能够立即返回, 无需为首帧单独设计等待逻辑
        const vk::FenceCreateInfo fenceInfo{
            .flags = vk::FenceCreateFlagBits::eSignaled};
        mInFlightFence = vk::raii::Fence(mDevice, fenceInfo);

        // 创建对应数量的 Present Fence, 用于在提交呈现命令后等待 GPU 完成呈现操作
        const vk::FenceCreateInfo presentFenceInfo{};
        mPresentFences.reserve(mSwapChainImages.size());
        for (std::size_t i = 0; i < mSwapChainImages.size(); ++i)
        {
            mPresentFences.emplace_back(mDevice, presentFenceInfo);
        }
        mPresentFencePending.assign(mSwapChainImages.size(), 0);

#ifndef NDEBUG
        std::cout << "Synchronization objects created successfully\n";
        std::cout << "Image Available Semaphore created\n";
        std::cout << "Render Finished Semaphore Count: " << mRenderFinishedSemaphores.size() << '\n';
        std::cout << "In-Flight Fence created with initial state Signaled\n";
#endif
    }

    void transitionSwapChainImageLayout(
        uint32_t imageIndex,
        vk::ImageLayout oldLayout,
        vk::ImageLayout newLayout,
        vk::PipelineStageFlags2 srcStageMask,
        vk::AccessFlags2 srcAccessMask,
        vk::PipelineStageFlags2 dstStageMask,
        vk::AccessFlags2 dstAccessMask)
    {
        // 完成 ImageMemoryBarrier2
        vk::ImageMemoryBarrier2 imageMemoryBarrier{
            .srcStageMask = srcStageMask,
            .srcAccessMask = srcAccessMask,
            .dstStageMask = dstStageMask,
            .dstAccessMask = dstAccessMask,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, // 不进行队列族间的所有权转移
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = mSwapChainImages.at(imageIndex),
            .subresourceRange = vk::ImageSubresourceRange{
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1}};

        // 组装 DependencyInfo
        const vk::DependencyInfo dependencyInfo{
            .dependencyFlags = {},
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &imageMemoryBarrier};

        // 录制 Pipeline Barrier
        mCommandBuffer.pipelineBarrier2(dependencyInfo);
    }

    void waitForInFlightFence()
    {
        vk::Result result;
        do
        {
            // 使用 mDevice.waitForFences() 等待 mInFlightFence
            result = mDevice.waitForFences(*mInFlightFence, vk::True, std::numeric_limits<uint64_t>::max());

        } while (result == vk::Result::eTimeout);

        // 确认结果为 eSuccess, 否则抛出异常
        if (result != vk::Result::eSuccess)
        {
            throw std::runtime_error("Failed to wait for in-flight fence");
        }
    }

    void waitForPresentFence(std::size_t imageIndex)
    {
        auto &pending = mPresentFencePending.at(imageIndex);
        if (pending == 0)
        {
            return;
        }

        // 等待 mPresentFences[imageIndex], 检查等待结果, 只有等待成功才将 pending 设置为 0
        vk::Result result;
        do
        {
            result = mDevice.waitForFences(*mPresentFences.at(imageIndex), vk::True, kPresentFenceTimeoutNs);
        } while (result == vk::Result::eTimeout);
    }

#ifndef NDEBUG
    void testDrawCommandRecording()
    {
        for (std::size_t i = 0; i < mSwapChainImages.size(); ++i)
        {
            recordCommandBuffer(static_cast<uint32_t>(i));

            std::cout << "Draw command recording succeeded for image: " << i << '\n';
        }
        mCommandBuffer.reset({});
        std::cout << "Draw command recording test completed\n";
    }

    void testSyncObjects()
    {
        const vk::Result result01 = mInFlightFence.getStatus();
        if (result01 != vk::Result::eSuccess)
        {
            throw std::runtime_error("In-Flight Fence initial state test failed");
        }

        const vk::Result result02 = mDevice.waitForFences(*mInFlightFence, vk::True, 0);
        if (result02 != vk::Result::eSuccess)
        {
            throw std::runtime_error("In-Flight Fence wait test failed");
        }

        const vk::FenceCreateInfo fenceInfo{};
        vk::raii::Fence testFence01(mDevice, fenceInfo);
        const vk::Result result03 = testFence01.getStatus();
        if (result03 != vk::Result::eNotReady)
        {
            throw std::runtime_error("Test Fence initial state test failed");
        }
        const vk::Result result04 = mDevice.waitForFences(*testFence01, vk::True, 0);
        if (result04 != vk::Result::eTimeout)
        {
            throw std::runtime_error("Unsignaled Fence wait test failed");
        }

        vk::raii::Fence testFence02(mDevice, vk::FenceCreateInfo{.flags = vk::FenceCreateFlagBits::eSignaled});
        const vk::Result result05 = testFence02.getStatus();
        if (result05 != vk::Result::eSuccess)
        {
            throw std::runtime_error("Test Fence initial state test failed");
        }
        mDevice.resetFences(*testFence02);
        const vk::Result result06 = testFence02.getStatus();
        if (result06 != vk::Result::eNotReady)
        {
            throw std::runtime_error("Test Fence reset test failed");
        }
        const vk::Result result07 = mDevice.waitForFences(*testFence02, vk::True, 0);
        if (result07 != vk::Result::eTimeout)
        {
            throw std::runtime_error("Test Fence wait test failed");
        }

        const vk::Result result08 = mInFlightFence.getStatus();
        if (result08 != vk::Result::eSuccess)
        {
            throw std::runtime_error("In-Flight Fence final state test failed");
        }

        if (mRenderFinishedSemaphores.size() != mSwapChainImages.size())
        {
            throw std::runtime_error(
                "Render Finished Semaphore count mismatch");
        }

        std::cout << "Synchronization objects test passed\n";
    }
#endif

    void recordCommandBuffer(uint32_t imageIndex)
    {
        // 1. 开始命令录制
        mCommandBuffer.begin({});

        // 2. 转换至颜色附件布局
        transitionSwapChainImageLayout(
            imageIndex,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::AccessFlagBits2::eColorAttachmentWrite);

        // 3. 配置 Rendering Attachment 和 Rendering Info
        vk::ClearColorValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);

        const vk::RenderingAttachmentInfo attachmentInfo{
            .imageView = *mSwapChainImageViews.at(imageIndex),
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .resolveMode = vk::ResolveModeFlagBits::eNone,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = clearColor};

        const vk::RenderingInfo renderingInfo{
            .renderArea = vk::Rect2D{.offset = vk::Offset2D{0, 0}, .extent = mSwapChainExtent},
            .layerCount = 1,
            .viewMask = 0,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachmentInfo,
            .pDepthAttachment = nullptr,
            .pStencilAttachment = nullptr};

        // 4. 开始动态渲染
        mCommandBuffer.beginRendering(renderingInfo);

        // 5. 绑定 Graphics Pipeline
        mCommandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *mGraphicsPipeline);

        // 6. 设置 Viewport 和 Scissor
        const vk::Viewport viewport{
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(mSwapChainExtent.width),
            .height = static_cast<float>(mSwapChainExtent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f};
        mCommandBuffer.setViewport(0, viewport);

        const vk::Rect2D scissor{
            .offset = vk::Offset2D{0, 0},
            .extent = mSwapChainExtent};
        mCommandBuffer.setScissor(0, scissor);

        // 7. 录制 Draw
        mCommandBuffer.draw(3, 1, 0, 0);

        // 8. 结束动态渲染
        mCommandBuffer.endRendering();

        // 9. 转换至呈现布局
        transitionSwapChainImageLayout(
            imageIndex,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eNone,
            {});

        // 10. 结束命令录制
        mCommandBuffer.end();
    }

    void submitDrawCommands(uint32_t imageIndex)
    {
        // 1. 组装 Wait Semaphore Info
        const vk::SemaphoreSubmitInfo waitInfo{
            .semaphore = *mImageAvailableSemaphore,
            .value = 0,
            .stageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            .deviceIndex = 0};

        // 2. 组装 Command Buffer Info
        const vk::CommandBufferSubmitInfo commandBufferInfo{
            .commandBuffer = *mCommandBuffer,
            .deviceMask = 1};

        // 3. 组装 Signal Semaphore Info
        const vk::SemaphoreSubmitInfo signalInfo{
            .semaphore = *mRenderFinishedSemaphores.at(imageIndex),
            .value = 0,
            .stageMask = vk::PipelineStageFlagBits2::eAllCommands,
            .deviceIndex = 0};

        // 4. 组装 SubmitInfo2
        const vk::SubmitInfo2 submitInfo{
            .flags = {},
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &waitInfo,
            .commandBufferInfoCount = 1,
            .pCommandBufferInfos = &commandBufferInfo,
            .signalSemaphoreInfoCount = 1,
            .pSignalSemaphoreInfos = &signalInfo};

        // 5. Reset In-Flight Fence
        mDevice.resetFences(*mInFlightFence);

        // 6. 调用 submit2()
        mGraphicsQueue.submit2(submitInfo, *mInFlightFence);
    }

    void drawFrame()
    {
        // 1. 等待上一轮 Graphics Fence
        waitForInFlightFence();

        // 2. 使用正式 ImageAvailable Semaphore 获取图像
        const auto [result, imageIndex] = mSwapChain.acquireNextImage(kAcquireTimeoutNs, *mImageAvailableSemaphore, nullptr);

        // 3. 检查 Acquire Result
        // 只接受 eSuccess / eSuboptimalKHR
        // 其他结果终止本次实验
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("Failed to acquire swapchain image");
        }

        // 从成功 Acquire 开始,
        // 到 Graphics Fence 完成等待之前,
        // 必须保护尚未完成的设备 / WSI 操作
        try
        {
            // 4. 验证 Image Index 与各资源集合范围
            if (imageIndex >= mSwapChainImages.size())
            {
                throw std::runtime_error("mSwapChainImages Acquired image index out of range: " + std::to_string(imageIndex));
            }
            if (imageIndex >= mSwapChainImageViews.size())
            {
                throw std::runtime_error("mSwapChainImageViews Acquired image index out of range: " + std::to_string(imageIndex));
            }
            if (imageIndex >= mRenderFinishedSemaphores.size())
            {
                throw std::runtime_error("mRenderFinishedSemaphores Acquired image index out of range: " + std::to_string(imageIndex));
            }
            if (imageIndex >= mPresentFences.size())
            {
                throw std::runtime_error("mPresentFences Acquired image index out of range: " + std::to_string(imageIndex));
            }
            if (imageIndex >= mPresentFencePending.size())
            {
                throw std::runtime_error("mPresentFencePending Acquired image index out of range: " + std::to_string(imageIndex));
            }

            waitForPresentFence(imageIndex);
            mCommandBuffer.reset({});

            // 5. 录制绘制命令
            recordCommandBuffer(imageIndex);

            // 6. 提交命令
            submitDrawCommands(imageIndex);

            // 7. 等待本次 Graphics Submission 完成
            waitForInFlightFence();
        }
        catch (const vk::DeviceLostError &)
        {
            throw;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Fatal error during single-frame submission: " << e.what() << '\n';
            std::abort();
        }
        catch (...)
        {
            std::abort();
        }

        // 8. 确认正式 Fence 状态为 Signaled
        const vk::Result fenceStatus = mInFlightFence.getStatus();
        if (fenceStatus != vk::Result::eSuccess)
        {
            throw std::runtime_error("In-Flight Fence not signaled after submission, status: " + std::to_string(static_cast<int>(fenceStatus)));
        }

        // 9. 将 Command Buffer 恢复至 Initial
        mCommandBuffer.reset({});

        // 10. 输出实验通过信息
        std::cout << "Single-frame submission completed successfully for image index: " << imageIndex << '\n';
        std::cout << "Fence status after submission: " << vk::to_string(fenceStatus) << '\n';
        std::cout << "Command Buffer reset to initial state\n";
    }

    void presentImage(uint32_t imageIndex)
    {
        auto &pending = mPresentFencePending.at(imageIndex);

        const vk::Semaphore renderFinished = *mRenderFinishedSemaphores.at(imageIndex);

        const vk::SwapchainKHR swapChain = *mSwapChain;

        const vk::Fence presentFence = *mPresentFences.at(imageIndex);

        const vk::SwapchainPresentFenceInfoKHR fenceInfo{
            .swapchainCount = 1,
            .pFences = &presentFence};

        const vk::PresentInfoKHR presentInfo{
            .pNext = &fenceInfo,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &renderFinished,
            .swapchainCount = 1,
            .pSwapchains = &swapChain,
            .pImageIndices = &imageIndex,
            .pResults = nullptr};

        // 调用前必须已经完成旧 Present Fence 的等待
        if (pending != 0)
        {
            throw std::runtime_error("Previous presentation is not retired");
        }

        mDevice.resetFences(presentFence);

        vk::Result result;

        try
        {
            result = mGraphicsQueue.presentKHR(presentInfo);
        }
        catch (const vk::OutOfDateKHRError &)
        {
            pending = 1;
            throw;
        }
        catch (const vk::SurfaceLostKHRError &)
        {
            pending = 1;
            throw;
        }
        catch (const vk::OutOfHostMemoryError &)
        {
            throw;
        }
        catch (const vk::OutOfDeviceMemoryError &)
        {
            throw;
        }
        catch (const vk::DeviceLostError &)
        {
            throw;
        }
        catch (...)
        {
            // 无法确认本次呈现资源的使用状态
            std::abort();
        }

        if (result != vk::Result::eSuccess &&
            result != vk::Result::eSuboptimalKHR)
        {
            std::abort();
        }

        pending = 1;
    }
};

int main()
{
    try
    {
        HelloTriangleApplication app;
        app.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}