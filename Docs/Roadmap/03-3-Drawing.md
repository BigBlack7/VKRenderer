# 03.3 — Drawing

> Phase 1 · [第 03 章目录](03-Drawing-a-Triangle.md) · [学习地图](../VulkanLearningRoadmap.md)

> 上一单元：[03.2 Graphics Pipeline Basics](03-2-Graphics-Pipeline-Basics.md) ｜ 下一单元：[03.4 Swap Chain Recreation](03-4-Swap-Chain-Recreation.md)

<a id="lesson-03-3-0"></a>

## 03.3.0 — Dynamic Rendering

- [x] Rendering Attachment
  - 理解实际渲染附件与 Pipeline 附件格式声明的区别
  - 理解 vk::RenderingAttachmentInfo
  - 理解 vk::RenderingInfo
  - 理解通过 Acquire 返回的 Image Index 选择实际 ImageView
  - 区分 Color Attachment Count 与 Swapchain Image Count
  - 理解单采样配置不需要 Resolve Attachment
- [x] Load / Store Op
  - 理解 Load、Clear、DontCare 的加载语义
  - 理解 Store、DontCare 的存储语义
  - 初步了解 Vulkan 1.4 的 LoadOp None
  - 理解附件内容保留与丢弃的区别
  - 理解 Load / Store Operations 对内存带宽的潜在影响
  - 理解未定义内容不能依赖实际运行结果
  - 当前 HelloTriangle 采用 Clear + Store
- [x] Clear Value
  - 理解 vk::ClearValue 联合体
  - 理解颜色与深度模板清除值
  - 理解浮点、整数颜色清除值的区别
  - 理解逻辑 RGBA 分量与实际图像格式的区别
  - 理解线性颜色与 sRGB 编码
  - 当前采用黑色背景与 Alpha 1.0
- [x] Image Layout
  - 区分 Image Format、Image Tiling、Image Usage、Image Layout
  - 理解常用 Image Layout 的用途
  - 理解 Undefined、ColorAttachmentOptimal、PresentSrcKHR
  - 理解 Image Layout Transition 的必要性
  - 理解 eUndefined 允许丢弃旧内容
  - 理解丢弃旧内容不代表可以忽略同步
  - 理解 imageLayout 成员不会自动执行布局转换
  - 初步理解 Image Memory Barrier 与 Synchronization2
- [x] Rendering Area
  - 理解 Render Area 的职责
  - 区分 Render Area、Viewport 与 Scissor
  - 理解 Load / Store Operations 与 Render Area 的关系
  - 理解 Scissor 不会限制 Attachment LoadOp Clear 的范围
  - 理解 Scissor 左闭右开的边界规则
  - 理解 beginRendering() / endRendering()
  - 区分 Command Buffer Recording 与 Rendering Instance
  - 理解没有 Draw 命令时仍可执行 Clear 和 Store
  - 区分命令录制、队列提交、GPU 执行与呈现

**实践：**

本小节为 Dynamic Rendering 理论与命令录制预习。

按照官方教程分析一次动态渲染实例的完整流程，
暂不修改工程源码。

实际 Command Pool、Command Buffer、Image Memory Barrier
及动态渲染命令将在 03.3.1 实现。

**预定渲染流程：**

1. Begin Command Buffer。
2. 将 Swapchain Image 转换至 ColorAttachmentOptimal。
3. 配置 RenderingAttachmentInfo。
4. 配置 RenderingInfo。
5. Begin Rendering。
6. Bind Graphics Pipeline。
7. Set Viewport / Scissor。
8. Draw。
9. End Rendering。
10. 将 Swapchain Image 转换至 PresentSrcKHR。
11. End Command Buffer。

上述流程仅完成命令录制，
后续仍需要正确的 Queue Submission 与同步操作。

**原理理解验收（2026-12-02）：**

四道原理题通过。

已理解：

1. 使用 Load + Store 在已有场景上叠加 UI。
2. 使用 Clear 会覆盖 Render Area 内已有内容。
3. StoreOp DontCare 不保证渲染结果得到保留。
4. Scissor 与附件清除操作相互独立。
5. Scissor 右边界与下边界不包含。
6. 使用 eUndefined 不代表可以忽略 Acquire 同步。
7. CPU 修改布局描述不会执行实际 Image Layout Transition。
8. Command Buffer Recording 与 GPU Execution 是不同阶段。
9. 无 Draw 命令的渲染实例仍可以执行 Clear 和 Store。

**下一阶段必要工程任务：**

- 检查 Physical Device 的 synchronization2 Feature 支持情况。
- 在 Logical Device Feature Chain 中启用 synchronization2。
- 使用 Vulkan 1.3 核心 Synchronization2 API。
- 创建 Command Pool 与 Command Buffer。
- 实现基于 ImageMemoryBarrier2 的图像布局转换。

**当前工程基线：**

最近完成代码审查的实现 Commit：

`847b2efed075e533bb962a074ac5a77d10c99bc4`

03.2 阶段归档 Commit：

`4d74be1c71fe11eaebc1f97ab2b4f6622dbfab8c`

本小节没有新增功能代码，
不要求独立编译运行或功能代码 Review。

**最终验收结论（2026-12-02）：**

- Dynamic Rendering 实际附件配置原理通过。
- Load / Store Operations 原理通过。
- Clear Value 原理通过。
- Image Layout 与布局转换原理通过。
- Render Area、Viewport、Scissor 理解通过。
- Command Buffer 与 Rendering Instance 理解通过。
- 理论作业通过。
- 无未解决的 P0 / P1 问题。

**小节状态：已完成。**

**下一小节：**

03.3.1 — Command Buffers

---

<a id="lesson-03-3-1"></a>

## 03.3.1 — Command Buffers

- [x] Command Pool
  - 理解 Command Buffer 的设计动机
  - 区分 VkBuffer 与 VkCommandBuffer
  - 理解 Command Pool 的资源管理职责
  - 理解 Command Pool Create Flags
  - 理解 Transient 与 ResetCommandBuffer
  - 理解命令池的 Host Synchronization 约束
  - 理解多线程独立 Command Pool 的设计动机
- [x] Queue Family 与 Command Pool
  - 区分 Queue Family Index 与 Queue Index
  - 理解 Command Pool 与 Queue Family 的关联
  - 理解同一 Queue Family 内的队列兼容性
  - 区分队列族所有权与队列间同步
  - 保存实际选择的 Graphics/Present Queue Family Index
- [x] Primary / Secondary Command Buffer
  - 理解 Primary 与 Secondary 的职责区别
  - 理解 Command Buffer Allocation
  - 理解 vk::raii::CommandBuffers 容器
  - 理解 std::move 与 RAII 所有权转移
  - 理解 Command Pool 与 Command Buffer 的析构顺序
- [x] Begin / Record / End
  - 理解 Initial、Recording、Executable、Pending、Invalid
  - 理解 Command Buffer 生命周期状态转换
  - 理解 CommandBufferBeginInfo
  - 理解 OneTimeSubmit、SimultaneousUse、RenderPassContinue
  - 区分命令录制与 GPU 实际执行
  - 理解临时录制参数与实际 Vulkan 资源的生命周期
- [x] Bind Pipeline
  - 理解 Pipeline 创建与 Pipeline 绑定的区别
  - 理解 Pipeline Bind Point
  - 理解 Command Buffer 内的 Pipeline State
  - 理解动态 Viewport 与 Scissor 的设置
- [x] Draw
  - 理解 Non-indexed Drawing
  - 理解 vertexCount、instanceCount、firstVertex、firstInstance
  - 初步理解 Instanced Rendering
  - 区分 Vulkan VertexIndex / InstanceIndex
    与 Slang SV_VertexID / SV_InstanceID
  - 理解当前 Shader 内部顶点数据的使用方式
  - 理解 Primitive Topology 与图元数量的关系
- [x] Reset / Reuse
  - 理解 Explicit Reset
  - 理解 Implicit Reset
  - 理解 Command Pool Reset
  - 区分 Reset 与 Free
  - 理解 Pending 状态下的资源使用限制
  - 理解 Reset 不会撤销此前已执行的 GPU 操作
- [x] Synchronization2
  - 理解 GPU 工作重叠执行
  - 理解 Submission Order 与实际执行依赖的区别
  - 理解 RAW、WAR、WAW、RAR
  - 理解 Execution Dependency
  - 理解 Memory Dependency
  - 理解 Availability 与 Visibility
  - 理解 Pipeline Stage Mask 与 Access Mask
  - 理解 Source / Destination Synchronization Scope
  - 理解 Pipeline Barrier 的实际同步语义
  - 区分 Barrier、Semaphore 与 Fence 的职责
  - 理解 ImageMemoryBarrier2 与 DependencyInfo
  - 理解 Image Subresource Range
  - 理解 Queue Family Ownership Transfer
  - 理解 Image Layout Transition
  - 检查并启用 synchronization2 Feature
- [x] 完整 Dynamic Rendering 命令录制
  - 实现 transitionSwapChainImageLayout()
  - 实现 recordCommandBuffer()
  - 录制渲染前 Image Layout Transition
  - 配置 RenderingAttachmentInfo
  - 配置 RenderingInfo
  - 录制 Begin / End Rendering
  - 录制 Graphics Pipeline Binding
  - 录制 Dynamic Viewport / Scissor
  - 录制 Draw
  - 录制渲染后 Image Layout Transition

**教学知识单元：**

- [x] A — Command Pool & Allocation
- [x] B — Command Buffer Lifecycle & Recording
- [x] C — Synchronization2 & Barrier
- [x] D — Dynamic Rendering & Draw

**实践：**

建立 VKRenderer 的命令资源管理与完整绘制命令录制能力。

继续使用 Vulkan-Hpp RAII 管理 Vulkan 对象，
采用核心 Synchronization2 API，
不提前引入 Command Manager、Resource State Tracker 或 Render Graph。

**已完成实现：**

在 `Sandbox/HelloTriangle/Main.cpp` 中：

- 新增 mGraphicsPresentFamilyIndex。
- 统一 Logical Device、Graphics Queue 与 Command Pool
  的队列族索引来源。
- 新增 vk::raii::CommandPool mCommandPool。
- 新增 vk::raii::CommandBuffer mCommandBuffer。
- 实现 createCommandPool()。
- 实现 createCommandBuffer()。
- 使用 eResetCommandBuffer 创建命令池。
- 分配一个 Primary Command Buffer。
- 使用移动赋值转移 Command Buffer 所有权。
- 检查并启用 synchronization2 Feature。
- 实现 transitionSwapChainImageLayout()。
- 使用 ImageMemoryBarrier2 与 DependencyInfo 录制同步命令。
- 实现完整 recordCommandBuffer()。
- 实现 Debug 专用 testDrawCommandRecording()。
- 完成全部 Swapchain Images 的命令录制测试。
- 测试结束后将 Command Buffer 恢复至 Initial State。

**当前命令资源配置：**

- Graphics/Present Queue Family Index：由实际设备选择结果决定。
- 当前设备 Queue Family Index：0。
- Command Pool Flags：ResetCommandBuffer。
- Command Buffer Level：Primary。
- Command Buffer Count：1。
- 当前使用单线程命令录制。
- 尚未实现 Frames in Flight。

**资源所有权与生命周期：**

- Command Pool 由 mCommandPool 成员管理。
- Command Buffer 由 mCommandBuffer 成员管理。
- Command Buffer 从 Command Pool 分配。
- 局部 CommandBuffers 容器通过移动赋值转移资源所有权。
- Command Buffer 在 Command Pool 之前释放。
- Command Pool 在 Logical Device 之前销毁。
- RAII 不会自动等待 GPU 工作完成。
- Pending 状态的 Command Buffer 不得随意重置、重新录制或释放。
- 当前尚未提交 GPU 命令，因此暂不新增 GPU 完成等待。

**Synchronization2 配置：**

- Physical Device Feature 查询包含 synchronization2。
- Logical Device Feature Chain 启用 synchronization2。
- 使用 Vulkan 核心 pipelineBarrier2()。
- 不额外启用 VK_KHR_synchronization2 扩展。
- 当前 Graphics 与 Present 使用同一个 Queue Family。
- 两个 Queue Family Index 均使用 VK_QUEUE_FAMILY_IGNORED。
- 当前不执行队列族所有权转移。

**当前 Image Layout Transition 配置：**

| 参数 | 渲染前 | 渲染后 |
|---|---|---|
| srcStageMask | ColorAttachmentOutput | ColorAttachmentOutput |
| srcAccessMask | None | ColorAttachmentWrite |
| dstStageMask | ColorAttachmentOutput | None |
| dstAccessMask | ColorAttachmentWrite | None |
| oldLayout | Undefined | ColorAttachmentOptimal |
| newLayout | ColorAttachmentOptimal | PresentSrcKHR |

- Barrier 作用于实际 Swapchain Image。
- Subresource Range 为 Color Aspect、Mip Level 0、Array Layer 0。
- 渲染前允许丢弃此前图像内容，但不能忽略 Acquire 同步。
- 渲染后目标 Stage 使用 Synchronization2 的 eNone。
- 后续需要正确的 Semaphore Wait / Signal 与 Presentation
  配合建立完整同步依赖。
- 两个 Barrier 均位于 Dynamic Rendering Instance 之外。

**完整命令录制流程：**

1. Command Buffer Begin。
2. Image Layout Transition：Undefined → ColorAttachmentOptimal。
3. 配置 RenderingAttachmentInfo。
4. 配置 RenderingInfo。
5. Begin Rendering。
6. Bind Graphics Pipeline。
7. Set Viewport。
8. Set Scissor。
9. Draw(3, 1, 0, 0)。
10. End Rendering。
11. Image Layout Transition：ColorAttachmentOptimal → PresentSrcKHR。
12. Command Buffer End。

**当前绘制配置：**

- Color Attachment Count：1。
- LoadOp：Clear。
- StoreOp：Store。
- Clear Color：(0.0, 0.0, 0.0, 1.0)。
- Render Area：完整 Swapchain Extent。
- Viewport：正高度，覆盖完整 Swapchain Extent。
- Scissor：覆盖完整 Swapchain Extent。
- Depth Range：[0.0, 1.0]。
- Primitive Topology：TriangleList。
- Cull Mode：Back。
- Front Face：Clockwise。
- Vertex Count：3。
- Instance Count：1。
- First Vertex：0。
- First Instance：0。
- 当前不使用 Vertex Buffer、Index Buffer、Descriptor Set。
- 顶点位置与颜色由 Slang Shader 内部数组提供。

**原理理解验收（2026-12-04）：**

A、B、C、D 四个知识单元的原理题及必要补充题全部通过。

已明确：

1. Command Pool 与 Command Buffer 的资源管理关系。
2. Queue Family 与 Queue 的区别。
3. Command Buffer 的五种生命周期状态。
4. 命令录制、提交、GPU 执行及完成同步的区别。
5. 显式重置、隐式重置与整池重置。
6. RAW、WAR、WAW、RAR 与相应依赖要求。
7. Execution Dependency 与 Memory Dependency 的区别。
8. Availability 与 Visibility 的规范语义。
9. Pipeline Stage、Access Mask 与 Image Layout 的区别。
10. 根据实际资源访问方式选择同步掩码。
11. Queue Family Ownership 与跨队列同步的区别。
12. Pipeline Barrier 在设备执行期间建立实际同步依赖。
13. Barrier、Semaphore 与 Fence 的职责区别。
14. Pipeline Binding 与 Dynamic Rendering 的关系。
15. Draw 参数、实例化及 Shader 内建编号的含义。
16. Viewport 变换、图元绕序与 Face Culling 的关系。
17. CPU 临时参数、Vulkan 资源所有权及 GPU 使用生命周期。

**本地编译与运行验证：**

- Command Pool 创建成功。
- Primary Command Buffer 分配成功。
- 首次命令录制实验通过。
- 显式重置与重新录制实验通过。
- 隐式重置与重新录制实验通过。
- 整池重置与重新录制实验通过。
- Synchronization2 Feature 启用成功。
- 最小 Memory Barrier 录制实验通过。
- ImageMemoryBarrier2 实际命令录制通过。
- 三张 Swapchain Images 的完整绘制命令录制通过。
- Debug 测试完成后 Command Buffer 恢复 Initial State。
- Debug / Release 增量构建成功。
- Debug / Release 正常运行退出码均为 0。
- 提供的日志中未发现新增 Validation Error。
- 本地编译运行由开发者完成，GitHub Review 为静态代码审查。
- 上述验证尚未涉及实际 GPU 命令提交与图像呈现。

**GitHub Code Review：**

最终实现 Commit：

`d6752f4192e2d2ad237b0e66fb02ace81f3f90b8`

审查结果：

- A、B、C、D 四个知识单元累计实现通过审查。
- Command Pool 与 Command Buffer 所有权正确。
- RAII 成员声明和析构顺序正确。
- Queue Family Index 使用一致。
- Synchronization2 Feature 配置正确。
- Image Memory Barrier 配置正确。
- Dynamic Rendering 附件配置正确。
- Pipeline Binding、Viewport、Scissor 与 Draw 命令正确。
- Debug 专用录制测试与状态恢复正确。
- 无未解决的 P0 / P1 / P2 问题。

**归档复审（2026-12-04）：**

归档 Commit：

`f9ff6cb693305e85e8321b08ac2ffa1bc3ec7186`

- readSpirv() 中 std::in_range 检查说明已修正。
- Fragment Shader 的插值颜色说明已修正。
- 本次源码修改仅涉及注释。
- 无未解决的 P0 / P1 / P2 / P3 问题。

上述注释问题不影响功能与本节验收。

**Core 候选：**

当前继续保持 HelloTriangleApplication 内的最小必要实现。

只有在出现多个 Command Buffer、多个 Sandbox、
多线程录制或实际资源管理复用需求之后，
再讨论 Command Pool、Command Buffer 或同步辅助模块的封装。

**最终验收结论（2026-12-04）：**

- Command Pool / Command Buffer 理论与实现通过。
- Command Buffer Lifecycle 与 Reset / Reuse 通过。
- Synchronization2 与 Image Layout Transition 原理通过。
- 完整 Dynamic Rendering 与 Draw 命令录制通过。
- Debug / Release 本地验证通过。
- GitHub Code Review 通过。
- 无未解决的 P0 / P1 问题。
- 尚未执行实际 GPU 绘制与呈现。

**小节状态：已完成。**

**下一小节：**

03.3.2 — Rendering and Presentation

---

<a id="lesson-03-3-2"></a>

## 03.3.2 — Rendering and Presentation

- [ ] Acquire Swapchain Image
- [ ] Record Command Buffer
- [ ] Queue Submit
- [ ] Present
- [ ] Binary Semaphore
- [ ] Fence
- [ ] CPU / GPU / Presentation Engine 同步关系
- [ ] Image Layout Transition
- [ ] 第一张 Triangle

**Milestone：First Triangle**

---

<a id="lesson-03-3-3"></a>

## 03.3.3 — Frames in Flight

- [ ] 为什么需要 Frames in Flight
- [ ] Frame Index
- [ ] Swapchain Image Index
- [ ] Per-frame Command Buffer
- [ ] Per-frame Synchronization
- [ ] CPU / GPU overlap
- [ ] Resource lifetime across frames

---

[返回第 03 章](03-Drawing-a-Triangle.md) · [返回学习地图](../VulkanLearningRoadmap.md)
