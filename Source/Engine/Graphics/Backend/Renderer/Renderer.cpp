module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.Renderer;
import Engine.Graphics.RenderGraph;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.Core.GpuProfiler;

gfx::CRenderer::CRenderer(
    dx12::CD3D12DeviceManager& device,
    HWND windowHandle,
    int32 width,
    int32 height,
    bool startFullscreen,
    const CGpuBuffersManager& buffManager)
  : m_frameManager{[&]
                   {
                     dx12::SBackBufferParams backBufferParams;
                     backBufferParams.windowHandle     = windowHandle;
                     backBufferParams.backBufferWidth  = width;
                     backBufferParams.backBufferHeight = height;
                     backBufferParams.startFullscreen  = startFullscreen;
                     return backBufferParams;
                   }(),
                   device.rhiDevice(),
                   device.nativeFactory(),
                   device.nativeDevice(),
                   device.graphicQueue()},
    m_renderGraph{device.rhiDevice(), m_frameManager.framebufferInfo(), buffManager},
    m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged)},
    m_pipelineStats{device.rhiDevice()},
    m_device{device.rhiDevice()}
{
}

size_t gfx::CRenderer::beginFrame()
{
  m_frameIndex = m_frameManager.beginFrame();
  return m_frameIndex;
}

void gfx::CRenderer::drawFrame(SRenderResources& resources, const SRenderFrameContext& context, uint32 lines)
{
  resources.pFrameBuffer = &m_frameManager.currentFrameBuffer();
  
  auto cmdList = m_device->createCommandList();
  cmdList->open();
  
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};
    m_pipelineStats.begin(cmdList, m_frameIndex);
    m_renderGraph.render(cmdList, resources, context, lines);
    m_pipelineStats.end(cmdList, m_frameIndex);
  }
  
  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CRenderer::endFrame(dx12::CD3D12GraphicsQueue& queue)
{
  m_frameManager.endFrame(queue);
}

void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  m_renderGraph.resize();
}