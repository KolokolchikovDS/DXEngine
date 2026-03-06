module Engine.Graphics.RenderFrontend;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;


FVector<gfx::SRenderBatch> gfx::createRenderBatches(const gameplay::CScene& scene)
{
  const auto& renderSystem = scene.systems().renderSystem();
  const auto& batches      = renderSystem.meshBatches();

  FVector<SRenderBatch> res;
  res.reserve(batches.size());

  uint32 firstInstanceCounter = 0;
  for (const auto& batch : batches)
  {
    SRenderBatch rb;
    rb.meshRenderItem    = batch.drawingInfo();
    rb.meshletRenderItem = batch.meshletInfo();
    rb.instanceOffset    = firstInstanceCounter;
    rb.instanceCount     = batch.instanceIndexes().size();

    res.push_back(std::move(rb));
    firstInstanceCounter += static_cast<uint32>(batch.instanceIndexes().size());
  }

  return res;
}

FVector<core::CInstanceId> gfx::allRenderableObjectsInstanceId(const gameplay::CScene& scene)
{
  const auto& renderSystem = scene.systems().renderSystem();
  const auto& batches      = renderSystem.meshBatches();

  FVector<core::CInstanceId> res(renderSystem.objectsCount());

  uint32 currentStartIndex = 0;

  for (const auto& batch : batches)
  {
    const auto& indexes = batch.instanceIndexes();
    memcpy(res.data() + currentStartIndex, indexes.data(), sizeof(gameplay::CMeshBatch::instances_type) * indexes.size());
    currentStartIndex += static_cast<uint32>(indexes.size());
  }

  return res;
}