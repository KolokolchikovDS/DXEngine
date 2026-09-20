# AGENTS.md

Guidance for AI coding agents working in the DXEngine repository.

## Project Overview

DXEngine is a DirectX 12 graphics engine with a GPU-driven, meshlet-based rendering
pipeline: instance culling, meshlet culling against HZB, indirect draws, composite,
screen-space debug overlay. Written in C++23 using C++20 modules (`.ixx`), HLSL shaders
(SM 6.6), built with CMake + MSVC (Visual Studio 2026) on Windows.

Key dependencies: NVRHI (RHI abstraction), DirectX-Headers, DXC, DirectXMath,
DirectXTex, D3D12MemoryAllocator, meshoptimizer, fastgltf, hlslpp, magic_enum, oneTBB,
Boost, googletest, WinPixEventRuntime.

## Repository Layout

- `Source/Engine/App` - composition root and entry point (`main.cpp`, `App.cpp`)
- `Source/Engine/Foundation` - core utilities: math, ids, logger, events, filesystem, types, shared settings
- `Source/Engine/Graphics` - rendering: `GraphicsEngine` (FrameGraph, render passes, renderer, resources) and `RHI/DX12` (D3D12 device, frame management, memory info)
- `Source/Engine/Platform` - OS integration: Window, Keyboard, Mouse
- `Source/Engine/Runtime` - gameplay layer: Assets (GLTF, TTF/fonts, textures), ECS, Debug, Input, Text, UI
- `Source/Shaders` - HLSL shaders + shared includes, compiled to `.dxil` via ShaderMake + DXC
- `CMake/` - build helpers (`ProjectOptions.cmake`, `EngineModules.cmake`, `SetOutput.cmake`)
- `External/` - vendored third-party code (added as `SYSTEM`). Never modify it.
- `build/` - generated build tree, not source-controlled.

## Build

- Configure: `cmake --preset default` (outputs into `build/`)
- Build: `cmake --build build --config Debug|Release|RelWithDebInfo`
- Use `RelWithDebInfo` for test/verification builds - optimized speed plus debug
  symbols for stack traces; fall back to `Debug` only when debugging specific issues
- Binaries land in `build/out/<Config>/bin`
- Warnings are errors (`/WX`) - new code must compile clean at `/W4`
- Shaders recompile via ShaderMake; editing shared headers (`SharedRenderTypes.h`,
  `SharedConstants.h`, `Include/Utils.hlsli`) triggers shader rebuilds - make sure shaders
  stay compatible with CPU-side struct layouts.

## Architecture & Dependency Rules

Strict layering; do not mix abstraction layers:

- `Foundation` - depends on nothing else in the engine
- `Graphics` - may depend on `Foundation`; `RHI/DX12` stays below `GraphicsEngine` and never leaks D3D12 types into `Foundation`
- `Runtime` - may depend on `Foundation`; may reach into `Graphics` only via
  `gfx::CRenderResourceManager` (GPU resource creation during asset loading:
  `AssetManager`, `SceneManager`, `FontManager`). Keep that surface minimal and never
  extend it to other Graphics subsystems
- `Platform` - OS-specific, isolated from engine internals
- `App` - wires everything together

A lower layer must never depend on a higher one. Do not reach from `Runtime` into RHI
internals or from `Graphics` into `Runtime` types. Prefer existing abstractions (FrameGraph
passes, resource managers, ids, debug info container) over crossing layer boundaries.
Do not add new cross-layer or third-party dependencies without a strong reason.

## C++ Modules & Headers

- C++23 modules (`.ixx`) are the primary form of engine code
- Module names follow `Engine.<Layer>.<Name>` (e.g. `Engine.Graphics.FrameGraph`,
  `Engine.Foundation.CoreTypes`)
- Do not use module partitions (`module Foo:Part;`); MSVC cannot split a partition into
  interface (`.ixx`) + implementation (`.cpp`) files, so partitions cannot grow - use
  regular modules only
- `.cpp` files hold non-exported implementation units (e.g. `Renderer.cpp` for `Renderer.ixx`)
- Small interfaces (roughly up to 100 lines total) may be fully implemented in the `.ixx`;
  anything larger must move its implementations into the matching `.cpp` file
- Plain `.h` headers are for macros, settings, and types shared with shaders
- Use the global module fragment (`module;`) only for C/C++ include-only headers (e.g. `nvrhi.h`)
- Prefer adding modules over new plain headers for new engine code

## Render Passes

- A pass's resource list in the pass desc is bound in declaration order: SRVs (textures and structured
  buffers together) take sequential `t`, samplers sequential `s` - one missing entry shifts every
  resource after it by one register.
- Any pass whose shader samples the material textures must bind the bindless table at draw time:
  `state.addBindingSet(pass.resourceManager().bindlessTextureTable())`. `setUseBindlessTextures(true)`
  only declares the table in the pipeline layout; without the binding set every texture sample reads a
  null descriptor and returns zero, silently.
- A pass that renders into attachments of its own must declare them with
  `passDesc.setFramebufferInfoOverride(info)` matching the bound framebuffer, and a fullscreen pass whose
  vertex shader does not Y-flip its clip position must set `rasterState.cullMode = None` - otherwise the
  fullscreen triangle is back face culled and the pass writes nothing.

## Code Style

Formatting is defined in `.clang-format` (Allman braces, 2-space indent, 140-column limit).
Match the existing style of surrounding code and format changed files with clang-format.

Naming conventions used throughout the codebase:

- Classes: `C` prefix (`CVector`, `CRenderPassBuilder`, `CEngineException`)
- Enums: `E` prefix (`ERenderPassType`, `EBufferInstance`, `ERenderPassInstance`)
- Plain data structs (POD): PascalCase names without a prefix (no `S` prefix), camelCase members
- Class member variables: `m_` prefix (`m_data`)
- Global variables: `g_` prefix (`g_eventStorage`)
- Global `constexpr`/compile-time constants and class constant members: `c_` prefix
  (`c_numFlyFrames`); function-local constants do not get a prefix. Compile-time
  metaprogramming traits follow the std convention (`_v` suffix, `::value`) and are exempt
- Namespaces: lowercase (`gfx`, `math`, `utils`)
- Free functions, methods, and local variables: camelCase
- Macros and macro-defined constants: UPPER_SNAKE_CASE

Comments:

- Do not write comments unless strictly necessary; the code must be self-documenting
- Section banner comments (`// ============ ... ============`) are fine where the codebase uses them
- Never leave commented-out dead code; delete it

Naming quality:

- Function and variable names (including locals) must be descriptive and readable
- Single-character names are strictly forbidden, including loop counters; in HLSL
  shaders single-character loop counters are tolerated, all other shader names must be
  descriptive (`normal`, `viewDir`, `lightDir`, `barycentric`)

## Code Structure & Maintainability

- Avoid hacks and workarounds. Split logic into small, well-named functions and
  abstractions; code must stay maintainable and extensible
- Reuse existing engine abstractions (FrameGraph passes, resource managers, id-based
  handles, math types) instead of reinventing them
- Avoid unnecessary dependencies and do not mix different abstraction layers in one
  function or class
- Keep public interfaces small and intent-revealing

## C++ Idioms

- Use the AAA (Almost Always Auto) idiom: `auto` for local variables with `=`
  initialization; spell out the type only where it aids readability
- Fail fast: validate inputs and invariants at the point of entry and at the point of
  error, never propagate invalid state (see Error Handling)
- Do not create "poltergeist" classes (classes holding no state and only wrapping
  static functions) - prefer free functions in a namespace
- Prefer free functions over private class methods when no private state is needed;
  put such helpers in an anonymous namespace in the `.cpp` implementation unit
- Use modern idiomatic C++20-23: concepts, ranges, `std::string_view`,
  structured bindings, `constexpr` where applicable
- Use `[[nodiscard]]` sparingly, only where losing the return value would be a real
  bug (e.g. handles, error states); do not litter query APIs with it

## Performance & Memory

This is a real-time renderer - CPU and GPU budgets matter:

- No per-frame heap allocations in hot paths (frame update, pass execution); reuse buffers
  and command states
- Prefer id-based/pooled resource management and SoA-style storage where the codebase
  already does so
- Respect the culling pipeline - GPU work beyond what is visible is waste
- Avoid large copies; use `reserve()` for known sizes, move semantics where appropriate
- Care about memory consumption and cache behavior when touching hot paths

## Error Handling

- Throw `CEngineException` (from `Foundation/Core/EngineException.h`) for broken invariants
- Use the macros from `CheckMacros.h`: `CHECK`, `CHECK_MSG`, `BROKEN_INVARIANT`, `NOT_IMPLEMENTED`

## Settings

- Tunable engine settings (window, camera, lighting, debug overlay, performance sampling)
  live in `Foundation/Shared/EngineSettings.h`. Do not scatter tunable constants across the codebase.

## Testing

- googletest is vendored; test targets are registered under `TEST_TARGETS` via
  `engine_collect_targets_recursive` in the root `CMakeLists.txt`
- Add tests next to the code they cover, following the existing CMake module structure

## Workflow

- Before making changes, present a plan of the proposed changes and wait for the user's
  approval; only start working after the plan is agreed
- One task = one commit. Do not bundle multiple independent tasks into a single commit;
  commit each task separately with a message describing exactly that task

## Git / Commits

- Commit messages: concise imperative summary on a single line, matching repo history
  (e.g. `fix ...`, `decouple ...`, `centralize ...`)
- Keep related changes (CPU code, shaders, settings) in one commit when they belong together