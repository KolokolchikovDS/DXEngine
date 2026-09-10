export module Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Debug.Container;


export namespace debug
{
  // Headers
  export CDebugRawString g_headerFrame{U"=== Frame Info ===", U""};
  export CDebugRawString g_headerScene{U"=== Scene Info ===", U""};
  export CDebugRawString g_headerMemory{U"=== Memory Info ===", U""};
  export CDebugRawString g_headerResources{U"=== Resources Info ===", U""};
  export CDebugRawString g_headerSceneTotals{U"=== Scene Totals ===", U""};
  export CDebugRawString g_headerCulled{U"=== Culled ===", U""};
  export CDebugRawString g_headerDrawn{U"=== Drawn ===", U""};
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
  export CDebugRawString g_upscaler{U"Upscaler: ", U""};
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

  // Scene totals
  export CDebugRawString g_totalInstances{U"Total Instances: ", U""};
  export CDebugRawString g_totalMeshlets{U"Total Meshlets: ", U""};
  export CDebugRawString g_totalTriangles{U"Total Triangles: ", U""};
  export CDebugRawString g_space4{U"", U""};

  // Culled
  export CDebugRawString g_culledInstances{U"Culled Instances: ", U""};
  export CDebugRawString g_culledMeshlets{U"Culled Meshlets: ", U""};
  export CDebugRawString g_culledTriangles{U"Culled Triangles: ", U""};
  export CDebugRawString g_hzbOccluded{U"HZB Occluded Meshlets: ", U""};
  export CDebugRawString g_frustumCulled{U"Frustum Culled Meshlets: ", U""};
  export CDebugRawString g_subpixelCulled{U"Subpixel Culled Meshlets: ", U""};
  export CDebugRawString g_coneCulled{U"Cone Culled Meshlets: ", U""};
  export CDebugRawString g_coneTested{U"Cone Tested Meshlets: ", U""};
  export CDebugRawString g_coneCulledSmall{U"Cone Culled Small: ", U""};
  export CDebugRawString g_coneCulledLarge{U"Cone Culled Large: ", U""};
  export CDebugRawString g_hzbTested{U"HZB Tested Meshlets: ", U""};
  export CDebugRawString g_space5{U"", U""};

  // Drawn
  export CDebugRawString g_drawnInstances{U"Drawn Instances: ", U""};
  export CDebugRawString g_drawnMeshlets{U"Drawn Meshlets: ", U""};
  export CDebugRawString g_drawnTriangles{U"Drawn Triangles: ", U""};
  export CDebugRawString g_space6{U"", U""};
}