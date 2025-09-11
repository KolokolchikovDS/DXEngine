export module Engine.Graphics.RHI.DX12.Pipeline.ShaderManager;
import Engine.Graphics.RHI.DX12.Pipeline.Shader;
import Engine.Foundation.CoreTypes;
import <memory>;


namespace dx12
{
  export class CD3D12ShaderManager
  {
  public:
    CD3D12ShaderManager();
    ~CD3D12ShaderManager();

    const CD3D12Shader* getVertexShader(const String& name) const;
    const CD3D12Shader* getPixelShader(const String& name) const;
    const CD3D12Shader* getComputeShader(const String& name) const;
    const CD3D12Shader* getGeometryShader(const String& name) const;
    const CD3D12Shader* getHullShader(const String& name) const;
    const CD3D12Shader* getDomainShader(const String& name) const;

  private:
    void buildShaders();
    void buildVertexShaders();
    void buildPixelShaders();
    void buildComputeShaders();
    void buildGeometryShaders();
    void buildHullShaders();
    void buildDomainShaders();
    bool checkContains(const HashMap<String, std::unique_ptr<CD3D12Shader>>& map, const String& name) const;

    HashMap<String, std::unique_ptr<CD3D12Shader>> m_vertexShaders;
    HashMap<String, std::unique_ptr<CD3D12Shader>> m_pixelShaders;
    HashMap<String, std::unique_ptr<CD3D12Shader>> m_computeShaders;
    HashMap<String, std::unique_ptr<CD3D12Shader>> m_geometryShaders;
    HashMap<String, std::unique_ptr<CD3D12Shader>> m_hullShaders;
    HashMap<String, std::unique_ptr<CD3D12Shader>> m_domainShaders;
    const WString m_shadersFolderPath = L"..\\Source\\Shaders\\";
    const String m_vsEntryPoint       = "VS";
    const String m_psEntryPoint       = "PS";
    const String m_gsEntryPoint       = "GS";
    const String m_hsEntryPoint       = "HS";
    const String m_dsEntryPoint       = "DS";
    const String m_vsTarget           = "vs_6_0";
    const String m_psTarget           = "ps_6_0";
    const String m_csTarget           = "cs_6_0";
    const String m_gsTarget           = "gs_6_0";
    const String m_hsTarget           = "hs_6_0";
    const String m_dsTarget           = "ds_6_0";
  };
}