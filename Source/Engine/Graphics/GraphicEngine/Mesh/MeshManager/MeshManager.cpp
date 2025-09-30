module Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Graphics.RHI.DX12.DeviceManager;


gfx::CMeshManager::CMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
}