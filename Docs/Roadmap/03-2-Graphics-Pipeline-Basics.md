# 03.2 — Graphics Pipeline Basics

> Phase 1 · [第 03 章目录](03-Drawing-a-Triangle.md) · [学习地图](../VulkanLearningRoadmap.md)

> 上一单元：[03.1 Presentation](03-1-Presentation.md) ｜ 下一单元：[03.3 Drawing](03-3-Drawing.md)

<a id="lesson-03-2-0"></a>

## 03.2.0 — Introduction

- [x] Graphics Pipeline 全流程
  - 理解 Input Assembly
  - 理解 Vertex Shader
  - 理解 Tessellation / Geometry 等可选阶段
  - 理解 Rasterization
  - 理解 Fragment Shader
  - 理解 Fragment Operations 与 Color Blending
  - 理解渲染结果写入 Render Target 的过程
- [x] Programmable Stage
  - 理解 Shader 的职责
  - 区分 Vertex Shader 与 Fragment Shader
  - 理解可编程阶段的并行处理模型
- [x] Fixed Function Stage
  - 理解固定功能阶段的处理逻辑
  - 理解固定功能不代表状态不可配置
  - 区分固定功能状态与 Shader 程序
- [x] Pipeline State Object
  - 理解 Graphics Pipeline 的状态组织方式
  - 区分 Pipeline、Pipeline Layout 与 Command Buffer
  - 理解 Pipeline 创建不等于 GPU 执行绘制
  - 理解 Static State 与 Dynamic State
- [x] Vulkan 为什么倾向预先创建 Pipeline
  - 理解状态配置前移的设计动机
  - 理解驱动提前进行 Shader 编译及相关优化
  - 理解 Dynamic State 对管线灵活性的补充

**工程准备：**

- 在 `HelloTriangleApplication` 中新增 `createGraphicsPipeline()`。
- 当前仅定义空函数，尚未实际创建 Graphics Pipeline。
- 下一小节将该函数接入 `initVulkan()`。
- 不提前创建 Pipeline Layout、Shader Module 或其他 Pipeline 资源。
- 不新增 Pipeline Manager 或其他 Core 抽象。

**原理理解验收（2026-11-24）：**

四道原理题全部通过。

已理解：

1. Graphics Pipeline 与 Swapchain ImageView 的职责区别。
2. Graphics Pipeline 各主要阶段的输入、处理与输出。
3. Programmable Stage 与 Fixed-Function Stage 的区别。
4. Fragment Shader 输出不一定直接成为最终图像颜色。
5. Pipeline State Object 的设计动机。
6. Static State 与 Dynamic State 的区别。
7. 创建 Pipeline、录制命令、Queue Submission 与 GPU 执行是不同阶段。
8. GPU 渲染结果通常直接写入图像资源，不需要将像素读回 CPU。
9. Presentation Engine 负责后续图像呈现。
10. Dynamic Rendering 与 Graphics Pipeline 的基本关系。

**GitHub Code Review：**

工程准备 Commit：

`bddfce32789255b37bedad6d5f7ce3666df41e31`

审查结果：

- 已定义 `createGraphicsPipeline()`。
- 尚未在 `initVulkan()` 中调用该函数。
- 下一小节接入初始化流程即可。
- 无未解决的 P0 / P1 问题。
- 当前为理论章节，不强制进行独立编译运行验证。

**最终验收结论（2026-11-24）：**

- Graphics Pipeline 原理理解通过。
- Programmable / Fixed-Function Stage 理解通过。
- Pipeline State 与 Dynamic State 理解通过。
- CPU / GPU 协作流程理解通过。
- 工程准备代码静态审查通过。

**小节状态：已完成。**

**下一小节：**

03.2.1 — Shader Modules

---

<a id="lesson-03-2-1"></a>

## 03.2.1 — Shader Modules

- [x] Vertex Shader
  - 理解顶点着色器的职责与执行模型
  - 理解 Model Space、World Space、View Space、Clip Space、NDC 和 Framebuffer Space
  - 理解齐次坐标与 Perspective Division
  - 理解图元裁剪发生在透视除法之前
  - 理解 Vulkan 默认裁剪范围与 Viewport 坐标变换
  - 理解正高度与负高度 Viewport 的区别
  - 使用 SV_VertexID 获取顶点索引
  - 使用 SV_Position 输出裁剪空间位置
  - 当前直接在 Shader 中定义三角形顶点
- [x] Fragment Shader
  - 理解 Fragment 与 Pixel 的区别
  - 使用 SV_Target 输出颜色
  - 理解顶点颜色向片元着色器传递的过程
  - 理解 Linear Interpolation
  - 理解 Barycentric Coordinates
  - 理解 Perspective-Correct Interpolation
  - 区分 Interpolation 与 Color Blending
- [x] Slang 基础
  - 理解 float2、float3、float4 等向量类型
  - 理解 Swizzle
  - 理解 Shader 内部数据与外部资源的区别
  - 理解 Shader 程序与 Mesh 数据解耦的意义
  - 使用共享结构体描述 Shader Interface
- [x] Entry Point
  - 使用 vertMain 作为 Vertex Shader 入口
  - 使用 fragMain 作为 Fragment Shader 入口
  - 理解 -fvk-use-entrypoint-name 的作用
  - 理解一个 SPIR-V Module 可以包含多个 Entry Points
- [x] Shader Stage
  - 理解 Programmable Stage
  - 使用 vk::PipelineShaderStageCreateInfo
  - 理解 stage、module、pName 的关系
  - 使用同一个 Shader Module 配置 Vertex 和 Fragment Stage
  - 理解 Entry Point 执行模型必须与 Shader Stage 匹配
- [x] SPIR-V
  - 理解 SPIR-V 是标准化的二进制中间表示
  - 区分 SPIR-V 版本与 Vulkan API 版本
  - 理解 32-bit Word 与 SPIR-V Header
  - 理解 Magic Number、Version、Generator、Bound 和 Schema
  - 理解 SPIR-V 与 GPU 原生机器指令的区别
  - 使用 spirv-dis 反汇编
  - 使用 spirv-val 验证 Vulkan 1.4 目标环境
  - 检查 OpEntryPoint、OpCapability、OpDecorate 和 Location
  - 理解 DrawParameters 与 shaderDrawParameters Feature 的关系
- [x] Shader Module
  - 使用 GetModuleFileNameW() 获取当前 EXE 路径
  - 区分 EXE 所在目录与进程当前工作目录
  - 使用 std::filesystem::path 拼接资源路径
  - 使用二进制模式读取 SPIR-V 文件
  - 使用 std::vector<uint32_t> 保存 SPIR-V Words
  - 检查文件大小、整数转换范围、读取状态与 Magic Number
  - 使用 vk::ShaderModuleCreateInfo
  - 使用 vk::raii::ShaderModule
  - 理解 Shader Module 与 Graphics Pipeline 的生命周期区别
- [x] CPU / Shader Interface
  - 理解 CPU 负责准备资源与录制命令
  - 理解 GPU 根据绘制命令执行 Shader
  - 理解系统值语义与普通 Shader 属性
  - 理解 Shader Stage 之间的 Location 匹配
  - 理解 Shader Module 创建不等于实际 GPU 执行
- [x] CMake 自动执行 slangc
  - 使用 find_program() 查找 slangc.exe
  - 使用 add_custom_command() 定义 SPIR-V 生成规则
  - 使用 OUTPUT 与 DEPENDS 建立文件级依赖
  - 使用 add_custom_target() 定义 Shader 构建目标
  - 使用 add_dependencies() 建立 Target 级依赖
  - 实现 Shader 增量编译
  - 实现生成产物缺失时自动重新编译
- [x] SPIR-V 输出到 Build 目录
  - 理解 CMake 单配置与多配置生成器的区别
  - 使用 $<CONFIG> 区分 Debug / Release
  - 将 SPIR-V 输出到对应 EXE 旁边的 shaders 目录
  - 不将生成的 SPIR-V 文件提交 Git

**实践：**

完成第一个正式 Slang Shader，建立 CMake 自动编译、
SPIR-V 验证、Shader 文件读取与 Vulkan Shader Module 创建流程。

本小节划分为四个知识单元：

- 03.2.1-A — Vertex Shader
- 03.2.1-B — Fragment Shader
- 03.2.1-C — SPIR-V & CMake
- 03.2.1-D — Shader Module & RAII

四个知识单元均已通过验收。

**已完成实现：**

- 新增 `Slang/HelloTriangle.slang`。
- 定义三个顶点的位置及 RGB 颜色。
- 实现 `vertMain()` 和 `fragMain()`。
- 使用 Slang 编译包含两个 Entry Points 的 SPIR-V 模块。
- 在 `Sandbox/CMakeLists.txt` 中建立 Shader 自动编译流程。
- 新增 `HelloTriangleShaders` 构建目标。
- 将 Shader 构建目标纳入 HelloTriangle 的构建依赖。
- 分别生成 Debug 和 Release 的 SPIR-V 文件。
- 新增 `getExecutableDirectory()`。
- 新增 `readSpirv()`。
- 新增 `createShaderModule()`。
- 将 `createGraphicsPipeline()` 接入 `initVulkan()`。
- 创建局部 `vk::raii::ShaderModule`。
- 配置 Vertex 和 Fragment Shader Stage CreateInfo。
- 使用 `std::array` 保存两个 Shader Stage 配置。
- 暂未实际创建 Graphics Pipeline 或 Pipeline Layout。

**Shader 编译环境：**

- Slang Compiler：2026.13.1-1-g84792eb15
- SPIRV-Tools：v2026.3
- SPIR-V Profile：spirv_1_4
- Vulkan Validation Target：vulkan1.4
- CMake：项目最低要求 3.30
- 构建生成器：Visual Studio / MSBuild 多配置生成器

**SPIR-V 编译与反汇编结果：**

- Vertex Entry Point：vertMain
- Fragment Entry Point：fragMain
- 单入口测试产物：776 字节
- 双入口正式产物：1472 字节
- 正式产物 Word Count：368
- Debug / Release SPIR-V 均通过 spirv-val 验证。
- spirv-dis 反汇编成功。
- Vertex Color Output 与 Fragment Color Input 均使用 Location 0。
- Vertex Shader 输出使用 BuiltIn Position。
- SPIR-V 声明 Shader 与 DrawParameters Capability。
- Fragment Shader 使用 OriginUpperLeft Execution Mode。
- 已理解 SV_VertexID 与 VertexIndex、BaseVertex 的关系。
- 已确认当前 Logical Device 启用了 shaderDrawParameters。

**CMake 增量构建验证（2026-11-26）：**

- CMake Configure / Generate 成功。
- Debug Clean Build 成功。
- Release Clean Build 成功。
- 两套配置分别生成 HelloTriangle.spv。
- 未修改 Shader 时，重复构建不重新执行 slangc。
- Shader 源码更新后，自动重新执行 slangc。
- 删除 SPIR-V 后，构建系统能够恢复生成文件。
- 已解决 PowerShell 中未初始化 spirv-val 路径的问题。
- 已理解 `$?` 与 `$LASTEXITCODE` 的区别。

**资源所有权与生命周期：**

- SPIR-V 文件属于磁盘资源。
- `std::vector<uint32_t>` 保存 CPU 端 Shader 二进制数据。
- SPIR-V CPU 数据需要在 Shader Module 创建调用期间保持有效。
- Shader Module 由 Logical Device 创建。
- Shader Module 使用 Vulkan-Hpp RAII 管理。
- Shader Stage CreateInfo 不拥有 Shader Module。
- 当前 Shader Module 为 createGraphicsPipeline() 内部局部变量。
- 后续实际 Pipeline 创建必须在局部 Shader Module 仍然有效时完成。
- 普通同步 Graphics Pipeline 创建完成后，可以销毁 Shader Module。
- Graphics Pipeline 在销毁前必须确保引用它的已提交 GPU 命令完成。
- 当前不提前引入 ShaderManager、PipelineManager 或通用 ResourceManager。

**GitHub Code Review：**

Shader 与 CMake 初步实现 Commit：

`d779dd6e600edd9d9a8b5b96d1d09bb5556eec66`

Shader Module 实现 Commit：

`2f3b71d3f00e903b340e8dc9d599e0e5b50e36a8`

修复与最终审查 Commit：

`777fb2de56d01e55097a74605e88ed479798e4a7`

审查发现及修复：

- P0：readSpirv() 在验证文件大小前分配 Vector。
- P0：未检查文件大小是否为 4 的整数倍，存在缓冲区越界写入风险。
- P0：未检查最小 Header 长度，空文件可能导致 front() 非法访问。
- 上述问题属于同一个文件读取安全性阻断问题。
- 修复后先检查 tellg()、文件长度、Word 完整性及整数转换范围，再分配 Vector。
- 保留完整读取状态与 Magic Number 检查。
- SPIR-V Version 与 Bound 注释已修正。
- 最终复审确认 P0 已关闭。
- 未发现新增 P0 / P1 问题。

**文件读取与异常验证（2026-11-28）：**

- 从仓库根目录启动 HelloTriangle 成功。
- 从 TEMP 目录启动 HelloTriangle 成功，退出码为 0。
- Shader 文件缺失时正确报错，退出码为 1。
- 0 字节文件：SPIR-V file is too small，退出码为 1。
- 16 字节文件：SPIR-V file is too small，退出码为 1。
- 21 字节文件：SPIR-V file size is not a multiple of 4，退出码为 1。
- 20 字节全零文件：Invalid SPIR-V magic number，退出码为 1。
- 四项损坏文件边界测试全部通过。
- 恢复正式 SPIR-V 后，Debug 运行成功。
- 修复后 Debug / Release Clean Build 成功。
- Debug / Release 正常运行退出码均为 0。
- 提供的日志中未发现新增 Validation Error。
- 文件大小与 Magic Number 检查不能替代完整 SPIR-V 验证。
- 本地编译运行由开发者完成，GitHub Review 为静态代码审查。

**原理理解验收：**

A、B、C、D 四个知识单元的原理题及必要补充题完成验收。

重点理解：

1. Clip Space、NDC 与 Framebuffer 坐标的关系。
2. 齐次坐标、裁剪与透视除法。
3. Vertex Shader 与 Fragment Shader 的职责。
4. Shader Stage Interface 与 Location 匹配。
5. 重心坐标与透视正确插值。
6. SPIR-V 与 GPU 机器指令的区别。
7. CMake 文件级依赖与 Target 级依赖。
8. 增量构建与多配置构建。
9. 二进制文件读取的安全前置条件。
10. Shader Module、Shader Stage 与 Graphics Pipeline 的区别。
11. RAII 对象生命周期与 GPU 执行同步的区别。

**最终验收结论（2026-11-28）：**

- Vertex Shader 理论与实现通过。
- Fragment Shader 理论与实现通过。
- SPIR-V 编译、验证与反汇编通过。
- CMake 自动编译与增量构建通过。
- Shader 资源路径验证通过。
- SPIR-V 文件读取及边界测试通过。
- Shader Module 创建通过。
- Shader Stage 配置静态审查通过。
- RAII 生命周期与异常安全审查通过。
- Debug / Release 本地验证通过。
- GitHub Code Review 通过。
- 无未解决 P0 / P1 问题。

**小节状态：已完成。**

**下一小节：**

03.2.2 — Fixed Functions

---

<a id="lesson-03-2-2"></a>

## 03.2.2 — Fixed Functions

- [x] Vertex Input State
  - 理解 Vertex Binding Description
  - 理解 Vertex Attribute Description
  - 区分 Binding 与 Location
  - 理解 Size、Stride、Offset 与 Input Rate
  - 理解 sizeof() 与 offsetof() 的使用
  - 理解 C++ 结构体 Padding 对顶点数据布局的影响
  - 理解当前 Shader 不需要外部 Vertex Buffer 的原因
  - 正确配置空 Vertex Input State
- [x] Input Assembly
  - 理解 Primitive Topology
  - 理解 Point List、Line List、Line Strip
  - 理解 Triangle List 与 Triangle Strip
  - 理解非索引绘制与索引绘制的基本区别
  - 理解 Primitive Restart 的作用
  - 当前采用 Triangle List 并关闭 Primitive Restart
- [x] Viewport
  - 理解 NDC 到 Framebuffer 的坐标映射
  - 理解 Viewport Offset、Width、Height
  - 理解 minDepth 与 maxDepth
  - 理解正高度与负高度 Viewport 的区别
  - 理解 Viewport 高度符号与顶点绕序的关系
  - 区分窗口逻辑尺寸与 Swapchain Image 尺寸
- [x] Scissor
  - 理解 Scissor Test 的作用
  - 理解 offset 与 extent
  - 理解左闭右开的矩形边界
  - 区分 Viewport、Scissor 与 Attachment Clear
  - 理解禁止写入不等于清除已有颜色
- [x] Rasterizer
  - 理解 Rasterization 与 Sample Coverage
  - 理解 Polygon Mode 与 Primitive Topology 的区别
  - 理解 Fill、Line、Point 模式
  - 理解 Front Face 与 Vertex Winding Order
  - 理解 Back-Face Culling
  - 理解 Depth Clamp
  - 理解 Rasterizer Discard
  - 理解 Depth Bias 与 Line Width
  - 理解 fillModeNonSolid、depthClamp、wideLines 等 Feature 约束
- [x] Multisampling State
  - 理解 Aliasing 与 Anti-Aliasing
  - 理解 MSAA 与 SSAA 的区别
  - 区分 Sample Coverage 与 Sample Shading
  - 理解多采样颜色附件与 Resolve
  - 理解设备采样数量限制与附件兼容性
  - 当前采用单采样并关闭 Sample Shading
- [x] Depth / Stencil State
  - 理解 Depth Buffer 与 Depth Attachment
  - 区分 Depth Test 与 Depth Write
  - 理解 Depth Compare Operation
  - 理解 Early Fragment Tests 的基本概念
  - 理解 Stencil Buffer 与 Stencil Test
  - 区分 Stencil 与 Scissor
  - 理解 Stencil Compare、Mask 与更新操作
  - 当前没有深度或模板附件，暂不创建对应状态
- [x] Color Blend State
  - 区分 Source Color 与 Destination Color
  - 理解 Blend Factor 与 Blend Operation
  - 理解 RGB 与 Alpha 独立混合
  - 理解 Alpha Blending 公式
  - 理解 Color Write Mask
  - 理解未启用写入的通道保留已有值
  - 理解 Logic Operation
  - 区分 Color Attachment Count 与 Swapchain Image Count
  - 理解 sRGB 颜色编码与线性空间混合
- [x] Dynamic State
  - 区分 Static State 与 Dynamic State
  - 理解动态状态与 Command Buffer 的关系
  - 区分动态状态的具体值与状态数量
  - 区分 eViewport 与 eViewportWithCount
  - 区分 eScissor 与 eScissorWithCount
  - 理解 Dynamic State 不会修改已经创建的 Pipeline 对象
  - 当前将 Viewport 和 Scissor 声明为动态状态
- [x] Pipeline Layout
  - 理解 Shader 程序与运行时数据解耦
  - 区分 Descriptor、Descriptor Set、Descriptor Set Layout
  - 理解 Descriptor Type 与 Shader Stage 访问约束
  - 区分 Set、Binding、Location 等接口编号
  - 理解 Uniform Buffer 的基本用途
  - 理解 Push Constants 的作用与容量限制
  - 理解 Pipeline Layout 的资源接口描述职责
  - 初步理解 Pipeline Layout Compatibility
  - 区分 Pipeline Layout 与 Graphics Pipeline
  - 使用 Vulkan-Hpp RAII 创建空 Pipeline Layout
  - 理解 Pipeline Layout 与 Logical Device 的生命周期关系

**实践：**

完成第一个 Graphics Pipeline 所需的固定功能状态配置，
并创建有效的空 Pipeline Layout。

本小节划分为四个知识单元：

- 03.2.2-A — Dynamic State & Vertex Input
- 03.2.2-B — Viewport & Rasterization
- 03.2.2-C — Fragment Operations
- 03.2.2-D — Pipeline Layout

四个知识单元均已通过验收。

**已完成实现：**

在 `Sandbox/HelloTriangle/Main.cpp` 的
`createGraphicsPipeline()` 中完成：

- `vk::PipelineDynamicStateCreateInfo`
- `vk::PipelineVertexInputStateCreateInfo`
- `vk::PipelineInputAssemblyStateCreateInfo`
- `vk::PipelineViewportStateCreateInfo`
- `vk::PipelineRasterizationStateCreateInfo`
- `vk::PipelineMultisampleStateCreateInfo`
- `vk::PipelineColorBlendAttachmentState`
- `vk::PipelineColorBlendStateCreateInfo`
- `vk::PipelineLayoutCreateInfo`
- `vk::raii::PipelineLayout`

当前不创建 `vk::PipelineDepthStencilStateCreateInfo`，
因为尚未引入深度或模板附件。

**当前管线状态配置：**

| 状态 | 配置 |
|---|---|
| Shader Stages | Vertex / Fragment |
| Dynamic State | Viewport / Scissor |
| Vertex Binding Count | 0 |
| Vertex Attribute Count | 0 |
| Primitive Topology | TriangleList |
| Primitive Restart | Disabled |
| Viewport Count | 1 |
| Scissor Count | 1 |
| Polygon Mode | Fill |
| Cull Mode | Back |
| Front Face | Clockwise |
| Depth Clamp | Disabled |
| Rasterizer Discard | Disabled |
| Depth Bias | Disabled |
| Line Width | 1.0f |
| Rasterization Samples | 1 |
| Sample Shading | Disabled |
| Depth / Stencil State | 暂不创建 |
| Color Blending | Disabled |
| Color Write Mask | RGBA |
| Color Attachment Count | 1 |
| Logic Operation | Disabled |
| Descriptor Set Layout Count | 0 |
| Push Constant Range Count | 0 |

**资源所有权与生命周期：**

- Shader Module 继续作为局部 RAII 对象管理。
- 固定功能 CreateInfo 保存在 createGraphicsPipeline() 局部作用域。
- CreateInfo 引用的数组及其他结构体在创建 Pipeline 时必须保持有效。
- 使用 std::array 保存固定数量的 Shader Stages 和 Dynamic States。
- 新增成员变量 `mPipelineLayout`。
- Pipeline Layout 由 Logical Device 创建。
- Pipeline Layout 由 Vulkan-Hpp RAII 管理。
- mPipelineLayout 声明在 mDevice 之后。
- Application 析构时，Pipeline Layout 先于 Logical Device 销毁。
- 不额外引入 Pipeline Manager、Descriptor Manager 或通用 RHI。
- 当前没有 GPU 绘制提交，暂不新增 GPU 完成同步逻辑。

**原理理解验收：**

四个知识单元的原理题及必要补充题均已通过。

重点纠正并理解：

1. Vertex Attribute Size 与 Offset 的区别。
2. Stride 与 Offset 如何共同确定顶点属性地址。
3. Scissor 矩形边界的左闭右开规则。
4. Scissor 不会主动清除矩形外的颜色。
5. Viewport 方向反转对顶点绕序的影响。
6. Front Face 是应用显式配置的状态。
7. MSAA 覆盖采样、Shader Invocation 与 Resolve 的区别。
8. Depth Test 与 Depth Write 的区别。
9. Color Blending 与 Color Write Mask 的区别。
10. Swapchain Image Count 与 Color Attachment Count 的区别。
11. Descriptor Set Layout 与 Descriptor Set 的区别。
12. Pipeline Layout 与 Graphics Pipeline 的区别。
13. Vulkan RAII 资源所有权与 GPU 执行同步的区别。

**本地编译与运行验证（2026-11-29 至 2026-11-30）：**

- 四个知识单元的 Debug / Release 构建均成功。
- Debug / Release 正常运行退出码均为 0。
- 所有固定功能状态的 Debug 日志与预期一致。
- 空 Pipeline Layout 创建成功。
- Descriptor Set Layout Count 为 0。
- Push Constant Range Count 为 0。
- 已有 Instance、Device、Swapchain 和 ImageView 初始化正常。
- Shader 增量编译机制保持正常。
- 提供的日志中未发现新增 Validation Error。
- 本地构建与运行由开发者完成。
- GitHub Review 为静态代码审查。
- 当前尚未创建完整 Graphics Pipeline。
- 尚未验证固定功能状态在实际 GPU 绘制中的行为。

**GitHub Code Review：**

最终实现 Commit：

`e119a85779257fef46c24181d7dbe1d417530c16`

审查结果：

- A / B / C / D 四个知识单元实现正确。
- Pipeline Layout 创建参数正确。
- mPipelineLayout 成员声明与 RAII 析构顺序正确。
- CreateInfo 及其引用的数据生命周期正确。
- 上一小节文档锚点错误已修复。
- 已使用标准 C++ CTAD，移除 MSVC 特有的整数后缀。
- Front Face 绕序注释已修正。
- OpenGL / Vulkan 坐标系比较注释仍需完善，属于非阻断性问题。
- 无未解决的 P0 / P1 问题。

**最终验收结论（2026-11-30）：**

- Dynamic State 理论与实现通过。
- Vertex Input 与 Input Assembly 理论与实现通过。
- Viewport、Scissor、Rasterization 理论与实现通过。
- Multisampling、Depth / Stencil 理论通过。
- Color Blending 与 Color Write Mask 理论与实现通过。
- Pipeline Layout 理论与创建验证通过。
- RAII 生命周期审查通过。
- Debug / Release 本地验证通过。
- GitHub Code Review 通过。
- 无未解决的 P0 / P1 问题。

**小节状态：已完成。**

**下一小节：**

03.2.3 — Dynamic Rendering

---

<a id="lesson-03-2-3"></a>

## 03.2.3 — Dynamic Rendering

- [x] 传统 RenderPass / Framebuffer 模型
  - 理解 Image、ImageView、Attachment 与 Render Target 的区别
  - 理解传统 RenderPass 的职责
  - 理解 Attachment Description
  - 理解 Subpass 与 Subpass Dependency 的基本概念
  - 理解传统 Framebuffer 与实际 ImageView 的关联
  - 理解 VkFramebuffer 对象与 Framebuffer 坐标概念的区别
- [x] Dynamic Rendering 的意义
  - 理解 Vulkan 1.3 核心 Dynamic Rendering
  - 理解附件格式与实际附件实例的分离
  - 理解不再需要传统 RenderPass 和 Framebuffer 对象的原因
  - 区分 Dynamic Rendering 与 Dynamic State
  - 理解不同 Swapchain Image 可以复用同一个 Graphics Pipeline
  - 理解附件格式变化对 Pipeline 兼容性的影响
  - 理解 Dynamic Rendering 不会自动完成图像布局转换与同步
- [x] Pipeline Rendering Info
  - 理解 vk::PipelineRenderingCreateInfo
  - 理解 viewMask 与 Multiview 的基本关系
  - 理解 colorAttachmentCount
  - 理解 pColorAttachmentFormats
  - 理解 depthAttachmentFormat 与 stencilAttachmentFormat
  - 使用 vk::StructureChain 连接 GraphicsPipelineCreateInfo 与 PipelineRenderingCreateInfo
  - 理解 pNext 扩展链及其生命周期
  - 完成 Graphics Pipeline 创建参数的整体组装
- [x] Attachment Format
  - 使用实际选择的 Swapchain Format
  - 区分 vk::Format 与 vk::ColorSpaceKHR
  - 保持 Swapchain、ImageView 与 Pipeline 声明的颜色附件格式一致
  - 区分 Color Attachment Count 与 Swapchain Image Count
  - 理解 vk::Format::eUndefined 与 vk::ImageLayout::eUndefined 的区别
  - 理解附件格式、采样数量与 Pipeline 兼容性
- [x] `beginRendering` / `endRendering`
  - 理解 vk::RenderingAttachmentInfo 的职责
  - 理解 vk::RenderingInfo 的职责
  - 理解 Render Area
  - 理解 Attachment Load Operation 与 Store Operation
  - 理解实际 ImageView 在命令录制时指定
  - 理解 imageLayout 成员不会自动执行布局转换
  - 区分 Command Buffer Recording、Queue Submission 与 GPU Execution
  - 实际渲染命令录制留到 03.3 Drawing 章节

**实践：**

采用 Vulkan 1.4 Dynamic Rendering 技术路线，
完成第一个 Graphics Pipeline 的创建参数组装。

**已完成实现：**

在 `Sandbox/HelloTriangle/Main.cpp` 的
`createGraphicsPipeline()` 中：

- 新增 `vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo>`。
- 将两个 Shader Stage 纳入 Graphics Pipeline CreateInfo。
- 将此前完成的固定功能状态纳入 Graphics Pipeline CreateInfo。
- 使用有效的 mPipelineLayout 句柄。
- 将 renderPass 设置为 nullptr。
- 将 pDepthStencilState 设置为 nullptr。
- 使用实际 Swapchain Format 作为颜色附件格式。
- 使用 StructureChain 自动建立 pNext 扩展链。
- 输出 Dynamic Rendering 配置及扩展链检查日志。
- 暂未调用 Graphics Pipeline 创建 API。

**当前 Dynamic Rendering 配置：**

| 成员 | 配置 |
|---|---|
| renderPass | nullptr |
| viewMask | 0 |
| colorAttachmentCount | 1 |
| pColorAttachmentFormats | &mSwapChainSurfaceFormat.format |
| Color Attachment Format | B8G8R8A8Srgb |
| Depth Attachment Format | Undefined |
| Stencil Attachment Format | Undefined |
| Rasterization Samples | 1 |
| Pipeline Layout | 有效的空 Pipeline Layout |

**设备 Feature：**

- Physical Device 已检查 dynamicRendering 支持情况。
- Logical Device 已通过 PhysicalDeviceVulkan13Features 启用 dynamicRendering。
- 当前使用 Vulkan 核心 Dynamic Rendering API。
- 无需额外启用 VK_KHR_dynamic_rendering 扩展。

**资源所有权与生命周期：**

- StructureChain 保存于 createGraphicsPipeline() 局部作用域。
- StructureChain 管理内部结构体之间的 pNext 链接。
- StructureChain 不拥有外部数组、Shader Module 或 Pipeline Layout。
- 所有被引用的局部状态结构体在 Pipeline 创建调用期间必须保持有效。
- 颜色附件格式引用 mSwapChainSurfaceFormat.format。
- Shader Module 继续由局部 RAII 对象管理。
- Pipeline Layout 继续由 mPipelineLayout 成员管理。
- 当前不创建传统 RenderPass 或 Framebuffer 对象。
- 不提前引入 RenderPass Manager 或 Render Graph。

**原理理解验收（2026-12-01）：**

四道原理题通过。

已理解：

1. 传统 RenderPass 与 Framebuffer 的职责区别。
2. Dynamic Rendering 的设计动机与现代 Vulkan 技术路线。
3. 附件格式与实际 ImageView 的区别。
4. 同格式 Swapchain Image 可以复用 Graphics Pipeline。
5. 动态 Viewport 与 Scissor 下，仅尺寸变化通常无需重建 Pipeline。
6. 附件格式变化时需要使用兼容的 Graphics Pipeline。
7. Pipeline Layout 与 Pipeline Rendering Info 的职责区别。
8. LoadOp、StoreOp 与 Render Area 的基本关系。
9. Dynamic Rendering 不会自动执行 Image Layout Transition。
10. 命令录制、队列提交、GPU 执行与 GPU 完成是不同阶段。

**本地编译与运行验证（2026-12-01）：**

- Debug / Release 构建成功。
- Debug / Release 正常运行退出码均为 0。
- Shader Module 创建成功。
- Pipeline Layout 创建成功。
- Dynamic Rendering Color Attachment Count 为 1。
- Color Attachment Format 为 B8G8R8A8Srgb。
- Depth / Stencil Attachment Format 为 Undefined。
- Traditional RenderPass Used 为 No。
- Pipeline Rendering Info Linked 为 Yes。
- 提供的日志中未发现新增 Validation Error。
- 尚未实际调用 vkCreateGraphicsPipelines()。
- 尚未进行实际 GPU 绘制验证。
- 本地编译运行由开发者完成，GitHub Review 为静态代码审查。

**GitHub Code Review：**

最终实现 Commit：

`3e7cca3ebd41b223f6b35c99cb182b149de7deae`

审查结果：

- Graphics Pipeline CreateInfo 组装正确。
- Pipeline Rendering CreateInfo 配置正确。
- StructureChain 与 pNext 链接正确。
- 所有被引用的 CreateInfo 与资源生命周期正确。
- Swapchain、ImageView 与 Pipeline 附件格式来源一致。
- Dynamic Rendering Feature 已正确查询并启用。
- 上一小节的 Markdown 章节分隔符已修复。
- 存在少量非阻断性的注释及 maybe_unused 清理建议。
- 无未解决的 P0 / P1 问题。

**最终验收结论（2026-12-01）：**

- Dynamic Rendering 理论理解通过。
- Pipeline Rendering Info 配置通过。
- Graphics Pipeline 创建参数组装通过。
- StructureChain 与生命周期审查通过。
- Debug / Release 本地验证通过。
- GitHub Code Review 通过。
- 无未解决的 P0 / P1 问题。

**小节状态：已完成。**

**下一小节：**

03.2.4 — Conclusion / Graphics Pipeline Creation

---

<a id="lesson-03-2-4"></a>

## 03.2.4 — Conclusion / Graphics Pipeline Creation

- [x] Shader Stage + Fixed Function + Pipeline Layout
  - 理解完整 Graphics Pipeline 的组成
  - 理解 Shader Stage 的职责
  - 理解 Fixed Function State 的职责
  - 理解 Pipeline Layout 的资源接口描述职责
  - 理解 Dynamic Rendering 附件格式配置
- [x] Graphics Pipeline CreateInfo
  - 理解 Graphics Pipeline 创建参数的整体组织
  - 理解 vk::StructureChain 与 pNext 扩展链
  - 理解所有被引用的 CreateInfo 和数组的生命周期
  - 理解 Pipeline Cache 的设计动机
  - 区分 SPIR-V、Pipeline Cache 与应用层 Pipeline 对象缓存
  - 理解 Pipeline Derivatives 的基本原理
  - 理解 basePipelineHandle 与 basePipelineIndex
- [x] 创建 Graphics Pipeline
  - 理解 vkCreateGraphicsPipelines() 的职责
  - 使用 vk::raii::Pipeline 创建 Graphics Pipeline
  - 当前不使用 Pipeline Cache
  - 当前不使用 Pipeline Derivatives
  - 使用 Vulkan Validation 检查实际 Pipeline 创建
- [x] Pipeline 生命周期与依赖关系
  - 理解 Pipeline 创建与 GPU 绘制的区别
  - 区分临时创建参数与长期 Vulkan 资源
  - 理解 Shader Module 在 Pipeline 创建后可以销毁
  - 理解 Graphics Pipeline 的 RAII 所有权
  - 理解 Logical Device 与子资源的析构顺序
  - 理解 RAII 不会自动替代 GPU 完成同步
  - 理解 Pipeline 销毁前需要等待相关已提交命令完成

**实践：**

完成 VKRenderer 的第一个完整 Graphics Pipeline，
实现此前 Shader、固定功能状态、Pipeline Layout
与 Dynamic Rendering 配置的整合。

**已完成实现：**

- 在 `Sandbox/HelloTriangle/Main.cpp` 中新增
  `vk::raii::Pipeline mGraphicsPipeline{nullptr}`。
- 保持 mPipelineLayout 与 mGraphicsPipeline 的成员生命周期管理。
- 使用已有 StructureChain 创建 Graphics Pipeline。
- 使用 Vulkan-Hpp RAII 接管 Pipeline 所有权。
- Pipeline Cache 参数传入 nullptr。
- 不启用 Pipeline Derivatives。
- 移除不再需要的 maybe_unused。
- 修正 StructureChain 创建参数组装注释。
- 新增 Graphics Pipeline 创建成功日志。

**核心创建代码：**

    mGraphicsPipeline = vk::raii::Pipeline(
        mDevice,
        nullptr,
        pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()
    );

**资源所有权与生命周期：**

- SPIR-V Vector 为函数局部对象。
- Shader Module 为函数局部 RAII 对象。
- Shader Stage、Fixed Function CreateInfo 和 StructureChain
  均为函数局部对象。
- Graphics Pipeline 创建完成后，临时创建参数和 Shader Module
  可以正常释放。
- Pipeline Layout 由 mPipelineLayout 成员管理。
- Graphics Pipeline 由 mGraphicsPipeline 成员管理。
- mGraphicsPipeline 声明在 mPipelineLayout 和 mDevice 之后。
- Application 析构时先销毁 Graphics Pipeline，
  再销毁 Pipeline Layout，最终销毁 Logical Device。
- 当前尚未提交 GPU 绘制命令，因此暂不新增 GPU 完成同步。
- 后续必须在相关 GPU 工作完成后销毁 Pipeline 等资源。

**原理理解验收（2026-12-01）：**

四道原理题通过。

已理解：

1. SPIR-V 与 GPU 原生机器指令的区别。
2. Vulkan 驱动在 Pipeline 创建时可能进行的编译和优化工作。
3. 提前创建并复用 Pipeline 的意义。
4. Pipeline Cache 与 Pipeline Derivatives 的设计动机。
5. Pipeline Cache 属于可选优化机制。
6. 临时创建参数与长期 Vulkan 资源的生命周期区别。
7. RAII 所有权与 GPU 执行同步的区别。
8. Pipeline 创建、命令录制、队列提交、GPU 执行和呈现的区别。

**本地编译与运行验证（2026-12-01）：**

- Debug Clean Build 成功。
- Release Clean Build 成功。
- Slang 自动编译成功。
- 正式 SPIR-V 产物为 1472 字节、368 Words。
- Shader Module 创建成功。
- Pipeline Layout 创建成功。
- Dynamic Rendering 扩展链配置正确。
- Graphics Pipeline 创建成功。
- Debug / Release 正常运行退出码均为 0。
- 提供的日志中未发现新增 Validation Error。
- Application 正常退出。
- 尚未录制或提交实际绘制命令。
- 尚未进行真实 GPU 渲染效果验证。
- 本地编译运行由开发者完成，GitHub Review 为静态代码审查。

**GitHub Code Review：**

最终实现 Commit：

`847b2efed075e533bb962a074ac5a77d10c99bc4`

审查结果：

- Graphics Pipeline 创建调用正确。
- StructureChain 与 Dynamic Rendering 配置正确。
- Shader Module 与 CreateInfo 生命周期正确。
- Pipeline Layout 与 Graphics Pipeline 所有权正确。
- RAII 成员声明和析构顺序正确。
- 之前遗留的 StructureChain 注释及 maybe_unused 已处理。
- 未引入不必要的架构调整。
- 无未解决的 P0 / P1 问题。

**Core 候选：**

只有在后续多个 Sandbox 出现真实重复后，
再讨论 Pipeline 抽象。

当前继续保持 HelloTriangleApplication 内的最小必要实现，
不提前引入 Pipeline Manager 或通用 RHI。

**最终验收结论（2026-12-01）：**

- Graphics Pipeline 创建原理通过。
- Pipeline Cache 与 Pipeline Derivatives 理解通过。
- Graphics Pipeline 实际创建通过。
- Vulkan-Hpp RAII 生命周期审查通过。
- Debug / Release 本地验证通过。
- GitHub Code Review 通过。
- 无未解决的 P0 / P1 问题。

**小节状态：已完成。**

## 03.2 Graphics Pipeline Basics 阶段总结

**验收日期：2026-12-01。**

五个小节全部通过验收：

- [x] 03.2.0 Introduction
- [x] 03.2.1 Shader Modules
- [x] 03.2.2 Fixed Functions
- [x] 03.2.3 Dynamic Rendering
- [x] 03.2.4 Graphics Pipeline Creation

**阶段成果：**

- 已建立 Graphics Pipeline 的完整理论知识体系。
- 已实现 Slang Vertex Shader 与 Fragment Shader。
- 已实现 CMake Shader 自动编译与增量构建。
- 已完成 SPIR-V 验证与反汇编。
- 已实现安全的 Shader 二进制文件读取。
- 已创建 Vulkan-Hpp RAII Shader Module。
- 已完成全部必要固定功能状态配置。
- 已创建有效的空 Pipeline Layout。
- 已完成 Dynamic Rendering 配置。
- 已创建第一个完整 Graphics Pipeline。
- 已建立明确的 Vulkan 资源所有权及生命周期关系。
- 已完成必要的异常测试、编译运行验证和 GitHub Review。

**当前工程基线：**

`847b2efed075e533bb962a074ac5a77d10c99bc4`

**阶段边界：**

- 当前尚未创建 Command Pool 或 Command Buffer。
- 尚未进行 Image Layout Transition。
- 尚未执行 Acquire、Submit 或 Present。
- 尚未显示第一个三角形。
- M1 First Triangle 尚未完成。

**阶段状态：03.2 Graphics Pipeline Basics 已全部完成。**

**下一教学单元：**

[03.3 Drawing](03-3-Drawing.md)

从 03.3.0 — Dynamic Rendering 开始。

---

[返回第 03 章](03-Drawing-a-Triangle.md) · [返回学习地图](../VulkanLearningRoadmap.md)
