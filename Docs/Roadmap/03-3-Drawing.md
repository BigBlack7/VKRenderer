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

- [ ] Command Pool
- [ ] Queue Family 与 Command Pool
- [ ] Primary / Secondary Command Buffer
- [ ] Begin / Record / End
- [ ] Bind Pipeline
- [ ] Draw
- [ ] Reset / Reuse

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
