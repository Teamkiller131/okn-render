# okn-render (OmniKillerNexus Render Module)

> ## ⚠️ Status / 状态 (2026-06-23)
>
> **The feature list below is the design vision, not the shipped state.** Read it
> as the roadmap for the native backend, not a description of working code.
>
> - **What actually works (and is in the CI gate):** the **2D sprite path**
>   (`sprite2d/`, software + sokol GPU backend), the **3D mesh path** (`mesh3d/`),
>   and the **vertical slice** (`slice/`, ECS+physics+sprite+UI+audio). These are
>   the real, tested render routes — see the `okn-render2d`, `okn-render2d-gpu`,
>   and `okn-slice` suites.
> - **The native backend** (`src/` + `gpu/`: D3D12 / Vulkan / Metal / OpenGL,
>   render graph, PBR, the pipelines/lighting/post-FX/RT features listed below) is
>   **partial**: the D3D12 backend has a **verified working draw pipeline** —
>   `render_clear_readback()` clears + reads back exact pixels, and
>   `render_triangle_readback()` runs the full programmable path (runtime-compiled
>   HLSL → root signature + PSO → vertex buffer → `DrawInstanced`) and **rasterizes
>   a triangle**, both verified pixel-exact via GPU readback (gate suite
>   `okn-render-native`, WARP fallback so it runs headless). But it is still **not a
>   full backend** — no materials/textures, no depth, the render graph isn't wired
>   to GPU command recording, Vulkan/Metal are bring-up skeletons, and ~82 src files
>   are empty placeholders — and it is **not** the default render path. Per
>   [ADR-0003/0005](../../docs/DECISIONS.md) the engine ships on **sokol** (the 2D
>   sprite / 3D mesh / slice routes); finishing the hand-written native stack is a
>   deliberately-deferred fork ([COMPLETION_PLAN.md](../../docs/COMPLETION_PLAN.md) Phase C1).
>
> 下面的功能清单是**设计目标**而非已实现状态。真正可用并在 CI 中验证的是 2D 精灵、
> 3D 网格与垂直切片路径（基于 sokol + 软件后端）；原生 D3D12/Vulkan/Metal/GL 后端为
> 占位脚手架，可编译但非默认渲染路径（按 ADR-0003/0005，引擎以 sokol 出货）。

`okn-render` 提供跨平台可切换后端（D3D12/Vulkan/Metal/OpenGL），多队列与多线程命令录制，Render Graph 自动 barrier/资源别名，PBR 材质与跨编译着色器系统，Forward/Forward+/Clustered/Deferred 多管线，光照与阴影、后处理、可见性/剔除、流式资源、计算/RT 占位，以及与 okn-asset / okn-platform / okn-ecs / okn-physics 的集成。优先支持 Windows/Linux/macOS，iOS/Android 为占位路径。

## 功能概览
- **后端与队列**：D3D12/Vulkan/Metal/OpenGL，可切换/回退；graphics/compute/transfer 队列；Fence/Timeline 同步，frame-latency 控制。
- **资源与内存**：GPU 分配器（子分配/对齐/分类）、上传/暂存池、RT/DS 复用、持久映射、动态常量缓冲（ring/frame allocator）、资源别名。
- **描述符/绑定**：Descriptor heap/pool，bindless，占位根签名/管线布局抽象。
- **Render Graph**：声明式依赖、自动 barrier、生命周期/别名管理，支持多队列/异步 pass。
- **着色器/材质**：HLSL/GLSL/MSL 跨编译、反射、变体（keywords/defines）、热重载、着色器/管线缓存；PBR（金属度/粗糙度）材质，材质常量/表，纹理 bindless/表格策略。
- **光照/阴影**：IBL/SH，点/聚/平行/区域光；CSM/VSM/ESM/PCSS/Contact Shadows；Cluster/Tile/Forward+ 或 Deferred 数据结构。
- **后处理**：HDR+Tonemap(ACES)，Bloom，TAA，MSAA/FXAA，占位 SSAO/SSGI、SSR、景深、运动模糊、色彩调节（曝光/白平衡/LUT）。
- **管线模式**：Forward / Forward+ / Clustered / Deferred 并存可切换；透明/半透明排序策略。
- **几何与可见性**：网格/子网格/实例化，LOD；蒙皮/骨骼 GPU/CPU 混合，Blendshape 占位；视锥 + HiZ/遮挡剔除，Cluster/meshlet 占位；BVH/Octree；地形/植被/粒子/Decal/Impostor，流体/布料接口占位。
- **计算与扩展**：计算管线用于剔除/LOD/后处理/贴图处理；RT 占位（DXR/VKRT/MetalRT：BLAS/TLAS，降级栅格）；Multi-Draw Indirect、Mesh/Task Shader 占位。
- **纹理**：BC/ASTC/ETC/HDR/EXR/法线；压缩/解压；mipmap 生成与按需 Streaming（联动 okn-asset）；Sparse/Tile 占位；采样：Aniso、比较采样、Wrap/Clamp/Mirror。
- **显示**：Swapchain，VSync/可变刷新率，后台缓冲数；HDR10 占位；色彩空间 sRGB/Linear、BT.709/BT.2020；Tonemap/曝光控制。
- **集成**：与 okn-asset（网格/材质/纹理/着色器包、变体，GPU 上传/流式），okn-platform（窗口/输入、Job/线程、时间源），okn-ecs（Renderable/Light/Camera/Skinning 组件），okn-physics（变换/骨骼/代理同步）。
- **调试/观测**：GPU/CPU profiler hook，统计（pass/资源），验证层开关，日志；RenderDoc/PIX/Xcode Capture 占位；着色器热重载与 GBuffer/深度/法线/光照缓冲诊断可视化。
- **工具/CLI**：着色器编译与缓存、管线缓存管理、材质/纹理预处理（依赖 okn-asset），命令行入口，离线管线/FrameGraph 可视化导出。
- **内存/性能策略**：对接 okn-memory（分配器/池/页），上传/暂存池，帧内/跨帧回收，资源别名与低端降级策略。
- **平台优先级**：Windows/Linux/macOS 主支持；Metal 路径；OpenGL 也需实现；iOS/Android 占位。

## 目录概要
- `include/okn/render/`：设备/后端/队列/命令/同步/描述符/内存/资源/纹理/着色器/材质/管线/Render Graph/Passes/Lighting/PostFX/几何/动画/剔除/场景结构/特殊通道/RT/Compute/Streaming/IO/捕获/日志/剖析/CLI/集成接口/色彩/工具等。
- `src/`：与头文件对应实现。
- `samples/`：forward、deferred、clustered、raytracing（占位）、postfx、cli 示例。
- `tests/`：backend、graph、pipeline、culling、streaming、shader、cli 等测试占位。
- `CMakeLists.txt`：主工程与 samples/tests 子目录。

## CMake 选项
- `BUILD_SAMPLES` (ON/OFF) 构建示例
- `BUILD_TESTS` (ON/OFF) 构建测试
- `OKN_RENDER_ENABLE_D3D12` / `_VULKAN` / `_METAL` / `_GL` 后端切换
- `OKN_RENDER_ENABLE_RAYTRACING` RT 占位
- `OKN_RENDER_ENABLE_MESH_SHADER` Mesh/Task 占位
- `OKN_RENDER_ENABLE_BINDLESS` Bindless 支持
- `OKN_RENDER_ENABLE_RENDER_GRAPH` 启用 Render Graph
- `OKN_RENDER_ENABLE_CLI` CLI 工具
- `OKN_RENDER_ENABLE_PROFILE_HOOKS` / `_LOG_HOOKS` / `_MEMORY_HOOKS`
- `OKN_RENDER_ENABLE_CAPTURE` RenderDoc/PIX/Xcode Capture 占位

## 构建
```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
cmake --build . -j
```

## 集成要点
- 后端选择与平台能力匹配；多队列 + Render Graph 自动 barrier/别名。
- 资源上传/流式与 okn-asset 联动；Job/线程由 okn-platform 提供。
- ECS 组件桥接（camera/light/renderable/skinning 等）；物理同步 transform/骨骼/代理。
- 可观测性与捕获：profile/log hooks；Capture 占位；调试视图输出 GBuffer/深度等。