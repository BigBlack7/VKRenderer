# 03 — Drawing a Triangle

> Phase 1 · M1 First Triangle · [返回学习地图](../VulkanLearningRoadmap.md)

## 本章定位

在已验收的 M0 开发环境基础上，循序建立 `HelloTriangle` Sandbox。

从 GLFW 应用骨架出发，逐步创建 Vulkan Instance、设备与队列、呈现系统、图形管线、命令缓冲区及第一帧绘制。

各对象与同步逻辑必须在对应小节完成原理学习、代码实现、验证和审查，不提前整体实现。

- **当前状态：** 03.0 Setup、03.1 Presentation、03.2 Graphics Pipeline Basics、03.3.0 Dynamic Rendering、03.3.1 Command Buffers 与 03.3.2 Rendering and Presentation 已通过验收。
- **当前小节：** 03.3.3 Frames in Flight，尚未开始。
- **里程碑：** M1 First Triangle，2026-12-13 已完成。
- **工程入口：** `Sandbox/HelloTriangle/Main.cpp`。
- **当前约束：** 继续使用最小必要架构，不提前建立通用 RHI 或 Renderer Manager。

## 本章目录

| 教学单元 | 内容 | 当前进度 |
|---|---|---|
| [03.0 Setup](03-0-Setup.md) | Base Code、Instance、Validation Layers、Physical/Logical Device | 全部完成 |
| [03.1 Presentation](03-1-Presentation.md) | Surface、Swapchain、Image Views | 全部完成 |
| [03.2 Graphics Pipeline Basics](03-2-Graphics-Pipeline-Basics.md) | Shader、固定功能、Dynamic Rendering、Pipeline | 全部完成 |
| [03.3 Drawing](03-3-Drawing.md) | Command Buffer、提交与呈现、Frames in Flight | 03.3.0–03.3.2 已完成；M1 已完成；Frames in Flight 下一步 |
| [03.4 Swap Chain Recreation](03-4-Swap-Chain-Recreation.md) | Resize、资源重建及生命周期 | 待开始 |


## 当前课程位置

**已通过验收：**

- [03.0.0 Base Code](03-0-Setup.md#lesson-03-0-0)
- [03.0.1 Instance](03-0-Setup.md#lesson-03-0-1)
- [03.0.2 Validation Layers](03-0-Setup.md#lesson-03-0-2)
- [03.0.3 Physical Devices and Queue Families](03-0-Setup.md#lesson-03-0-3)
- [03.0.4 Logical Device and Queues](03-0-Setup.md#lesson-03-0-4)
- [03.1.0 Window Surface](03-1-Presentation.md#lesson-03-1-0)
- [03.1.1 Swap Chain](03-1-Presentation.md#lesson-03-1-1)
- [03.1.2 Image Views](03-1-Presentation.md#lesson-03-1-2)
- [03.2.0 Introduction](03-2-Graphics-Pipeline-Basics.md#lesson-03-2-0)
- [03.2.1 Shader Modules](03-2-Graphics-Pipeline-Basics.md#lesson-03-2-1)
- [03.2.2 Fixed Functions](03-2-Graphics-Pipeline-Basics.md#lesson-03-2-2)
- [03.2.3 Dynamic Rendering](03-2-Graphics-Pipeline-Basics.md#lesson-03-2-3)
- [03.2.4 Graphics Pipeline Creation](03-2-Graphics-Pipeline-Basics.md#lesson-03-2-4)
- [03.3.0 Dynamic Rendering](03-3-Drawing.md#lesson-03-3-0)
- [03.3.1 Command Buffers](03-3-Drawing.md#lesson-03-3-1)
- [03.3.2 Rendering and Presentation](03-3-Drawing.md#lesson-03-3-2)

**下一小节：**

- [03.3.3 Frames in Flight](03-3-Drawing.md#lesson-03-3-3)

**最近代码审查：**

- Rendering and Presentation 最终功能实现 Commit：
  `006e190f3aac81e7787e5d8c688c3f003f81ce53`
- 03.3.2 A、B、C、D 四个知识单元全部通过验收。
- Binary Semaphore 与 Fence 生命周期正确。
- Acquire 返回结果与同步处理正确。
- Synchronization2 Submit2 与执行依赖链正确。
- Render Finished Semaphore 按 Image Index 管理。
- Maintenance1 Presentation Fence 与 Pending 状态跟踪正确。
- 完整单帧 Acquire / Submit / Present 循环通过。
- 正常退出及可清理的异常退出路径已完成审查。
- Debug / Release 本地编译运行通过。
- 第一张彩色三角形视觉验收通过。
- 当前无未解决的 P0 / P1 / P2 代码问题。

## 当前工程状态

- GLFW Window 与事件循环已完成。
- Vulkan-Hpp RAII Context 与 Instance 已建立。
- Vulkan Validation Layers 与 Debug Messenger 已建立。
- Physical Device 枚举、能力查询和设备选择已完成。
- 当前选中 NVIDIA GeForce RTX 4080 Laptop GPU。
- Logical Device 已创建。
- Graphics/Present Queue 已创建并取得。
- Window Surface 已创建。
- Surface Presentation Support 检查已完成。
- Swapchain 创建与参数选择已完成。
- 当前 Swapchain 包含三张 Image。
- Image 句柄由 `std::vector<vk::Image>` 保存。
- ImageViews 由 `std::vector<vk::raii::ImageView>` 管理。
- ImageView 与 Swapchain Image 的映射关系明确。
- ImageViews 在 Swapchain 之前销毁。
- Swapchain 在 Surface 之前销毁。
- Surface 在 GLFW Window 之前销毁。
- 已建立 Slang Shader 源文件。
- 已实现 Vertex Shader 与 Fragment Shader。
- 已建立 CMake Shader 自动编译与增量构建流程。
- 已完成 SPIR-V 离线验证及反汇编。
- 已实现基于 EXE 所在目录的 Shader 资源定位。
- 已实现安全的 SPIR-V 二进制读取。
- 已创建 Vulkan-Hpp RAII Shader Module。
- 已配置两个 Shader Stage。
- Shader Module 局部 RAII 生命周期正确。
- Shader 文件缺失及损坏文件测试通过。
- Debug / Release 构建运行正常。
- 已完成当前三角形所需的固定功能状态配置。
- 已配置 Dynamic State、Vertex Input、Input Assembly。
- 已配置 Viewport、Scissor、Rasterization State。
- 已配置 Multisample State 与 Color Blend State。
- 当前采用单采样，不使用深度或模板附件。
- 已创建 Vulkan-Hpp RAII Pipeline Layout。
- 当前 Pipeline Layout 不包含 Descriptor Set Layout 或 Push Constant Range。
- Pipeline Layout 在 Logical Device 之前销毁。
- 已完成 Dynamic Rendering 配置。
- 已启用 Logical Device 的 dynamicRendering Feature。
- 已完成 Pipeline Rendering CreateInfo。
- 已通过 StructureChain 组装 Graphics Pipeline 创建参数。
- Pipeline 颜色附件格式与 Swapchain Format 一致。
- 当前不创建传统 RenderPass 与 Framebuffer 对象。
- 已创建完整 Vulkan-Hpp RAII Graphics Pipeline。
- Graphics Pipeline 由 mGraphicsPipeline 成员管理。
- Pipeline Layout 与 Graphics Pipeline 的资源生命周期明确。
- 临时 Shader Module 在 Pipeline 创建完成后自动释放。
- 当前无额外 Pipeline Cache 或 Pipeline Manager。
- 已完成实际 Dynamic Rendering 命令录制前置理论。
- 已理解 RenderingAttachmentInfo 与 RenderingInfo。
- 已理解 Load / Store Operations、Clear Value 与 Render Area。
- 已理解 Image Layout Transition 与同步的关系。
- 已保存实际 Graphics/Present Queue Family Index。
- 已创建 Vulkan-Hpp RAII Command Pool。
- 已分配一个 Primary Command Buffer。
- 已完成 Command Buffer 生命周期与重置实验。
- 已检查并启用 synchronization2 Feature。
- 已实现 transitionSwapChainImageLayout()。
- 已实现完整 recordCommandBuffer()。
- 已完成实际 Dynamic Rendering 命令录制。
- 已完成 Pipeline Binding、Dynamic Viewport、Scissor 与 Draw。
- 已完成渲染前后 Image Layout Transition 的命令录制。
- 已完成三张 Swapchain Images 的完整绘制命令录制测试。
- 已创建正式 Binary Semaphore 与 Fence 资源。
- 已实现基于 Graphics Fence 的单帧资源安全复用。
- 已实现 Swapchain Image Acquisition。
- 已实现核心 Synchronization2 Queue Submission。
- 已实现基于 presentKHR() 的图像呈现。
- 已完成 Acquire Wait 与渲染前 Image Barrier 的执行依赖链。
- Render Finished Signal 使用 AllCommands，覆盖完整绘制及最终布局转换。
- 已启用 VK_KHR_get_surface_capabilities2。
- 已启用 VK_KHR_surface_maintenance1。
- 已启用 VK_KHR_swapchain_maintenance1 与 swapchainMaintenance1 Feature。
- 当前采用 Single Frame in Flight 资源模型。
- 当前拥有一个 Primary Command Buffer。
- 当前拥有一个 Image Available Semaphore 与一个 In-Flight Fence。
- 按实际 Swapchain Image 数量分配 Render Finished Semaphore。
- 按实际 Swapchain Image 数量分配 Present Fence。
- 使用 mPresentFencePending 跟踪历史 Present Fence 的 Host 确认状态。
- 已实现 drawFrame() 与完整 mainLoop()。
- 已实现正常退出及可清理异常退出的资源完成同步。
- 已完成第一次实际 GPU 绘制与图像呈现。
- 第一张彩色三角形已实际显示。
- Debug / Release Clean Build 与正常运行通过。
- 提供的 Synchronization Validation 日志中未发现同步错误。
- 当前无未解决的 P0 / P1 / P2 代码问题。
- 尚未实现 Frames in Flight 与 Swapchain Recreation。

## 03.1 Presentation 阶段总结

**验收日期：2026-11-23。**

完成三个小节：

1. Window Surface
2. Swap Chain
3. Image Views

已建立从 GLFW Window 到 Vulkan Surface、Swapchain、Swapchain Images、ImageViews 的完整资源关系。

已明确：

- Instance 与 Surface 的关系。
- Device 与 Swapchain 的关系。
- Swapchain 与 Swapchain Images 的关系。
- Swapchain Images 与 ImageViews 的关系。
- 应用拥有对象与非拥有型 Vulkan 句柄的区别。
- RAII 生命周期与 Vulkan 对象依赖。
- CPU 资源清理与未来 GPU 同步的区别。

本阶段不要求实际渲染输出。

**阶段状态：03.1 Presentation 已全部完成。**

## 03.2 Graphics Pipeline Basics 阶段总结

**验收日期：2026-12-01。**

完成五个小节：

1. Introduction
2. Shader Modules
3. Fixed Functions
4. Dynamic Rendering
5. Conclusion / Graphics Pipeline Creation

已建立从 Slang Shader 源码、SPIR-V 自动编译、
Shader Module、固定功能状态、Pipeline Layout
到完整 Graphics Pipeline 的工程链路。

已明确：

- Shader 与固定功能阶段的职责。
- Shader Stage Interface 与资源访问接口的区别。
- Dynamic State 与 Dynamic Rendering 的区别。
- Pipeline Layout 与 Graphics Pipeline 的区别。
- Pipeline 创建参数与 Vulkan 资源对象的区别。
- CPU 端 RAII 生命周期与 GPU 执行同步的区别。
- Pipeline 创建、命令录制、提交、执行与呈现的区别。

截至 03.2 阶段验收时，已创建第一个完整 Graphics Pipeline，
实际绘制命令录制与提交留待 03.3 实现。

**阶段状态：03.2 Graphics Pipeline Basics 已全部完成。**

## 03.3.2 Rendering and Presentation 阶段总结

**验收日期：2026-12-13。**

完成四个知识单元：

1. Semaphore & Fence
2. Acquire Next Image
3. Queue Submission
4. Presentation & First Triangle

已建立从 CPU 命令录制、Swapchain Image Acquisition、
Synchronization2 Queue Submission、GPU 实际绘制
到 Presentation Engine 图像呈现的完整单帧渲染循环。

已明确：

- Semaphore 与 Fence 的信号状态及使用生命周期。
- Binary Semaphore 与 Timeline Semaphore 的区别。
- Acquire 返回成功与 Acquire 同步完成的区别。
- GPU 工作完成与 Swapchain Image 归还的区别。
- Pipeline Barrier、Semaphore 与 Fence 的职责边界。
- 同一 Queue 与同一 Queue Family 的区别。
- Synchronization2 Execution Dependency Chain。
- Graphics Completion 与 Presentation Completion 的区别。
- 按 Frame 与按 Swapchain Image 管理资源的区别。
- Render Finished Semaphore 的安全复用条件。
- Maintenance1 Presentation Fence 的资源释放语义。
- 正常退出、异常退出与 RAII 生命周期之间的关系。

当前采用 Single Frame in Flight 资源模型。

已通过 Debug / Release Clean Build、实际三角形显示、
Synchronization Validation 日志检查及 GitHub Code Review。

**功能实现 Commit：**

`006e190f3aac81e7787e5d8c688c3f003f81ce53`

**阶段状态：03.3.2 Rendering and Presentation 已全部完成。**

**里程碑状态：M1 First Triangle 已完成。**

下一小节为 03.3.3 Frames in Flight。

## 本章工程约定

- 继续以现有 `HelloTriangle` 为实践基础。
- 保持 Vulkan 对象所有权与生命周期明确。
- 优先使用 Vulkan-Hpp RAII。
- 每个小节只实现当前必要功能。
- 不提前添加复杂 Renderer、Manager、RHI 或 Render Graph。
- 只有出现实际复用需求时才讨论 Core 抽象。
- 遵循 Vulkan 1.4、Dynamic Rendering、Slang 的现代技术路线。
- 不将程序正常运行等同于 Vulkan 规范正确性。
- 测试中故意违反 Vulkan 规范的调用不得保留在正式代码中。
- 每个实践小节按约定完成本地构建验证和 GitHub Code Review。

详细任务与验收记录以对应教学单元文件为准。

全局里程碑状态以[学习地图](../VulkanLearningRoadmap.md#milestones)为准。

---

[上一章：02 Development Environment](02-Development-Environment.md) · [下一章：04 Vertex Buffers](04-Vertex-Buffers.md) · [返回学习地图](../VulkanLearningRoadmap.md)