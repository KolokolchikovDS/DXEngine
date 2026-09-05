export module Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Debug.Container;


export namespace debug
{
  // Headers
  export CDebugRawString g_headerFrame{U"=== Frame Info ===", U""};
  export CDebugRawString g_headerScene{U"=== Scene Info ===", U""};
  export CDebugRawString g_headerMemory{U"=== Memory Info ===", U""};
  export CDebugRawString g_headerResources{U"=== Resources Info ===", U""};
  export CDebugRawString g_headerGpuStats{U"=== GPU Stats Info ===", U""};
  export CDebugRawString g_headerGpuPasses{U"=== GPU Passes Info ===", U""};

  // Frame
  export CDebugRawString g_fps{U"FPS: ", U""};
  export CDebugRawString g_frameTime{U"Frame Time: ", U""};
  export CDebugRawString g_cpuTime{U"CPU Time: ", U""};
  export CDebugRawString g_gpuTime{U"GPU Time: ", U""};
  export CDebugRawString g_waitTime{U"Wait Time: ", U""};
  export CDebugRawString g_space0{U"", U""};

  // Scene
  export CDebugRawString g_sceneObjects{U"Scene Objects: ", U""};
  export CDebugRawString g_cameraPosition{U"Camera Position: ", U""};
  export CDebugRawString g_cameraRotation{U"Camera Rotation: ", U""};
  export CDebugRawString g_renderMode{U"Render Mode: ", U""};
  export CDebugRawString g_space1{U"", U""};

  // Memory
  export CDebugRawString g_cpuRam{U"CPU RAM: ", U""};
  export CDebugRawString g_gpuVram{U"VRAM (used / budget): ", U""};
  export CDebugRawString g_engineVram{U"Engine VRAM: ", U""};
  export CDebugRawString g_engineVramBuffers{U"  Geometry Buffers: ", U""};
  export CDebugRawString g_engineVramTransient{U"  Transient Buffers: ", U""};
  export CDebugRawString g_engineVramRt{U"  Render Targets: ", U""};
  export CDebugRawString g_engineVramTex{U"  Textures: ", U""};
  export CDebugRawString g_space2{U"", U""};

  // Resources
  export CDebugRawString g_meshCount{U"Mesh Count: ", U""};
  export CDebugRawString g_materialCount{U"Material Count: ", U""};
  export CDebugRawString g_textureCount{U"Texture Count: ", U""};
  export CDebugRawString g_space3{U"", U""};

  // GPU stats
  export CDebugRawString g_visibleInstances{U"Visible Instances: ", U""};
  export CDebugRawString g_visibleMeshlets{U"Visible Meshlets: ", U""};
  export CDebugRawString g_totalVisibleMeshlets{U"Total Visible Meshlets: ", U""};
  export CDebugRawString g_occludedMeshlets{U"Occluded Meshlets: ", U""};
  export CDebugRawString g_triangles{U"Triangles Rendered: ", U""};
  export CDebugRawString g_candidates{U"Meshlet Candidates: ", U""};
  export CDebugRawString g_space4{U"", U""};
}