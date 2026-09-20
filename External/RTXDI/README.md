# RTXDI (vendored)

Sources and versions:

* **Resampling library** — `NVIDIA-RTX/RTXDI-Library` at commit
  `f12037fa8e97ebc08e9e3edfd2de528ed1772a4b`, the commit the RTXDI SDK v3.1.0 pins as its
  `Libraries/Rtxdi` submodule, so the shader and host halves match the SDK release. `Include/` and
  `Source/` build the `Rtxdi` static library; the upstream `CMakeLists.txt` is kept as is.
* `ApplicationBridge/` — the reference RTXDI-Application Bridge shader headers from the SDK v3.1.0
  sample (`Samples/FullSample/Shaders/LightingPasses/RtxdiApplicationBridge`). **Reference only**:
  they are written against the Donut framework, so the engine ships its own bridge with the shaders
  (`Source/Shaders/Include/RtxdiApplicationBridge/`) over the engine G-buffer, materials, light
  buffer and inline ray queries.
* `Doc/` — `RtxdiApplicationBridge.md` (the bridge specification, i.e. the `RAB_*` functions the
  engine has to implement), `Integration.md` (the pipeline overview), `ShaderAPI.md`.
* `Reference/` — the SDK sample's `ReSTIRDIRenderPasses.{h,cpp}`: the host-side buffer setup and
  pass sequence the engine passes follow.
* Licenses: NVIDIA RTX SDKs License — `LICENSE.txt` (library), `LICENSE-SDK.txt` (SDK).
