module;
#include <Shared/EngineSettings.h>
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <cmath>
export module Engine.Foundation.AtmosphereModel;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;

namespace atmosphere
{
  namespace
  {
    constexpr float c_pi                 = 3.14159265358979323846f;
    constexpr float c_radiansPerDegree   = c_pi / 180.0f;
    constexpr float c_luminanceWeights[3] = {0.2126f, 0.7152f, 0.0722f};

    float rayleighDensity(float altitudeKm)
    {
      return std::exp(-altitudeKm / ATMOSPHERE_RAYLEIGH_SCALE_HEIGHT_KM);
    }

    float mieDensity(float altitudeKm)
    {
      return std::exp(-altitudeKm / ATMOSPHERE_MIE_SCALE_HEIGHT_KM);
    }

    float ozoneDensity(float altitudeKm)
    {
      return std::clamp(1.0f - std::abs(altitudeKm - ATMOSPHERE_OZONE_CENTER_KM) / ATMOSPHERE_OZONE_WIDTH_KM, 0.0f, 1.0f);
    }

    Vec3 extinction(float altitudeKm)
    {
      const float rayleigh = rayleighDensity(altitudeKm);
      const float mie      = mieDensity(altitudeKm);
      const float ozone    = ozoneDensity(altitudeKm);

      return Vec3{rayleigh * ATMOSPHERE_RAYLEIGH_SCATTERING_R + mie * (ATMOSPHERE_MIE_SCATTERING + ATMOSPHERE_MIE_ABSORPTION) +
                      ozone * ATMOSPHERE_OZONE_ABSORPTION_R,
                  rayleigh * ATMOSPHERE_RAYLEIGH_SCATTERING_G + mie * (ATMOSPHERE_MIE_SCATTERING + ATMOSPHERE_MIE_ABSORPTION) +
                      ozone * ATMOSPHERE_OZONE_ABSORPTION_G,
                  rayleigh * ATMOSPHERE_RAYLEIGH_SCATTERING_B + mie * (ATMOSPHERE_MIE_SCATTERING + ATMOSPHERE_MIE_ABSORPTION) +
                      ozone * ATMOSPHERE_OZONE_ABSORPTION_B};
    }

    // Distance to the nearest intersection with a sphere centred on the planet, or -1 when the
    // ray misses it (the same form as the shader helper, for a ray that starts straight above
    // the ground).
    float raySphereNearest(float radius, float zenithCosAngle, float sphereRadius)
    {
      const float quadraticB      = 2.0f * radius * zenithCosAngle;
      const float quadraticC      = radius * radius - sphereRadius * sphereRadius;
      const float discriminant    = quadraticB * quadraticB - 4.0f * quadraticC;
      if (discriminant < 0.0f)
        return -1.0f;

      const float root = std::sqrt(discriminant);
      const float near = (-quadraticB - root) * 0.5f;
      const float far  = (-quadraticB + root) * 0.5f;
      if (near < 0.0f && far < 0.0f)
        return -1.0f;
      return std::max(0.0f, near < 0.0f ? far : near);
    }

    // Mirror of integrateOpticalDepth in Atmosphere.hlsli: the same constants, the same sample
    // budget and the same exact difference steps, so the sun the CPU lights the scene with and
    // the sky the GPU draws cannot drift apart. The march starts just above the ground because a
    // ray leaving exactly on the ground radius is a tangent of the planet sphere, and the
    // intersection test reports a zero length path for it - the horizon would come out
    // completely transparent. The lookup tables dodge that by an accident of their texel
    // centres; here it has to be explicit.
    Vec3 opticalDepthToSpace(float altitudeKm, float zenithCosAngle)
    {
      const float viewHeight         = ATMOSPHERE_BOTTOM_RADIUS_KM + altitudeKm;
      const float groundDistance     = raySphereNearest(viewHeight, zenithCosAngle, ATMOSPHERE_BOTTOM_RADIUS_KM);
      const float atmosphereDistance = raySphereNearest(viewHeight, zenithCosAngle, ATMOSPHERE_TOP_RADIUS_KM);
      if (atmosphereDistance < 0.0f)
        return Vec3{0.0f, 0.0f, 0.0f};

      const float marchDistance =
          std::min(groundDistance >= 0.0f ? std::min(groundDistance, atmosphereDistance) : atmosphereDistance, ATMOSPHERE_MAX_DISTANCE_KM);

      // The sample heights come from the distance along the ray in full 3D, exactly like the
      // shader's version that feeds the sample position through the planet geometry: on a
      // grazing ray the planet curves away underneath, and a flat approximation would keep the
      // whole path inside the dense air (orders of magnitude of difference at the horizon).
      const float radius = ATMOSPHERE_BOTTOM_RADIUS_KM + altitudeKm;

      Vec3 accumulatedDepth{0.0f, 0.0f, 0.0f};
      float previousDistance = 0.0f;
      for (uint32 sample = 0; sample < ATMOSPHERE_TRANSMITTANCE_SAMPLES; ++sample)
      {
        const float distance =
            marchDistance * (static_cast<float>(sample) + ATMOSPHERE_SAMPLE_SEGMENT) / static_cast<float>(ATMOSPHERE_TRANSMITTANCE_SAMPLES);
        const float stepLength = distance - previousDistance;
        previousDistance       = distance;

        const float sampleRadius = std::sqrt(radius * radius + 2.0f * radius * zenithCosAngle * distance + distance * distance);
        accumulatedDepth += extinction(sampleRadius - ATMOSPHERE_BOTTOM_RADIUS_KM) * stepLength;
      }
      return accumulatedDepth;
    }
  }

  export struct SunPosition
  {
    float elevationDegrees = 0.0f;
    float azimuthDegrees   = 0.0f;
  };

  // Simple analytic day: the sun rises at SUN_RISE_AZIMUTH_DEGREES, peaks at
  // SUN_MAX_ELEVATION_DEGREES halfway between sunrise and sunset and sets 180 degrees around.
  // Times outside the day keep going smoothly into negative elevations (a proper night) instead
  // of pinning the sun to the horizon.
  export SunPosition sunPosition(float timeOfDayHours)
  {
    const float dayLength = std::max(SUN_SUNSET_HOUR - SUN_SUNRISE_HOUR, 0.001f);
    const float fraction  = (timeOfDayHours - SUN_SUNRISE_HOUR) / dayLength;

    SunPosition position;
    position.elevationDegrees = SUN_MAX_ELEVATION_DEGREES * std::sin(c_pi * fraction);
    position.azimuthDegrees   = SUN_RISE_AZIMUTH_DEGREES + 180.0f * fraction;
    return position;
  }

  // The light of the sun as the atmosphere delivers it to the ground: the transmittance toward
  // the sun scales the illuminance and colours it, which is what turns a setting sun red. The
  // directional light therefore cannot disagree with the sky that surrounds it.
  export SunData sunLight(SunPosition position, float topOfAtmosphereIlluminance)
  {
    const float elevation = position.elevationDegrees * c_radiansPerDegree;
    const float azimuth   = position.azimuthDegrees * c_radiansPerDegree;

    const Vec3 towardSun{
        std::cos(elevation) * std::sin(azimuth), std::sin(elevation), std::cos(elevation) * std::cos(azimuth)};

    // The planet itself is the last thing between the sun and the ground: once the sun is below
    // the horizon the direct light is gone, however short the march through the air would be.
    // Below the horizon the scene is lit by the sky alone, which is what twilight is.
    const float groundDistance =
        raySphereNearest(ATMOSPHERE_BOTTOM_RADIUS_KM + ATMOSPHERE_PLANET_RADIUS_OFFSET_KM, towardSun.y(), ATMOSPHERE_BOTTOM_RADIUS_KM);
    const bool sunAboveHorizon = groundDistance < 0.0f;

    const Vec3 opticalDepth = opticalDepthToSpace(ATMOSPHERE_PLANET_RADIUS_OFFSET_KM, towardSun.y());
    const Vec3 transmittance{std::exp(-opticalDepth.x()), std::exp(-opticalDepth.y()), std::exp(-opticalDepth.z())};

    const float luminance = transmittance.x() * c_luminanceWeights[0] + transmittance.y() * c_luminanceWeights[1] +
                            transmittance.z() * c_luminanceWeights[2];

    // Below the horizon the march already reports an optical depth of no return; the guard keeps
    // the colour from dividing by it.
    const bool sunVisible  = sunAboveHorizon && luminance > 1e-6f;
    const float intensity  = sunVisible ? topOfAtmosphereIlluminance * luminance : 0.0f;
    const Vec3 color       = sunVisible ? transmittance / luminance : Vec3{1.0f, 1.0f, 1.0f};

    SunData sun;
    // The frame stores the direction the light travels, the opposite of the direction toward it.
    sun.directionAndIntensity = Vec4{-towardSun.x(), -towardSun.y(), -towardSun.z(), intensity};
    sun.colorAndPadding       = Vec4{color.x() * SUN_COLOR_R, color.y() * SUN_COLOR_G, color.z() * SUN_COLOR_B, 0.0f};
    return sun;
  }

  // Transmittance of the atmosphere between the ground and a sun at the given elevation, the
  // quantity that scales and colours the directional light.
  export Vec3 transmittanceTowardSun(float elevationDegrees)
  {
    const Vec3 opticalDepth = opticalDepthToSpace(ATMOSPHERE_PLANET_RADIUS_OFFSET_KM, std::sin(elevationDegrees * c_radiansPerDegree));
    return Vec3{std::exp(-opticalDepth.x()), std::exp(-opticalDepth.y()), std::exp(-opticalDepth.z())};
  }
}
