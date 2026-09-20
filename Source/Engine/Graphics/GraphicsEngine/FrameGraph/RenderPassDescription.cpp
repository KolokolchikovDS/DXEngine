module;
#include "Core/CheckMacros.h"
#include <nvrhi/nvrhi.h>
#include <utility>
module Engine.Graphics.RenderPassDescription;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPassInstance;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  CRenderPassDesc::CRenderPassDesc(ERenderPassInstance pass, ERenderPassType type, FString shaderName)
    : m_shaderName(std::move(shaderName)),
      m_type(type),
      m_passInstance{pass}
  {
  }

  CRenderPassDesc& CRenderPassDesc::addResource(ResourceDesc resourceDesc)
  {
    m_resources.push_back(std::move(resourceDesc));
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setUseBindlessTextures(bool value) noexcept
  {
    m_useBindlessTextures = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setWireframeVariant(bool value) noexcept
  {
    m_wireframeVariant = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setGBufferVariant(bool value) noexcept
  {
    m_gBufferVariant = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setDoubleSidedVariant(bool value) noexcept
  {
    m_doubleSidedVariant = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setRendersToScene(bool value) noexcept
  {
    m_rendersToScene = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setFramebufferInfoOverride(const nvrhi::FramebufferInfo& info)
  {
    m_framebufferInfoOverride      = info;
    m_framebufferInfoOverrideValid = true;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setPrimitiveType(nvrhi::PrimitiveType value) noexcept
  {
    m_primitiveType = value;
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setExtraMeshletPipeline(FString shaderName)
  {
    m_extraMeshletPipelineShaderName = std::move(shaderName);
    return *this;
  }

  CRenderPassDesc& CRenderPassDesc::setExtraMeshletPipeline(FString shaderName, nvrhi::RenderState renderState)
  {
    m_extraMeshletPipelineShaderName   = std::move(shaderName);
    m_extraMeshletRenderState          = renderState;
    m_extraMeshletRenderStateValid     = true;
    return *this;
  }
}