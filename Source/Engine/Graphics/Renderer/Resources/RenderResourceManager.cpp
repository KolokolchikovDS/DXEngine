module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.RenderResourceManager;

gfx::CRenderResourceManager::CRenderResourceManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_textResources{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{pDevice, EBufferType::Structured, "Debug Lines Render Queue", c_initialDebugLinesCapacity},
        m_instanceBuffer{pDevice, EBufferType::Structured, "Instance Data", c_initialInstanceCapacity},
        m_frameDataBuffer{pDevice, "Frame Data"},
        m_instancedBatchesPayloadBuffer{pDevice, EBufferType::Structured, "Instanced Batches Data", c_initialInstanceCapacity}
{
  m_instancedBatches.reserve(512);
}

void gfx::CRenderResourceManager::updateResources(const core::SceneRenderInfo& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  auto cmdList = m_device->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    const auto& instanceData = renderInfo.instanceData;
    m_instanceBuffer.updateData(cmdList, m_frameIndex, instanceData.data(), instanceData.size());
    m_textResources.m_textRenderQueueBuffer.updateData(cmdList, m_frameIndex, renderInfo.characters);
    m_debugPrimitives.updateData(cmdList, m_frameIndex, renderInfo.debugLines);

    const auto& frameData = FrameData{.camera = renderInfo.camera,
                                      .resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    m_frameDataBuffer.updateData(cmdList, m_frameIndex, frameData);

    updateInstancedBatchesPayload(renderInfo);
    m_instancedBatchesPayloadBuffer.updateData(cmdList, m_frameIndex, m_instancedBatches.data(), m_instancedBatches.size());
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CRenderResourceManager::updateInstancedBatchesPayload(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  m_instancedBatches.clear();

  for (const auto& batch : renderInfo.batches)
  {
    const auto renderItem = m_meshletBuffer.meshletRenderItem(batch.meshId);
    if (renderItem.lod0MeshletsCount == 0)
      continue;

    InstancedBatchPayload payload;
    payload.lodsOffset      = renderItem.lodBufferOffset;
    payload.lodsCount       = renderItem.lodsCount;
    payload.instanceOffset  = batch.firstInstance;
    payload.instanceCount   = batch.instanceCount;
    payload.meshBounds      = renderItem.meshBounds;
    payload.maxMeshletCount = renderItem.lod0MeshletsCount;
    m_instancedBatches.push_back(std::move(payload));
  }
}