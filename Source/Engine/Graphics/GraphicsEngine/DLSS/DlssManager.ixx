export module Engine.Graphics.DLSS;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace gfx
{
  export enum class EDlssMode
  {
    Off,
    DLAA,
    UltraQuality,
    Quality,
    Balanced,
    MaxPerformance,
    UltraPerformance,
  };

  // Everything the upscaler reads and writes for one frame. The color, the depth and the motion
  // vectors carry the plain upscale; the reflectance guides are what the denoise step adds - the ray
  // reconstruction plugin denoises the frame it reconstructs from them, and reads them together with
  // the depth, so they are only meaningful where that depth found a surface.
  export struct DlssUpscaleInputs
  {
    void* pCommandList = nullptr;
    void* pColorIn = nullptr;
    void* pDepth = nullptr;
    void* pMotionVectors = nullptr;
    void* pDiffuseAlbedo = nullptr;
    void* pSpecularAlbedo = nullptr;
    void* pNormalRoughness = nullptr;
    void* pColorOut = nullptr;
    uint32 renderWidth = 0;
    uint32 renderHeight = 0;
    uint32 outputWidth = 0;
    uint32 outputHeight = 0;
    Vec2 jitterOffset{};
    Matrix view;
    Matrix proj;
    Matrix prevViewProj;
  };

  export class CDlssManager
  {
  public:
    CDlssManager();
    ~CDlssManager() = default;

    CDlssManager(const CDlssManager&) = delete;
    CDlssManager& operator=(const CDlssManager&) = delete;

    void shutdown() noexcept;
    void setDevice(void* pD3D12Device) noexcept;

    bool isInitialized() const noexcept { return m_initialized; }
    bool isFeatureSupported() const noexcept { return m_featureSupported; }

    void setMode(EDlssMode mode, uint32 outputWidth, uint32 outputHeight) noexcept;
    EDlssMode mode() const noexcept { return m_mode; }
    bool isActive() const noexcept { return m_mode != EDlssMode::Off && m_featureSupported; }
    uint32 renderWidth() const noexcept { return m_renderWidth; }
    uint32 renderHeight() const noexcept { return m_renderHeight; }
    const char* modeName() const noexcept;

    // Whether the adapter can denoise (DLSS ray reconstruction). Without it the frames get the plain
    // upscale of the ray traced lighting, noise and all.
    bool isRayReconstructionSupported() const noexcept { return m_rayReconstructionSupported; }
    // The denoise switch of the ray traced lighting path: it is applied to the next configuration and
    // takes effect with it (the plugin is only pointed at the guides when it is on).
    void setRayReconstruction(bool enabled) noexcept;

    // Drops the temporal history on the next frame: the caller knows the shading changed under it (a
    // lighting path swap, a scenario change) and the frames it holds are no longer the same image.
    void requestHistoryReset() noexcept;
    bool isRayReconstructionActive() const noexcept { return m_rayReconstructionActive && m_featureSupported; }

    Vec2 nextJitterOffset() noexcept;

    void evaluate(const DlssUpscaleInputs& inputs) noexcept;

  private:
    // Applies the ray reconstruction options on top of the upscale ones; returns whether the plugin
    // took them, which is what makes the frame's upscale a denoise.
    bool applyRayReconstructionOptions(EDlssMode mode, uint32 outputWidth, uint32 outputHeight) noexcept;

    bool m_initialized                 = false;
    bool m_featureSupported            = false;
    bool m_rayReconstructionSupported  = false;
    bool m_rayReconstructionRequested  = false;
    // The request the current plugin options were applied for: the mode, the output size and this
    // value are what tell a per frame setMode call whether it has to reconfigure anything.
    bool m_rayReconstructionConfigured = false;
    // Set when the ray reconstruction plugin took the options for the current mode: the switch alone
    // is not enough - a plugin that refused them leaves the frame on the plain upscale.
    bool m_rayReconstructionActive     = false;
    EDlssMode m_mode                   = EDlssMode::Off;
    uint32 m_renderWidth               = 0;
    uint32 m_renderHeight              = 0;
    uint32 m_outputWidth               = 0;
    uint32 m_outputHeight              = 0;
    uint32 m_frameIndex                = 0;
    bool m_needsReset                  = false;
  };
}
