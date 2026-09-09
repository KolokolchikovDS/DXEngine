export module Engine.Graphics.DLSS;

namespace gfx
{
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

  private:
    bool m_initialized     = false;
    bool m_featureSupported = false;
  };
}
