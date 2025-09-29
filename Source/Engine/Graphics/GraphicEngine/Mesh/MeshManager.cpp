module Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Graphics.RHI.DX12.DeviceManager;


gfx::CMeshManager::CMeshManager(dx12::CD3D12DeviceManager& deviceManager)
  : m_deviceManager(deviceManager)
{
}