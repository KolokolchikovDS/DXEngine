#pragma once
#include "GraphicCommonHeaders.h"

class CD3D12CommandList;

class ScissorRect
{
private:
    D3D12_RECT mRect;

public:
    ScissorRect(UINT left, UINT top, UINT right, UINT bottom);

    void Set(UINT left, UINT top, UINT right, UINT bottom);
    void Set(const D3D12_RECT& rect);

    [[nodiscard]] const D3D12_RECT& GetScissorRect() const noexcept { return mRect; }
    [[nodiscard]] D3D12_RECT& GetScissorRect() noexcept { return mRect; }

    void SetToPipeline(CD3D12CommandList* commandList) const;
};