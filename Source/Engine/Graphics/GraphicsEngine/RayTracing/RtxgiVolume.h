#pragma once

// The SDK's DDGI host headers declare their structures at file scope while their own pack helper
// reaches for them as rtxgi::, so they only compile when they are expanded inside that namespace.
// Types.h and Math.h are read first so that their guards keep them from expanding a second time in
// here. This header exists so an including module can pull them in with a single preprocessor
// directive: the global module fragment of a module may not contain declarations at all (MSVC C5202).

#ifndef RTXGI_COORDINATE_SYSTEM
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#endif

#include <rtxgi/Math.h>
#include <rtxgi/Types.h>

namespace rtxgi
{
#include <rtxgi/ddgi/DDGIRootConstants.h>
#include <rtxgi/ddgi/DDGIVolumeDescGPU.h>

// PackDDGIVolumeDescGPU() rounds its scroll offsets with abs() and, expanded in here, that call binds
// to rtxgi::abs - a declaration the SDK never defines. This is that definition; it is referenced from
// the one function and nothing else in the SDK asks for it.
inline int abs(int value)
{
  return value < 0 ? -value : value;
}
}
