# Vk-Planet

> A personal archive. This project was made in 2024 and is kept here for history and safe-keeping.

---

## The story behind it

I started learning Vulkan in 2023. At school we had a *Projet Intégrateur* with many options. Most people went with the "make a game" one, which used Game Maker. I wanted to make a game engine, and the scope of what I had in mind was too big for that track, so I was forced into the "make a game using AI" one instead, taught by a teacher whose specialty was C# and Windows Forms. I did a 3D game engine with terrain generation in Vulkan. While working on it I was also helping other students design their algorithms, things like collision detection and similar problems.

That version is lost to history now, which is probably fine, because I was destroying and recreating GPU buffers every frame instead of reusing them. I didn't know any better at the time.

After the school project, I moved on to trying to build a planet generator. That's where I actually started learning things.

The first thing I learned was that **memory alignment between the CPU and GPU matters a lot** if you want anything to actually work. My structs weren't aligned and the data the GPU was reading was garbage.

The second thing was **synchronization**. My first attempt had massive holes in the terrain chunks because the mesher was starting before the density field generation had finished, or before the data had finished transferring to the GPU. Once I got the sync right, the holes went away.

The goal was a planet one quarter the size of the Moon. For a while it worked. But when I tried scaling it up, I hit a wall: **floating point precision errors**. At planetary scales, 32-bit floats don't have enough precision. It wasn't just the vertices snapping to wrong positions either. The player got stuck in place, because the movement needed each frame to shift even a little was too small for a float to represent at those coordinates. Everything just froze.

That's what ended this version of the project, and started a much longer one.

This repository is the last iteration before I hit that wall. It's not perfect. There's a partially-refactored `GPU_manager` that was never integrated. The mesher still does a CPU-GPU round trip to calculate vertex offsets (I've since learned that `atomicAdd` on the GPU could eliminate that). Some validation warnings exist that I never cleaned up. The octree was designed to be infinite, but creating a new root node was something I never actually tested, and I suspected at the time it would either crash or desync the chunk comparison array.

That comparison array is probably the thing I'm most proud of in this project. Each frame, the octree produces a new sorted list of which chunks should exist. The engine has to compare that against the previous frame's list to figure out exactly which chunks were added and which were removed, while accounting for the fact that a single node at one level of the octree covers the same space as eight nodes at the level below. The algorithm that does that comparison walks both lists simultaneously and handles the subdivision math correctly without ever rebuilding from scratch.

But it ran. It generated terrain. And an image rendered by this engine is still my profile picture on most accounts, which feels like a good reason to keep it around.

## What came after

Hitting the floating point wall didn't just mean fixing a bug. It meant questioning the entire foundation. I started looking for a core I could actually build on properly. What followed was roughly seven iterations, alternating between C and C++: TerraEngine, COG (Core of Game), OnyxRoot, a few others whose names I've half-forgotten, and finally Shemodogan.

OnyxRoot and Shemodogan are the two that mattered. Between them, a pattern solidified: a **handler and actor system**, where handlers are singletons each owning a single responsibility, and actors are instances tied to a specific handler. Everything else composes on top of that.

That pattern became **[HARP](https://github.com/codecin523/HARP)**, a minimal runtime built entirely around it, written in C, with proper lifecycle management, versioned dependency resolution, and no global state.

On top of HARP lives **[Maestro](https://github.com/codecin523/Maestro)**, the first real package: logging, windowing, Vulkan initialization, and the other foundations a rendering engine needs.

And on top of that will eventually come the love-child of this project, a terrain and planet engine with the same ambitions but with the floating point problem actually solved, and a base underneath it that won't need to be thrown away.

---

## What it does

- **Vulkan 1.3** with dynamic rendering and synchronization2
- **Deferred rendering** with a G-buffer pass and a lighting pass
- **GPU-driven Marching Cubes terrain** via two compute shader passes:
  - `genTerrain.comp` generates a voxel density field using 3D Perlin noise
  - `genMesh.comp` produces vertex data from that field
- **Infinite octree LOD** where chunks subdivide based on camera distance
- **Background compute thread** for terrain generation, synchronized with the render thread via Vulkan fences and events
- **glTF mesh loading** via fastgltf
- **ImGui** debug overlay

---

## Building

**Linux:**
```bash
sudo dnf install vulkan-loader-devel vulkan-validation-layers SDL3-devel cmake gcc-c++
# or: sudo apt install libvulkan-dev vulkan-validationlayers libsdl3-dev cmake g++

cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/test
```

**Windows (Visual Studio 2022):**
```bash
# Install Vulkan SDK from https://vulkan.lunarg.com and SDL3
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
```

Shaders are pre-compiled to SPIR-V and committed to the repo. To recompile them, use `glslc` on the source files in `shaders/` and `worldGen/`.

---

## Controls

| Key | Action |
|---|---|
| `W` / `S` | Move forward / backward |
| `A` / `D` | Move left / right |
| `Delete` / `Page Down` | Yaw left / right |
| `Home` / `End` | Pitch up / down |
| `Insert` / `Page Up` | Roll |

ImGui overlay (top-left): camera speed, terrain toggle, G-buffer debug view.

---

## Dependencies

Vendored under `includes/` except GLM which is fetched at configure time.

| Library | Purpose |
|---|---|
| [vkBootstrap](https://github.com/charles-lunarg/vk-bootstrap) | Vulkan instance/device/swapchain setup |
| [VMA](https://github.com/GPUOpen-LibraryAndSDKs/VulkanMemoryAllocator) | GPU memory allocation |
| [Dear ImGui](https://github.com/ocornut/imgui) v1.91.9b | Debug UI |
| [fastgltf](https://github.com/spnda/fastgltf) | glTF 2.0 mesh loading |
| [GLM](https://github.com/g-truc/glm) | Math |
| [stb](https://github.com/nothings/stb) | Image loading |
| [fmt](https://github.com/fmtlib/fmt) | String formatting |
