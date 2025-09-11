module;
#include <d3d12.h>
#include <d3dx12.h>
module Engine.Graphics.RHI.DX12.Pipeline.PsoManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <memory>;

dx12::CD3D12PsoManager::CD3D12PsoManager()
{
  m_rootSignatureManager = std::make_unique<CD3D12RootSignatureManager>();
  m_shaderManager        = std::make_unique<CD3D12ShaderManager>();
  m_inputLayoutManager   = std::make_unique<CD3D12InputLayoutManager>();

  buildGraphicPsos();
  buildComputePsos();
}

dx12::CD3D12PsoManager::~CD3D12PsoManager() = default;

dx12::CD3D12GraphicPso* dx12::CD3D12PsoManager::getGraphicPso(const WString& name)
{
  if (hasGraphicPso(name))
    return m_graphicPsos.at(name).get();
  return nullptr;
}

dx12::CD3D12ComputePso* dx12::CD3D12PsoManager::getComputePso(const WString& name)
{
  if (hasComputePso(name))
    return m_computePsos.at(name).get();
  return nullptr;
}

const dx12::CD3D12GraphicPso* dx12::CD3D12PsoManager::getGraphicPso(const WString& name) const
{
  if (hasGraphicPso(name))
    return m_graphicPsos.at(name).get();
  return nullptr;
}

const dx12::CD3D12ComputePso* dx12::CD3D12PsoManager::getComputePso(const WString& name) const
{
  if (hasComputePso(name))
    return m_computePsos.at(name).get();
  return nullptr;
}

bool dx12::CD3D12PsoManager::hasGraphicPso(const WString& name) const
{
  if (m_graphicPsos.contains(name))
    return true;
  logError("Graphic Pso with name ", name, " is not created");
  return false;
}

bool dx12::CD3D12PsoManager::hasComputePso(const WString& name) const
{
  if (m_computePsos.contains(name))
    return true;
  logError("Compute Pso with name ", name, " is not created");
  return false;
}

void dx12::CD3D12PsoManager::buildGraphicPsos()
{
  //
  // OPAQUE PSO
  //
  WString nameOpaquePso          = L"opaque";
  std::unique_ptr<CD3D12GraphicPso> basePso = std::make_unique<CD3D12GraphicPso>(m_rootSignatureManager->getRootSignature(L"base"));
  basePso->setVertexShader(m_shaderManager->getVertexShader("standard")->getByteCode());
  basePso->setPixelShader(m_shaderManager->getPixelShader("opaque")->getByteCode());
  basePso->setRasterizerState(CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT));
  basePso->setFillMode(D3D12_FILL_MODE_SOLID);
  basePso->setBlendState(CD3DX12_BLEND_DESC(D3D12_DEFAULT));
  basePso->setDepthStencilState(CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT));
  basePso->setSampleMask(UINT_MAX);
  basePso->setPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
  basePso->setNumberRenderTargets(1u);
  basePso->setRenderTargetFormat(Settings::mBackBufferFormat, Settings::mDepthStencilFormat);
  basePso->finalize(nameOpaquePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameOpaquePso] = std::move(basePso);

  //
  // WIREFRAME PSO
  //
  WString nameWireframePso            = L"wireframe";
  std::unique_ptr<CD3D12GraphicPso> wireframePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  wireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  wireframePso->finalize(nameWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameWireframePso] = std::move(wireframePso);

  //
  // TRANSPARENT PSO
  //
  WString nameTransparentPso            = L"transparent";
  std::unique_ptr<CD3D12GraphicPso> transparentPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  D3D12_RENDER_TARGET_BLEND_DESC transparencyBlendDesc;
  transparencyBlendDesc.BlendEnable           = true;
  transparencyBlendDesc.LogicOpEnable         = false;
  transparencyBlendDesc.SrcBlend              = D3D12_BLEND_SRC_ALPHA;
  transparencyBlendDesc.DestBlend             = D3D12_BLEND_INV_SRC_ALPHA;
  transparencyBlendDesc.BlendOp               = D3D12_BLEND_OP_ADD;
  transparencyBlendDesc.SrcBlendAlpha         = D3D12_BLEND_ONE;
  transparencyBlendDesc.DestBlendAlpha        = D3D12_BLEND_ZERO;
  transparencyBlendDesc.BlendOpAlpha          = D3D12_BLEND_OP_ADD;
  transparencyBlendDesc.LogicOp               = D3D12_LOGIC_OP_NOOP;
  transparencyBlendDesc.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
  transparentPso->setRenderTargetBlendDesc(transparencyBlendDesc);
  transparentPso->finalize(nameTransparentPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTransparentPso] = std::move(transparentPso);

  //
  // ALPHA TESTED PSO
  //
  WString nameAlphaTestedPso            = L"alphaTested";
  std::unique_ptr<CD3D12GraphicPso> alphaTestedPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  alphaTestedPso->setPixelShader(m_shaderManager->getPixelShader("alphaTested")->getByteCode());
  alphaTestedPso->setCullMode(D3D12_CULL_MODE_NONE);
  alphaTestedPso->finalize(nameAlphaTestedPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameAlphaTestedPso] = std::move(alphaTestedPso);

  //
  // MARK STENCIL MIRRORS PSO
  //
  WString nameMarkStencilMirrorsPso            = L"markStencilMirrors";
  std::unique_ptr<CD3D12GraphicPso> markStencilMirrorsPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  CD3DX12_BLEND_DESC mirrorBlendState(D3D12_DEFAULT);
  mirrorBlendState.RenderTarget[0].RenderTargetWriteMask = 0;
  D3D12_DEPTH_STENCIL_DESC mirrorDSS;
  mirrorDSS.DepthEnable                  = true;
  mirrorDSS.DepthWriteMask               = D3D12_DEPTH_WRITE_MASK_ZERO;
  mirrorDSS.DepthFunc                    = D3D12_COMPARISON_FUNC_LESS;
  mirrorDSS.StencilEnable                = true;
  mirrorDSS.StencilReadMask              = 0xff;
  mirrorDSS.StencilWriteMask             = 0xff;
  mirrorDSS.FrontFace.StencilFailOp      = D3D12_STENCIL_OP_KEEP;
  mirrorDSS.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
  mirrorDSS.FrontFace.StencilPassOp      = D3D12_STENCIL_OP_REPLACE;
  mirrorDSS.FrontFace.StencilFunc        = D3D12_COMPARISON_FUNC_ALWAYS;
  mirrorDSS.BackFace                     = mirrorDSS.FrontFace; // Back face settings are the same as front face.
  markStencilMirrorsPso->setBlendState(mirrorBlendState);
  markStencilMirrorsPso->setDepthStencilState(mirrorDSS);
  markStencilMirrorsPso->finalize(nameMarkStencilMirrorsPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameMarkStencilMirrorsPso] = std::move(markStencilMirrorsPso);

  //
  // DRAW STENCIL REFLECTIONS PSO
  //
  WString nameDrawStencilReflectionsPso            = L"drawStencilReflections";
  std::unique_ptr<CD3D12GraphicPso> drawStencilReflectionsPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  D3D12_DEPTH_STENCIL_DESC reflectionsDSS;
  reflectionsDSS.DepthEnable                  = true;
  reflectionsDSS.DepthWriteMask               = D3D12_DEPTH_WRITE_MASK_ALL;
  reflectionsDSS.DepthFunc                    = D3D12_COMPARISON_FUNC_LESS;
  reflectionsDSS.StencilEnable                = true;
  reflectionsDSS.StencilReadMask              = 0xff;
  reflectionsDSS.StencilWriteMask             = 0xff;
  reflectionsDSS.FrontFace.StencilFailOp      = D3D12_STENCIL_OP_KEEP;
  reflectionsDSS.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
  reflectionsDSS.FrontFace.StencilPassOp      = D3D12_STENCIL_OP_KEEP;
  reflectionsDSS.FrontFace.StencilFunc        = D3D12_COMPARISON_FUNC_EQUAL;
  reflectionsDSS.BackFace                     = reflectionsDSS.FrontFace; // Back face settings are the same as front face.
  drawStencilReflectionsPso->setDepthStencilState(reflectionsDSS);
  drawStencilReflectionsPso->setCullMode(D3D12_CULL_MODE_BACK);
  drawStencilReflectionsPso->setFrontCounterClockwise(true);
  drawStencilReflectionsPso->finalize(nameDrawStencilReflectionsPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameDrawStencilReflectionsPso] = std::move(drawStencilReflectionsPso);

  //
  // SHADOW PSO
  //
  WString nameShadowPso            = L"shadow";
  std::unique_ptr<CD3D12GraphicPso> shadowPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTransparentPso));
  D3D12_DEPTH_STENCIL_DESC shadowDSS;
  shadowDSS.DepthEnable                  = true;
  shadowDSS.DepthWriteMask               = D3D12_DEPTH_WRITE_MASK_ALL;
  shadowDSS.DepthFunc                    = D3D12_COMPARISON_FUNC_LESS;
  shadowDSS.StencilEnable                = true;
  shadowDSS.StencilReadMask              = 0xff;
  shadowDSS.StencilWriteMask             = 0xff;
  shadowDSS.FrontFace.StencilFailOp      = D3D12_STENCIL_OP_KEEP;
  shadowDSS.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
  shadowDSS.FrontFace.StencilPassOp      = D3D12_STENCIL_OP_INCR;
  shadowDSS.FrontFace.StencilFunc        = D3D12_COMPARISON_FUNC_EQUAL;
  shadowDSS.BackFace                     = shadowDSS.FrontFace; // Back face settings are the same as front face.
  shadowPso->setDepthStencilState(shadowDSS);
  shadowPso->finalize(nameShadowPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameShadowPso] = std::move(shadowPso);

  //
  // TREE SPRITES PSO
  //
  WString nameTreeSpritesPso            = L"treeSprites";
  std::unique_ptr<CD3D12GraphicPso> treeSpritesPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  treeSpritesPso->setVertexShader(m_shaderManager->getVertexShader("treeSprite")->getByteCode());
  treeSpritesPso->setGeometryShader(m_shaderManager->getGeometryShader("treeSprite")->getByteCode());
  treeSpritesPso->setPixelShader(m_shaderManager->getPixelShader("treeSprite")->getByteCode());
  treeSpritesPso->setPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT);
  treeSpritesPso->setCullMode(D3D12_CULL_MODE_NONE);
  treeSpritesPso->finalize(nameTreeSpritesPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTreeSpritesPso] = std::move(treeSpritesPso);

  //
  // GEOMETRY SUBDIVIDE PSO
  //
  WString nameGeometrySubdividePso            = L"geometrySubdivide";
  std::unique_ptr<CD3D12GraphicPso> geometrySubdividePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  geometrySubdividePso->setVertexShader(m_shaderManager->getVertexShader("geometrySubdivide")->getByteCode());
  geometrySubdividePso->setGeometryShader(m_shaderManager->getGeometryShader("geometrySubdivide")->getByteCode());
  geometrySubdividePso->setPixelShader(m_shaderManager->getPixelShader("geometrySubdivide")->getByteCode());
  geometrySubdividePso->setCullMode(D3D12_CULL_MODE_BACK);
  geometrySubdividePso->finalize(nameGeometrySubdividePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameGeometrySubdividePso] = std::move(geometrySubdividePso);

  //
  // GEOMETRY SUBDIVIDE WIREFRAME PSO
  //
  WString nameGeometrySubdivideWireframePso            = L"geometrySubdivideWireFrame";
  std::unique_ptr<CD3D12GraphicPso> geometrySubdivideWireframePso = std::make_unique<CD3D12GraphicPso>(*geometrySubdividePso);
  geometrySubdivideWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  geometrySubdivideWireframePso->finalize(nameGeometrySubdivideWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameGeometrySubdivideWireframePso] = std::move(geometrySubdivideWireframePso);

  //
  // WAVES RENDER PSO
  //
  WString nameWavesRenderPso            = L"wavesRender";
  std::unique_ptr<CD3D12GraphicPso> wavesRenderPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTransparentPso));
  wavesRenderPso->setVertexShader(m_shaderManager->getVertexShader("waves")->getByteCode());
  wavesRenderPso->finalize(nameWavesRenderPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameWavesRenderPso] = std::move(wavesRenderPso);

  //
  // SKY PSO
  //
  WString nameSkyPso            = L"sky";
  std::unique_ptr<CD3D12GraphicPso> skyPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  skyPso->setCullMode(D3D12_CULL_MODE_NONE);
  skyPso->setDepthFunc(D3D12_COMPARISON_FUNC_LESS_EQUAL);
  skyPso->setVertexShader(m_shaderManager->getVertexShader("sky")->getByteCode());
  skyPso->setPixelShader(m_shaderManager->getPixelShader("sky")->getByteCode());
  skyPso->finalize(nameSkyPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameSkyPso] = std::move(skyPso);

  //
  // SKY WIREFRAME PSO
  //
  WString nameSkyWireframePso            = L"skyWireframe";
  std::unique_ptr<CD3D12GraphicPso> skyWireframePso = std::make_unique<CD3D12GraphicPso>(*skyPso);
  skyWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  skyWireframePso->finalize(nameSkyWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameSkyWireframePso] = std::move(skyWireframePso);

  //
  // COMPOSITE PSO
  //
  WString nameCompositePso            = L"composite";
  std::unique_ptr<CD3D12GraphicPso> compositePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  compositePso->setRootSignature(m_rootSignatureManager->getRootSignature(L"postProcess"));
  compositePso->setDepthStencilState(CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT));
  compositePso->setDepthEnable(false);
  compositePso->setDepthWriteMask(D3D12_DEPTH_WRITE_MASK_ZERO);
  compositePso->setDepthFunc(D3D12_COMPARISON_FUNC_ALWAYS);
  compositePso->setVertexShader(m_shaderManager->getVertexShader("composite")->getByteCode());
  compositePso->setPixelShader(m_shaderManager->getPixelShader("composite")->getByteCode());
  compositePso->finalize(nameCompositePso, nullptr); // No input layout for post-process.
  m_graphicPsos[nameCompositePso] = std::move(compositePso);

  //
  // TESSELLATION PSO
  //
  WString nameTessellationPso            = L"tessellation";
  std::unique_ptr<CD3D12GraphicPso> tessellationPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameOpaquePso));
  tessellationPso->setVertexShader(m_shaderManager->getVertexShader("tess")->getByteCode());
  tessellationPso->setHullShader(m_shaderManager->getHullShader("tess")->getByteCode());
  tessellationPso->setDomainShader(m_shaderManager->getDomainShader("tess")->getByteCode());
  tessellationPso->setPixelShader(m_shaderManager->getPixelShader("tess")->getByteCode());
  tessellationPso->setPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH);
  tessellationPso->finalize(nameTessellationPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationPso] = std::move(tessellationPso);

  //
  // TESSELLATION WIREFRAME PSO
  //
  WString nameTessellationWireframePso            = L"tessellationWireframe";
  std::unique_ptr<CD3D12GraphicPso> tessellationWireframePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationPso));
  tessellationWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  tessellationWireframePso->finalize(nameTessellationWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationWireframePso] = std::move(tessellationWireframePso);

  //
  // TESSELLATION FRACTIONAL ODD PSO
  //
  WString nameTessellationFracOddPso            = L"tessellationFracOdd";
  std::unique_ptr<CD3D12GraphicPso> tessellationFracOddPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationPso));
  tessellationFracOddPso->setVertexShader(m_shaderManager->getVertexShader("tessFracOdd")->getByteCode());
  tessellationFracOddPso->setHullShader(m_shaderManager->getHullShader("tessFracOdd")->getByteCode());
  tessellationFracOddPso->setDomainShader(m_shaderManager->getDomainShader("tessFracOdd")->getByteCode());
  tessellationFracOddPso->setPixelShader(m_shaderManager->getPixelShader("tessFracOdd")->getByteCode());
  tessellationFracOddPso->finalize(nameTessellationFracOddPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationFracOddPso] = std::move(tessellationFracOddPso);

  //
  // TESSELLATION FRACTIONAL ODD WIREFRAME PSO
  //
  WString nameTessellationFracOddWireframePso            = L"tessellationFracOddWireframe";
  std::unique_ptr<CD3D12GraphicPso> tessellationFracOddWireframePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationFracOddPso));
  tessellationFracOddWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  tessellationFracOddWireframePso->finalize(nameTessellationFracOddWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationFracOddWireframePso] = std::move(tessellationFracOddWireframePso);

  //
  // TESSELLATION FRACTIONAL EVEN PSO
  //
  WString nameTessellationFracEvenPso            = L"tessellationFracEven";
  std::unique_ptr<CD3D12GraphicPso> tessellationFracEvenPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationPso));
  tessellationFracEvenPso->setVertexShader(m_shaderManager->getVertexShader("tessFracEven")->getByteCode());
  tessellationFracEvenPso->setHullShader(m_shaderManager->getHullShader("tessFracEven")->getByteCode());
  tessellationFracEvenPso->setDomainShader(m_shaderManager->getDomainShader("tessFracEven")->getByteCode());
  tessellationFracEvenPso->setPixelShader(m_shaderManager->getPixelShader("tessFracEven")->getByteCode());
  tessellationFracEvenPso->finalize(nameTessellationFracEvenPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationFracEvenPso] = std::move(tessellationFracEvenPso);

  //
  // TESSELLATION FRACTIONAL EVEN WIREFRAME PSO
  //
  WString nameTessellationFracEvenWireframePso            = L"tessellationFracEvenWireframe";
  std::unique_ptr<CD3D12GraphicPso> tessellationFracEvenWireframePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationFracEvenPso));
  tessellationFracEvenWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  tessellationFracEvenWireframePso->finalize(nameTessellationFracEvenWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationFracEvenWireframePso] = std::move(tessellationFracEvenWireframePso);

  //
  // TESSELLATION POW2 PSO
  //
  WString nameTessellationPowPso            = L"tessellationPow";
  std::unique_ptr<CD3D12GraphicPso> tessellationPowPso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationPso));
  tessellationPowPso->setVertexShader(m_shaderManager->getVertexShader("tessPow")->getByteCode());
  tessellationPowPso->setHullShader(m_shaderManager->getHullShader("tessPow")->getByteCode());
  tessellationPowPso->setDomainShader(m_shaderManager->getDomainShader("tessPow")->getByteCode());
  tessellationPowPso->setPixelShader(m_shaderManager->getPixelShader("tessPow")->getByteCode());
  tessellationPowPso->finalize(nameTessellationPowPso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationPowPso] = std::move(tessellationPowPso);

  //
  // TESSELLATION POW2 WIREFRAME PSO
  //
  WString nameTessellationPowWireframePso            = L"tessellationPowWireframe";
  std::unique_ptr<CD3D12GraphicPso> tessellationPowWireframePso = std::make_unique<CD3D12GraphicPso>(*m_graphicPsos.at(nameTessellationPowPso));
  tessellationPowWireframePso->setFillMode(D3D12_FILL_MODE_WIREFRAME);
  tessellationPowWireframePso->finalize(nameTessellationPowWireframePso, m_inputLayoutManager->getStandardInputLayout());
  m_graphicPsos[nameTessellationPowWireframePso] = std::move(tessellationPowWireframePso);
}

void dx12::CD3D12PsoManager::buildComputePsos()
{
  //
  // PSO for horizontal blur
  //
  WString nameHorzBilateralPso            = L"horzBilateral";
  std::unique_ptr<CD3D12ComputePso> horzBilateralPso = std::make_unique<CD3D12ComputePso>(m_rootSignatureManager->getRootSignature(L"bilateral"));
  horzBilateralPso->setComputeShader(m_shaderManager->getComputeShader("horzBilateral")->getByteCode());
  horzBilateralPso->setPipelineStateFlags(D3D12_PIPELINE_STATE_FLAG_NONE);
  horzBilateralPso->finalize(nameHorzBilateralPso);
  m_computePsos[nameHorzBilateralPso] = std::move(horzBilateralPso);

  //
  // PSO for vertical blur
  //
  WString nameVertBilateralPso            = L"vertBilateral";
  std::unique_ptr<CD3D12ComputePso> vertBilateralPso = std::make_unique<CD3D12ComputePso>(m_rootSignatureManager->getRootSignature(L"bilateral"));
  vertBilateralPso->setComputeShader(m_shaderManager->getComputeShader("vertBilateral")->getByteCode());
  vertBilateralPso->setPipelineStateFlags(D3D12_PIPELINE_STATE_FLAG_NONE);
  vertBilateralPso->finalize(nameVertBilateralPso);
  m_computePsos[nameVertBilateralPso] = std::move(vertBilateralPso);

  //
  // PSO for sobel
  //
  WString nameSobelPso            = L"sobel";
  std::unique_ptr<CD3D12ComputePso> sobelPso = std::make_unique<CD3D12ComputePso>(m_rootSignatureManager->getRootSignature(L"postProcess"));
  sobelPso->setComputeShader(m_shaderManager->getComputeShader("sobel")->getByteCode());
  sobelPso->setPipelineStateFlags(D3D12_PIPELINE_STATE_FLAG_NONE);
  sobelPso->finalize(nameSobelPso);
  m_computePsos[nameSobelPso] = std::move(sobelPso);
}