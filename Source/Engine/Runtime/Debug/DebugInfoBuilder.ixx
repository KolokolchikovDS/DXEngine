module;
#include <optional>
#include <Shared/SharedRenderTypes.h>
export module Engine.Runtime.Debug.InfoBuilder;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Assets.Font.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.RenderTypes;


namespace debug
{
  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: Replace all lines with U32 to char.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(
        const asset::CFontManager& fm,
        const core::DebugInfoData& info);

    FVector<core::CharacterRenderPayload> debugText(const core::DebugInfoData& info, std::optional<TimerResult> oTimer, uint32 renderMode);

    Vec4 debugPanelRect() const noexcept { return m_textContainer.panelRect(); }

  private:
    void setRowU32(size_t rowIndex, size_t value);
    void setRowMs(size_t rowIndex, double ms);
    void setRowVec3(size_t rowIndex, const Vec3& value);
    void setRowBytes(size_t rowIndex, uint64 bytes);

    struct RowIndices
    {
      size_t fps = 0;
      size_t frameTime = 0;
      size_t cpuTime = 0;
      size_t gpuTime = 0;
      size_t waitTime = 0;
      size_t sceneObjects = 0;
      size_t cameraPosition = 0;
      size_t cameraRotation = 0;
      size_t cpuRam = 0;
      size_t gpuVram = 0;
      size_t engineVram = 0;
      size_t engineVramBuffers = 0;
      size_t engineVramTransient = 0;
      size_t engineVramRt = 0;
      size_t engineVramTex = 0;
      size_t meshCount = 0;
      size_t materialCount = 0;
      size_t textureCount = 0;
      size_t totalInstances = 0;
      size_t totalMeshlets = 0;
      size_t totalTriangles = 0;
      size_t culledInstances = 0;
      size_t culledMeshlets = 0;
      size_t culledTriangles = 0;
      size_t hzbOccluded = 0;
      size_t drawnInstances = 0;
      size_t drawnMeshlets = 0;
      size_t drawnTriangles = 0;
      size_t renderMode = 0;
    };

    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    FVector<FU32String> m_passRowLabels;
    FVector<size_t> m_passRowIndices;
    RowIndices m_rowIndices{};
    FU32String m_rowText;
  };
}