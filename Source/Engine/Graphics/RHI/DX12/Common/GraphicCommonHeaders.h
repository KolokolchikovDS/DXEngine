#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include "D3D12CheckError.ixx"
#include <DirectXMath.h>
#include <DirectXColors.h>
#include "Logger.h"
#include <cassert>
#include <memory>
#include "GraphicCommonStructs.h"

#define D3D12_GPU_VIRTUAL_ADDRESS_NULL ((D3D12_GPU_VIRTUAL_ADDRESS)0)
#define D3D12_GPU_VIRTUAL_ADDRESS_UNKNOWN ((D3D12_GPU_VIRTUAL_ADDRESS) - 1)