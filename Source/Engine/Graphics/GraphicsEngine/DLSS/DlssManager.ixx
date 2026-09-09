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

    Vec2 nextJitterOffset() noexcept;

    void evaluate(
        void* pCommandList,
        void* pColorIn,
        void* pDepth,
        void* pMotionVectors,
        void* pColorOut,
        uint32 renderWidth,
        uint32 renderHeight,
        uint32 outputWidth,
        uint32 outputHeight,
        Vec2 jitterOffset,
        const Matrix& view,
        const Matrix& proj,
        const Matrix& prevViewProj) noexcept;

  private:
    bool m_initialized      = false;
    bool m_featureSupported = false;
    EDlssMode m_mode        = EDlssMode::Off;
    uint32 m_renderWidth    = 0;
    uint32 m_renderHeight   = 0;
    uint32 m_outputWidth    = 0;
    uint32 m_outputHeight   = 0;
    uint32 m_frameIndex     = 0;
    bool m_needsReset       = false;
  };
}