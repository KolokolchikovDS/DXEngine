export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Gameplay.Scene;
import Engine.Runtime.Gameplay.Systems.Render.MeshBatch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.InstanceId;


export namespace gfx
{
  FVector<SRenderBatch> createRenderBatches(const gameplay::CScene&);
  FVector<core::CInstanceId> allRenderableObjectsInstanceId(const gameplay::CScene&);
  SCpuFrameConstants createFrameConstants(const gameplay::CScene&, core::SWindowDimensions);
}