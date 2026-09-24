#pragma once

// Pbr.hlsli — вся математика PBR в виде именованных функций с пояснениями.
// MeshletDraw.hlsl только вызывает эти функции и не содержит прямых расчётов света.
// Порядок подключения в .hlsl: SharedRenderTypes.h, SharedConstants.h, Utils.hlsli,
// затем ml.hlsli с определённым ML_NAMESPACE, затем этот файл.
// Зависимости: GpuMaterialData/SunData/LightData, MAX_LIGHTS, LIGHT_TYPE_SPOT,
// RENDER_MODE_NIGHT, the ENVIRONMENT_* settings from EngineSettings.h, ml::BRDF from ml.hlsli.
// Глобальные буферы не используются: данные кадра передаются параметрами,
// сэмплирование текстур остаётся в .hlsl (там же ветвления по флагам материала).

// Материал в форме для BRDF: диффузный цвет и F0 вместо baseColor/metalness.
// transmitted — цвет, которым тонируется прошедший сквозь поверхность свет
// (KHR_materials_transmission), transmission — его доля; из альбедо диффуза эта доля уже вычтена.
struct PbrMaterial
{
  float3 albedo;
  float3 transmitted;
  float3 rf0;
  float linearRoughness;
  float transmission;
  float clearcoat;          // KHR_materials_clearcoat: доля коата поверх базы
  float clearcoatRoughness; // шероховатость коата
  float3 sheenColor;        // KHR_materials_sheen: цвет слоя ворса (0 = слой выключен)
  float sheenRoughness;     // шероховатость ворса
  float anisotropy;         // KHR_materials_anisotropy: сила (0 = изотропно)
  float3 anisotropicTangent;   // ось растяжения блика в мире
  float3 anisotropicBitangent; // и перпендикуляр к ней в плоскости поверхности
};

// Прямые объявления: поиск кастера используется раньше определения.
float calcSpotShadowFactor(float3 posW, float3 normal, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler);
float calcPointShadowFactor(float3 posW, float3 normal, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler);
float calcLocalShadowFactor(
    uint lightIndex,
    float3 posW,
    float3 normal,
    LocalShadowCaster localCasters[MAX_LOCAL_SHADOW_CASTERS],
    uint localCasterCount,
    Texture2D<float> localShadowAtlas,
    SamplerComparisonState shadowSampler);

// Перевод baseColor/metalness/roughness в albedo и F0.
// Диэлектрический F0 выводится из IOR (0.04 при 1.5) и масштабируется
// факторами и текстурами KHR_materials_specular; металлы отражают базовым цветом.
// transmission (KHR_materials_transmission) переносит часть диффуза в прошедший свет: металлы
// поглощают его целиком, поэтому доля ещё раз умножается на (1 - metalness).
PbrMaterial resolvePbrMaterial(GpuMaterialData material, float3 baseColor, float4 mrSample, float specular, float3 specularColor,
                               float transmission, float clearcoat, float clearcoatRoughness, float3 sheenColor, float sheenRoughness,
                               float anisotropy, float3 anisotropicTangent, float3 anisotropicBitangent)
{
  const bool hasMR = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS) != 0;

  float roughness = material.metallicRoughnessFactor.y;
  float metalness = material.metallicRoughnessFactor.x;
  float iorF0 = pow(saturate((material.ior - 1.0f) / (material.ior + 1.0f)), 2.0f);
  // KHR_materials_specular: strength = factor (specularColorFactor.a) * specular texture alpha,
  // F0 color = factor (rgb) * specular color texture (sRGB decoded).
  float3 dielectricRf0 = iorF0 * material.specularColorFactor.rgb * specularColor
      * material.specularColorFactor.a * specular;

  if (hasMR)
  {
    if (material.flags & MATERIAL_FLAG_SPEC_GLOSS)
    {
      dielectricRf0 = mrSample.rgb;
      // KHR_materials_pbrSpecularGlossiness: glossiness is factor x texture. The importer stores
      // 1 - glossinessFactor in metallicRoughnessFactor.y (the same slot that carries it alone on
      // the no-texture path), so without this the textured material renders smoother than authored.
      const float glossiness = saturate((1.0f - material.metallicRoughnessFactor.y) * mrSample.a);
      roughness              = 1.0f - glossiness;
    }
    else
    {
      roughness = mrSample.g * material.metallicRoughnessFactor.y;
      metalness = mrSample.b * material.metallicRoughnessFactor.x;
    }
  }

  PbrMaterial params;
  const float3 surfaceColor = baseColor * saturate(1.0f - metalness);
  params.transmitted     = surfaceColor;
  params.transmission    = transmission * saturate(1.0f - metalness);
  params.albedo          = surfaceColor * (1.0f - params.transmission);
  params.rf0             = lerp(dielectricRf0, baseColor, metalness);
  // ml::BRDF ждет perceptual roughness напрямую (см. ml.hlsli: "linearRoughness = sqrt(roughness-alpha)"),
  // а glTF roughness уже perceptual — без дополнительного sqrt. Иначе гладкие поверхности
  // становятся шершавыми и семплируют слишком блюрный мип IBL.
  params.linearRoughness = saturate(roughness);
  params.clearcoat          = saturate(clearcoat);
  params.clearcoatRoughness = saturate(clearcoatRoughness);
  params.sheenColor         = max(sheenColor, 0.0f);
  params.sheenRoughness     = saturate(sheenRoughness);
  params.anisotropy          = saturate(anisotropy);
  params.anisotropicTangent  = anisotropicTangent;
  params.anisotropicBitangent = anisotropicBitangent;
  return params;
}

// Toksvig specular anti-aliasing (Toksvig/St-Amour 2005, Kaplanyan 2016): a pixel footprint covers
// a range of normals, so the NDF lobe must be at least as wide as that range. Without this a
// one-pixel curvature step (cylinder limb, hard wall edge) turns into a hard 1px fresnel rim,
// because the split-sum and the distribution term see NdotV jump 0.3 -> 0.05 across one pixel.
// The variance comes from the screen-space normal derivatives; with zero variance this is
// the identity. Each lobe filters against the normal it actually shades with.
float filterRoughnessToksvig(float perceptualRoughness, float3 normal)
{
  const float3 normalDx = ddx(normal);
  const float3 normalDy = ddy(normal);
  const float variance  = max(dot(normalDx, normalDx), dot(normalDy, normalDy));

  // ml::BRDF takes perceptual roughness and squares it internally (alpha = roughness^2), so the
  // filtering happens in alpha space: filteredAlpha = sqrt(alpha^2 + variance), back to perceptual.
  const float alpha         = perceptualRoughness * perceptualRoughness;
  const float filteredAlpha = sqrt(alpha * alpha + variance);
  return sqrt(saturate(filteredAlpha));
}

// ---------- KHR_materials_sheen (слой ворса) ----------
// Ткань/бархат: узкие цилиндры вдоль нормали, свет от них даёт «пушок» на скользящих углах.
// Распределение и видимость — Charlie (Conty и Kulla), ровно как в разделе Implementation Notes
// спеки: r = sheenRoughness^2 и полиномы lambda.

float sheenDistributionCharlie(float nDotH, float alphaG)
{
  const float invR   = 1.0f / max(alphaG, 1.0e-6f);
  const float cos2h  = nDotH * nDotH;
  const float sin2h  = max(1.0f - cos2h, 0.0f);

  return (2.0f + invR) * pow(sin2h, invR * 0.5f) / (2.0f * 3.14159265f);
}

float sheenLambdaCharlie(float cosTheta, float alphaG)
{
  const float oneMinusAlphaSq = (1.0f - alphaG) * (1.0f - alphaG);
  const float a = lerp(21.5473f, 25.3245f, oneMinusAlphaSq);
  const float b = lerp(3.82987f, 3.32435f, oneMinusAlphaSq);
  const float c = lerp(0.19823f, 0.16801f, oneMinusAlphaSq);
  const float d = lerp(-1.97760f, -1.27393f, oneMinusAlphaSq);
  const float e = lerp(-4.32054f, -4.85967f, oneMinusAlphaSq);

  return a / (1.0f + b * pow(cosTheta, c)) + d * cosTheta + e;
}

// Направленное альбедо слоя E(NoV, sheenRoughness): интеграл D * Vis * (N.L) по полусфере. Посчитан
// численно по формулам выше и зашит таблицей — он нужен для albedo-scaling базы (спека), иначе слой
// добавляет энергию. Строки — sheenRoughness 0.1/0.3/0.5/0.7/1.0, столбцы — NoV 0..1.
static const float c_sheenAlbedo[5][12] =
{
  { 1.909f, 1.058f, 0.556f, 0.163f, 0.047f, 0.013f, 0.003f, 0.001f, 0.000f, 0.000f, 0.000f, 0.000f },
  { 0.876f, 0.744f, 0.577f, 0.353f, 0.216f, 0.130f, 0.076f, 0.042f, 0.022f, 0.010f, 0.004f, 0.001f },
  { 0.693f, 0.679f, 0.566f, 0.420f, 0.321f, 0.247f, 0.188f, 0.142f, 0.105f, 0.074f, 0.049f, 0.027f },
  { 0.782f, 0.758f, 0.664f, 0.536f, 0.443f, 0.368f, 0.305f, 0.252f, 0.209f, 0.171f, 0.137f, 0.106f },
  { 0.896f, 0.827f, 0.720f, 0.584f, 0.491f, 0.417f, 0.356f, 0.306f, 0.264f, 0.228f, 0.194f, 0.163f },
};

float sheenDirectionalAlbedo(float nDotV, float sheenRoughness)
{
  const float x = saturate(nDotV) * 11.0f;
  const float y = saturate((max(sheenRoughness, 0.1f) - 0.1f) / 0.9f) * 4.0f;
  const int   x0 = min((int)x, 10);
  const int   y0 = min((int)y, 3);
  const float fx = x - (float)x0;
  const float fy = y - (float)y0;

  const float top    = lerp(c_sheenAlbedo[y0][x0], c_sheenAlbedo[y0][x0 + 1], fx);
  const float bottom = lerp(c_sheenAlbedo[y0 + 1][x0], c_sheenAlbedo[y0 + 1][x0 + 1], fx);

  return saturate(lerp(top, bottom, fy));
}

float sheenMaxComponent(float3 color)
{
  return max(color.x, max(color.y, color.z));
}

// Отклик слоя ворса на один источник: sheenColor * D * Vis. Ненулевой цвет — условие работы слоя
// (правило спеки), поэтому нулевой sheenColor даёт ровно ноль и весь дальнейший код пропускается.
float3 evaluateSheenBrdf(PbrMaterial material, float3 normal, float3 lightDir, float3 viewDir)
{
  if (sheenMaxComponent(material.sheenColor) <= 0.0f)
    return 0.0f;

  const float alphaG = material.sheenRoughness * material.sheenRoughness;
  const float3 halfVector = normalize(lightDir + viewDir);
  const float nDotL = saturate(dot(normal, lightDir));
  const float nDotV = saturate(dot(normal, viewDir)) + 1.0e-5f;
  const float nDotH = saturate(dot(normal, halfVector));

  const float distribution = sheenDistributionCharlie(nDotH, alphaG);
  const float lambdaV = abs(nDotV) < 0.5f ? exp(sheenLambdaCharlie(nDotV, alphaG))
                                           : exp(2.0f * sheenLambdaCharlie(0.5f, alphaG) - sheenLambdaCharlie(1.0f - nDotV, alphaG));
  const float lambdaL = abs(nDotL) < 0.5f ? exp(sheenLambdaCharlie(nDotL, alphaG))
                                           : exp(2.0f * sheenLambdaCharlie(0.5f, alphaG) - sheenLambdaCharlie(1.0f - nDotL, alphaG));
  const float visibility = 1.0f / max((1.0f + lambdaV + lambdaL) * (4.0f * max(nDotV, 1.0e-5f) * max(nDotL, 1.0e-5f)), 1.0e-6f);

  return material.sheenColor * distribution * visibility * nDotL;
}

// Коат (KHR_materials_clearcoat) — диэлектрический слой с фиксированным F0 0.04 над базой:
// часть света он отражает сам (френель по углу взгляда), остаток пропускает дальше, поэтому база
// затеняется множителем (1 - F * clearcoat).
float calcClearcoatFresnel(float3 normal, float3 viewDir)
{
  const float coatF0 = 0.04f;
  return coatF0 + (1.0f - coatF0) * pow(1.0f - saturate(dot(normal, viewDir)), 5.0f);
}

// ---------- KHR_materials_anisotropy ----------
// Тот же GGX, но с разными at/ab по двум осям касательной плоскости: блик вытягивается вдоль оси
// анизотропии. Формулы D и V и замена средней шероховатости — из раздела Implementation Notes спеки;
// f90 = 1, как и у изотропного пути (у нас нет KHR_materials_specular с f90).
float3 calcAnisotropicSpecular(PbrMaterial material, float3 normal, float3 lightDir, float3 viewDir)
{
  const float3 halfVector = normalize(lightDir + viewDir);
  const float nDotL = saturate(dot(normal, lightDir));
  const float nDotV = saturate(dot(normal, viewDir)) + 1.0e-5f;
  const float nDotH = saturate(dot(normal, halfVector));
  const float vDotH = saturate(dot(viewDir, halfVector));

  const float at = max(material.linearRoughness * (1.0f + material.anisotropy), 1.0e-3f);
  const float ab = max(material.linearRoughness * (1.0f - material.anisotropy), 1.0e-3f);

  const float3 anisotropyTangent = material.anisotropicTangent;
  const float3 anisotropyBitangent = material.anisotropicBitangent;
  const float tDotH = dot(anisotropyTangent, halfVector);
  const float bDotH = dot(anisotropyBitangent, halfVector);
  const float tDotV = dot(anisotropyTangent, viewDir);
  const float bDotV = dot(anisotropyBitangent, viewDir);
  const float tDotL = dot(anisotropyTangent, lightDir);
  const float bDotL = dot(anisotropyBitangent, lightDir);

  const float a2 = at * ab;
  const float3 distributionVector = float3(ab * tDotH, at * bDotH, a2 * nDotH);
  const float w2 = a2 / max(dot(distributionVector, distributionVector), 1.0e-8f);
  const float distribution = a2 * w2 * w2 / 3.14159265f;

  const float ggxV = nDotL * length(float3(at * tDotV, ab * bDotV, nDotV));
  const float ggxL = nDotV * length(float3(at * tDotL, ab * bDotL, nDotL));
  const float visibility = min(0.5f / max(ggxV + ggxL, 1.0e-6f), 1.0f);

  return ml::BRDF::FresnelTerm(material.rf0, vDotH) * visibility * distribution * nDotL;
}

// Отклик поверхности на один источник: база (диффуз плюс зеркало) под ослаблением коатом плюс
// зеркальный отклик самого коата со своей шероховатостью и своей нормалью.
// У коата нет диффузной части, поэтому coatDiffuse не используется.
void evaluatePbrLayers(PbrMaterial material, float3 normal, float3 coatNormal, float3 lightDir, float3 viewDir,
                       out float3 diffuse, out float3 specular)
{
  float3 baseDiffuse;
  float3 baseSpecular;
  ml::BRDF::DirectLighting(normal, lightDir, viewDir, material.rf0, material.linearRoughness, baseDiffuse, baseSpecular);
  if (material.anisotropy > 0.0f)
    baseSpecular = calcAnisotropicSpecular(material, normal, lightDir, viewDir);

  // KHR_materials_sheen: слой ворса добавляет свой отклик, а база под ним гаснет на долю унесённой
  // энергии (albedo-scaling из спеки). Нулевой sheenColor отключает слой целиком.
  const float sheenAlbedo = sheenDirectionalAlbedo(saturate(dot(normal, viewDir)), material.sheenRoughness);
  const float sheenScale  = 1.0f - sheenMaxComponent(material.sheenColor) * sheenAlbedo;

  diffuse  = baseDiffuse * sheenScale;
  specular = baseSpecular * sheenScale + evaluateSheenBrdf(material, normal, lightDir, viewDir);

  if (material.clearcoat <= 0.0f)
    return;

  const float3 coatF0 = 0.04f;
  float3 coatDiffuse;
  float3 coatSpecular;
  ml::BRDF::DirectLighting(coatNormal, lightDir, viewDir, coatF0, material.clearcoatRoughness, coatDiffuse, coatSpecular);

  // Коат лежит поверх ворса, значит гасит и его (спека: clearcoat поверх sheen).
  const float3 attenuation = 1.0f - calcClearcoatFresnel(normal, viewDir) * material.clearcoat;
  diffuse  = diffuse * attenuation;
  specular = specular * attenuation + coatSpecular * material.clearcoat;
}

// Направление на солнце: в SunData хранится направление распространения света.
float3 calcSunDirection(SunData sun)
{
  return -normalize(sun.directionAndIntensity.xyz);
}

// Прямой свет солнца (направленный источник, без затухания).
// Тени — множителем видимости из shadow map (1 = освещено).
float3 calcSunDirect(PbrMaterial material, float3 normal, float3 coatNormal, float3 viewDir, SunData sun, float sunShadowFactor)
{
  float3 lightDir = calcSunDirection(sun);

  float3 cDiff;
  float3 cSpec;
  evaluatePbrLayers(material, normal, coatNormal, lightDir, viewDir, cDiff, cSpec);

  return (cDiff * material.albedo + cSpec) * sun.colorAndPadding.xyz * sun.directionAndIntensity.w * sunShadowFactor;
}

// The specular half of the sun's direct term on its own. The resampled direct light of the ray traced
// path carries what a light sample scatters *diffusely* - a reservoir holds the light's radiance over
// the surface's plane, where a mirror-like lobe has no area to sample - so the path adds the sun's
// specular back next to it (see the direct term in Surface.hlsli). The raster paths take both halves
// from calcSunDirect and never call this.
float3 calcSunSpecular(PbrMaterial material, float3 normal, float3 coatNormal, float3 viewDir, SunData sun, float sunShadowFactor)
{
  float3 cDiff;
  float3 cSpec;
  evaluatePbrLayers(material, normal, coatNormal, calcSunDirection(sun), viewDir, cDiff, cSpec);

  return cSpec * sun.colorAndPadding.xyz * sun.directionAndIntensity.w * sunShadowFactor;
}

// Один локальный источник (point/spot): BRDF + затухание 1/(1+d^2),
// жёсткая отсечка по range, конус для спотов. Вне range вклада нет.
// Тени — множителем видимости из атласа (1 = освещено).
float3 calcSinglePunctualDirect(
    PbrMaterial material,
    float3 normal,
    float3 coatNormal,
    float3 viewDir,
    float3 posW,
    LightData light,
    uint lightIndex,
    LocalShadowCaster localCasters[MAX_LOCAL_SHADOW_CASTERS],
    uint localCasterCount,
    Texture2D<float> localShadowAtlas,
    SamplerComparisonState shadowSampler)
{
  float3 toLight = light.positionAndRange.xyz - posW;
  float dist     = length(toLight);
  if (light.positionAndRange.w > 0.0f && dist > light.positionAndRange.w)
    return 0.0f;
  float3 lightDir = toLight / max(dist, 1e-4f);
  float atten     = 1.0f / (1.0f + dist * dist);

  // Smooth windowing to zero at the range instead of a hard cut: the cutoff draws a visible ring
  // where the light stops, and every unshadowed fixture would stamp one on the street. Exact below
  // 70% of the range, C1-smooth fade over the last 30%.
  if (light.positionAndRange.w > 0.0f)
    atten *= 1.0f - smoothstep(0.7f, 1.0f, dist / light.positionAndRange.w);

  if (asuint(light.typeAndAngles.y) == LIGHT_TYPE_SPOT)
  {
    float cosAng = dot(-lightDir, normalize(light.directionAndIntensity.xyz));
    float inner  = cos(light.colorAndAngles.w);
    float outer  = cos(light.typeAndAngles.x);
    atten *= saturate((cosAng - outer) / max(inner - outer, 1e-4f));
  }

  float3 cDiff;
  float3 cSpec;
  evaluatePbrLayers(material, normal, coatNormal, lightDir, viewDir, cDiff, cSpec);

  float shadow = calcLocalShadowFactor(lightIndex, posW, normal, localCasters, localCasterCount, localShadowAtlas, shadowSampler);
  return (cDiff * material.albedo + cSpec) * light.colorAndAngles.rgb * light.directionAndIntensity.w * atten * shadow;
}

// Сумма всех локальных источников кадра.
float3 calcLocalDirect(
    PbrMaterial material,
    float3 normal,
    float3 coatNormal,
    float3 viewDir,
    float3 posW,
    LightData lights[MAX_LIGHTS],
    uint lightCount,
    LocalShadowCaster localCasters[MAX_LOCAL_SHADOW_CASTERS],
    uint localCasterCount,
    Texture2D<float> localShadowAtlas,
    SamplerComparisonState shadowSampler)
{
  float3 color = 0.0f;
  for (uint lightIndex = 0; lightIndex < lightCount; ++lightIndex)
  {
    color += calcSinglePunctualDirect(
        material, normal, coatNormal, viewDir, posW, lights[lightIndex], lightIndex, localCasters, localCasterCount,
        localShadowAtlas, shadowSampler);
  }
  return color;
}

// Выбор прямых источников по режиму: LIT — только солнце, NIGHT — только локальные.
float3 calcDirectLighting(
    PbrMaterial material,
    float3 normal,
    float3 coatNormal,
    float3 viewDir,
    float3 posW,
    SunData sun,
    LightData lights[MAX_LIGHTS],
    uint lightCount,
    uint renderMode,
    float sunShadowFactor,
    LocalShadowCaster localCasters[MAX_LOCAL_SHADOW_CASTERS],
    uint localCasterCount,
    Texture2D<float> localShadowAtlas,
    SamplerComparisonState shadowSampler)
{
  if (renderMode == RENDER_MODE_NIGHT)
    return calcLocalDirect(material, normal, coatNormal, viewDir, posW, lights, lightCount, localCasters, localCasterCount, localShadowAtlas, shadowSampler);
  return calcSunDirect(material, normal, coatNormal, viewDir, sun, sunShadowFactor);
}

// Atlas tiles abut with no padding while the comparison sampler filters: shrink the tile rect for
// the lookup so neither the hardware 2x2 nor the shader 3x3 PCF kernel straddles into the neighbour
// tile and draws its depths as cut-off streaks. Both atlases are 2048^2 (SHADOW_MAP_SIZE and
// LOCAL_SHADOW_ATLAS_SIZE agree), so one inset serves every tile.
float2 insetShadowTileUv(float4 tileRect, float2 tileUv)
{
  const float inset = SHADOW_TILE_INSET_TEXELS / float(LOCAL_SHADOW_ATLAS_SIZE);
  return tileRect.xy + inset + tileUv * (tileRect.zw - 2.0f * inset);
}

// One cascade tile: normal-biased project, PCF 3x3.
// Outside the tile or behind the light -> lit (1).
float sampleSunCascade(
    float3 posW,
    float3 normal,
    SunCascadeData cascade,
    Texture2D<float> shadowAtlas,
    SamplerComparisonState shadowSampler)
{
  float3 biasedPos = posW + normal * cascade.texelWorld * SHADOW_NORMAL_BIAS_SCALE;

  float4 shadowPos = mul(float4(biasedPos, 1.0f), cascade.viewProj);
  if (shadowPos.w <= 0.0f)
    return 1.0f;

  float3 ndc    = shadowPos.xyz / shadowPos.w;
  float2 tileUv = float2(ndc.x * 0.5f + 0.5f, 0.5f - ndc.y * 0.5f);
  if (any(tileUv < 0.0f) || any(tileUv > 1.0f))
    return 1.0f;

  float2 uv          = insetShadowTileUv(cascade.atlasRect, tileUv);
  float depth        = saturate(ndc.z) - cascade.bias;
  float visibility = 0.0f;
  for (int tapY = -1; tapY <= 1; ++tapY)
  {
    for (int tapX = -1; tapX <= 1; ++tapX)
      visibility += shadowAtlas.SampleCmp(shadowSampler, uv, depth, int2(tapX, tapY));
  }
  return visibility / 9.0f;
}

// CSM visibility: cascade select by linear view depth, blend band at borders.
// Beyond coverage or with no cascades -> lit (1).
float calcSunShadowFactor(
    float3 posW,
    float3 normal,
    float viewZ,
    SunCascadeData sunCascades[SUN_CASCADE_COUNT],
    uint cascadeCount,
    Texture2D<float> shadowAtlas,
    SamplerComparisonState shadowSampler)
{
  if (cascadeCount == 0)
    return 1.0f;

  uint cascadeIndex = cascadeCount - 1;
  for (uint index = 0; index < cascadeCount; ++index)
  {
    if (viewZ <= sunCascades[index].splitFar)
    {
      cascadeIndex = index;
      break;
    }
  }

  float shadow = sampleSunCascade(posW, normal, sunCascades[cascadeIndex], shadowAtlas, shadowSampler);

  if (cascadeIndex + 1 < cascadeCount)
  {
    float blendStart = sunCascades[cascadeIndex].splitFar - SHADOW_CASCADE_BLEND;
    if (viewZ > blendStart)
    {
      float nextShadow = sampleSunCascade(posW, normal, sunCascades[cascadeIndex + 1], shadowAtlas, shadowSampler);
      shadow           = lerp(shadow, nextShadow, smoothstep(blendStart, sunCascades[cascadeIndex].splitFar, viewZ));
    }
  }
  return shadow;
}

// Спот по атласу: проекция в пространство света, PCF 3x3 внутри тайла.
// Вне конуса/тайла и дальше far — освещено (1).
float calcSpotShadowFactor(float3 posW, float3 normal, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler)
{
  const float3 biasedPos = posW + normal * LOCAL_SHADOW_NORMAL_BIAS;
  float4 shadowPos = mul(float4(biasedPos, 1.0f), caster.viewProj);
  if (shadowPos.w <= 0.0f)
    return 1.0f;

  float3 ndc    = shadowPos.xyz / shadowPos.w;
  float2 tileUv = float2(ndc.x * 0.5f + 0.5f, 0.5f - ndc.y * 0.5f);
  if (any(tileUv < 0.0f) || any(tileUv > 1.0f))
    return 1.0f;

  float4 rect  = caster.atlasRect[0];
  float2 uv    = insetShadowTileUv(rect, tileUv);
  float depth  = saturate(ndc.z) - caster.params.y;
  float visibility = 0.0f;
  for (int tapY = -1; tapY <= 1; ++tapY)
  {
    for (int tapX = -1; tapX <= 1; ++tapX)
      visibility += shadowAtlas.SampleCmp(shadowSampler, uv, depth, int2(tapX, tapY));
  }
  return visibility / 9.0f;
}

// Точечный свет по атласу (dual-paraboloid): направление складывается в +Z
// полусферу, глубина линейная (dist * invFar). Один тэпсел, без PCF.
// Y зеркалится под ориентацию рендера. Вне far — освещено (1).
float calcPointShadowFactor(float3 posW, float3 normal, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler)
{
  float3 rel   = (posW + normal * LOCAL_SHADOW_NORMAL_BIAS) - caster.lightPos.xyz;
  float dist   = length(rel);
  float depth  = dist * caster.lightPos.w;
  if (depth >= 1.0f)
    return 1.0f;

  float3 dir   = rel / max(dist, 1e-4f);
  bool front   = dir.z >= 0.0f;
  float denom  = (front ? dir.z : -dir.z) + 1.0f;
  float2 parabUv = float2(dir.x, -dir.y) / denom * 0.5f + 0.5f;

  float4 rect = front ? caster.atlasRect[0] : caster.atlasRect[1];
  float2 uv   = insetShadowTileUv(rect, parabUv);
  return shadowAtlas.SampleCmp(shadowSampler, uv, depth - caster.params.y);
}

// Видимость локального света: поиск своего кастера коротким uniform-циклом.
// Без кастера (вне бюджета) — освещено (1).
float calcLocalShadowFactor(
    uint lightIndex,
    float3 posW,
    float3 normal,
    LocalShadowCaster localCasters[MAX_LOCAL_SHADOW_CASTERS],
    uint localCasterCount,
    Texture2D<float> localShadowAtlas,
    SamplerComparisonState shadowSampler)
{
  for (uint slot = 0; slot < localCasterCount; ++slot)
  {
    // NOTE (DXC 1.8, -O0): no named struct copy from the array parameter here.
    // A `LocalShadowCaster caster = localCasters[slot]` temporary forwarded to
    // the callees below crashes the compiler (llvm::cast); direct indexing is fine.
    if ((uint)localCasters[slot].params.z != lightIndex)
      continue;
    if ((uint)localCasters[slot].params.x == LOCAL_SHADOW_FACE_SPOT)
      return calcSpotShadowFactor(posW, normal, localCasters[slot], localShadowAtlas, shadowSampler);
    return calcPointShadowFactor(posW, normal, localCasters[slot], localShadowAtlas, shadowSampler);
  }
  return 1.0f;
}

// Split-sum для окружения (аналитический BRDF-LUT): масштабирует отражение
// по F0, углу и шероховатости. Реализация — ml::BRDF::EnvironmentTerm_Rtg
// ("Ray Tracing Gems", глава 32): она выведена под GGX VNDF и аппроксимацию
// Шлика, то есть под ту же модель, что и наш префильтр (importanceSampleGgx).
// Ross-вариант библиотеки на скользящих углах завышает примерно вдвое (для
// roughness 0.25, F0 0.04: 0.75 против 0.41), и это давало белые кромки по
// силуэтам и рёбрам: единственный свет там — отражение неба по Френелю.
float3 evaluateEnvironmentSplitSum(float3 rf0, float viewAngleCos, float linearRoughness)
{
  return ml::BRDF::EnvironmentTerm_Rtg(rf0, viewAngleCos, linearRoughness) * ml::BRDF::FresnelTerm_Shadowing(rf0);
}

// Полный image-based ambient: диффуз от irradiance плюс зеркальный от префильтра.
// AO действует на обе части; металлы получают ambient через F0 (albedo у них ноль).
// Baked environment cubemaps: the irradiance cube holds the cosine convolution (E / PI), the
// radiance chain one prefiltered level per roughness step. The caller owns the bindings.
float3 sampleEnvironmentSpecular(TextureCube<float4> radiance, SamplerState linearClamp, float3 reflectDir, float linearRoughness)
{
  const float mip = saturate(linearRoughness) * float(ENVIRONMENT_CUBE_MIPS - 1);
  return radiance.SampleLevel(linearClamp, reflectDir, mip).rgb;
}

float3 sampleEnvironmentIrradiance(TextureCube<float4> irradiance, SamplerState linearClamp, float3 normal)
{
  return irradiance.SampleLevel(linearClamp, normal, 0.0f).rgb;
}

// Specular reflectance in the form the denoiser's guide wants it (the environment BRDF term of the
// ray tracing gems, chapter 32, as the DLSS ray reconstruction guide prescribes it): the raw F0 of
// the material plus the view and roughness dependent shaping, not the mirror term on its own. The
// guide is linear, roughness enters squared (alpha) and the view angle comes from the shading normal.
float3 calcSpecularAlbedoGuide(float3 specularColor, float roughness, float viewAngleCos)
{
  const float  alpha = roughness * roughness;
  const float  noV   = abs(viewAngleCos);
  const float4 x     = float4(1.0f, noV, noV * noV, noV * noV * noV);
  const float4 y     = float4(1.0f, alpha, alpha * alpha, alpha * alpha * alpha);

  const float2x2 m1 = float2x2(0.99044f, -1.28514f, 1.29678f, -0.755907f);
  const float3x3 m2 = float3x3(1.0f, 2.92338f, 59.4188f, 20.3225f, -27.0302f, 222.592f, 121.563f, 626.13f, 316.627f);
  const float2x2 m3 = float2x2(0.0365463f, 3.32707f, 9.0632f, -9.04756f);
  const float3x3 m4 = float3x3(1.0f, 3.59685f, -1.36772f, 9.04401f, -16.3174f, 9.22949f, 5.56589f, 19.7886f, -20.2123f);

  float bias  = dot(mul(m1, x.xy), y.xy) * rcp(dot(mul(m2, x.xyw), y.xyw));
  float scale = dot(mul(m3, x.xy), y.xy) * rcp(dot(mul(m4, x.xzw), y.xyw));
  bias *= saturate(specularColor.g * 50.0f);
  return mad(specularColor, max(0.0f, scale), max(0.0f, bias));
}

// tracedDiffuse: what the traced indirect light adds to the environment's own diffuse irradiance. The
// probe volume stands in for the cube's irradiance where it covers the scene, so its caller hands in
// the difference between the two sources rather than a second ambient: everything the ambient already
// carries - the sheen layer's share, the coat's attenuation, the AO, the night scale of the caller -
// then applies to the traced light exactly as it applies to the cube's. Zero (the default, and what
// the forward path passes) leaves the term as it was.
float3 calcEnvironmentIbl(PbrMaterial material, float3 normal, float3 coatNormal, float3 viewDir, float ao,
                          TextureCube<float4> radiance, TextureCube<float4> irradiance, SamplerState linearClamp,
                          float3 tracedDiffuse = float3(0.0f, 0.0f, 0.0f))
{
  const float viewAngleCos = saturate(dot(normal, viewDir));

  const float3 diffuseIbl =
      material.albedo * (sampleEnvironmentIrradiance(irradiance, linearClamp, normal) + tracedDiffuse) * ENVIRONMENT_DIFFUSE_INTENSITY;

  // KHR_materials_anisotropy: зеркало окружения сэмплится вдоль «изогнутой» нормали — блик
  // вытягивается вдоль оси анизотропии (рекомендация спеки), мип берётся по шероховатости материала.
  float3 reflectionNormal = normal;
  if (material.anisotropy > 0.0f)
  {
    float3 bentNormal = normalize(cross(material.anisotropicBitangent, viewDir));
    const float bend = pow(1.0f - material.anisotropy * (1.0f - material.linearRoughness), 4.0f);
    bentNormal = normalize(lerp(bentNormal, normal, bend));
    reflectionNormal = normalize(lerp(normalize(reflect(-viewDir, bentNormal)), bentNormal, material.linearRoughness * material.linearRoughness));
  }

  const float3 reflectDir  = normalize(reflect(-viewDir, reflectionNormal));
  const float3 prefiltered = sampleEnvironmentSpecular(radiance, linearClamp, reflectDir, material.linearRoughness) * ENVIRONMENT_SPECULAR_INTENSITY;
  const float3 specularIbl = prefiltered * evaluateEnvironmentSplitSum(material.rf0, viewAngleCos, material.linearRoughness);

  // KHR_materials_sheen: слой ворса отражает окружение своей шероховатостью; его вклад — направленное
  // альбедо E на префильтрованное окружение, а база под ним гаснет на ту же долю энергии.
  const float  sheenAlbedo = sheenDirectionalAlbedo(viewAngleCos, material.sheenRoughness);
  const float  sheenScale  = 1.0f - sheenMaxComponent(material.sheenColor) * sheenAlbedo;
  const float3 sheenIbl    = material.sheenColor * sheenAlbedo
                             * sampleEnvironmentSpecular(radiance, linearClamp, reflectDir, material.sheenRoughness)
                             * ENVIRONMENT_SPECULAR_INTENSITY;

  if (material.clearcoat <= 0.0f)
    return ((diffuseIbl + specularIbl) * sheenScale + sheenIbl) * ao;

  // Коат отражает окружение своей шероховатостью и своей нормалью и ослабляет всё под собой.
  // AO относится к базовому слою, коат лежит над ним и затенению не подвержен.
  const float3 coatF0 = 0.04f;

  const float3 coatReflectDir = normalize(reflect(-viewDir, coatNormal));
  const float3 coatPrefiltered = sampleEnvironmentSpecular(radiance, linearClamp, coatReflectDir, material.clearcoatRoughness)
                                 * ENVIRONMENT_SPECULAR_INTENSITY;
  const float3 coatIbl = coatPrefiltered
                         * evaluateEnvironmentSplitSum(coatF0, saturate(dot(coatNormal, viewDir)), material.clearcoatRoughness)
                         * material.clearcoat;

  const float3 attenuation = 1.0f - calcClearcoatFresnel(normal, viewDir) * material.clearcoat;

  return (diffuseIbl + specularIbl) * sheenScale * attenuation * ao + sheenIbl * attenuation + coatIbl;
}

// Направление, вдоль которого видно то, что за поверхностью: тонкостенный материал (толщина 0)
// макроскопически не преломляет, у объёмного луч входит в среду по закону Снелла (полное
// внутреннее отражение возвращает зеркальное направление).
float3 transmittedDirection(float3 normal, float3 viewDir, float ior, bool volumetric)
{
  if (!volumetric)
    return -viewDir;

  const float3 refracted = refract(-viewDir, normal, 1.0f / max(ior, 1e-3f));
  return dot(refracted, refracted) > 0.0f ? refracted : reflect(-viewDir, normal);
}

// Поглощение в объёме по закону Бера-Ламберта: T = c^(x/d), то есть attenuationDistance — путь,
// на котором свет становится attenuationColor (KHR_materials_volume). Огромное значение в distance
// (так в движке записан спековский +Infinity) не поглощает ничего.
float3 volumeTransmittance(float3 attenuationColor, float attenuationDistance, float thickness)
{
  return pow(saturate(attenuationColor), thickness / max(attenuationDistance, 1.0e-4f));
}

// KHR_materials_transmission + KHR_materials_volume: свет, прошедший сквозь поверхность. Берётся из
// копии кадра там, где преломлённый луч выходит из объёма (background, backgroundWeight = 0 за
// пределами экрана — тогда работает куб окружения, размытый шероховатостью микрофасеток).
// Тонируется baseColor, гасится объёмом, вес — прошедшая доля энергии (1 - F), поэтому на скользящих
// углах видно отражение, а не «дыру» в поверхности.
float3 calcTransmittedEnvironment(
    PbrMaterial material, GpuMaterialData data, float3 normal, float3 viewDir, float thickness,
    float3 background, float backgroundWeight,
    TextureCube<float4> radiance, SamplerState linearClamp)
{
  const bool volumetric  = thickness > 0.0f;
  const float3 direction = transmittedDirection(normal, viewDir, data.ior, volumetric);
  const float3 transmittance = volumetric
      ? volumeTransmittance(data.attenuationParams.rgb, data.attenuationParams.w, thickness)
      : 1.0f;

  const float3 environment = sampleEnvironmentSpecular(radiance, linearClamp, normalize(direction), material.linearRoughness);
  const float3 transmitted = lerp(environment, background, saturate(backgroundWeight));

  const float3 fresnel = material.rf0 + (1.0f - material.rf0) * pow(1.0f - saturate(dot(normal, viewDir)), 5.0f);

  return transmitted * material.transmitted * transmittance * material.transmission * (1.0f - fresnel);
}

// Направление взгляда от поверхности к камере.
float3 computeViewDirection(float3 cameraPos, float3 posW)
{
  return normalize(cameraPos - posW);
}

// Двустороннее освещение: задние грани затеняются перевёрнутой нормалью.
float3 flipNormalForBackface(float3 normal, bool isFrontFace)
{
  return isFrontFace ? normal : -normal;
}

// Наложение normal map: распаковка текселя, масштаб X/Y, восстановление Z,
// перевод из касательного пространства в мировое.
float3 applyNormalMap(float3 normal, float3 tangentW, float tangentSign, float3 normalTexel, float normalScale)
{
  float3 tangent   = normalize(tangentW);
  float3 bitangent = normalize(cross(normal, tangent)) * tangentSign;
  float3 mapped    = normalTexel * 2.0f - 1.0f;
  mapped.xy       *= normalScale;
  mapped.z         = sqrt(saturate(1.0f - dot(mapped.xy, mapped.xy)));
  return normalize(mul(mapped, float3x3(tangent, bitangent, normal)));
}

// Затенение по occlusion-текстуре: 1 — без затенения, 0 — полное.
float computeOcclusion(float occlusionTexel, float occlusionStrength)
{
  return 1.0f + occlusionStrength * (occlusionTexel - 1.0f);
}

// Screen-space ambient occlusion поверх материального: оба гасят только ambient.
float applySsao(float materialAo, float ssaoFactor)
{
  return materialAo * ssaoFactor;
}

// Излучаемый свет: тексель эмиссии на фактор и силу свечения.
float3 computeEmissive(float3 emissiveTexel, float3 emissiveFactor, float emissiveStrength)
{
  return emissiveTexel * emissiveFactor * emissiveStrength;
}

// Прозрачность: непрозрачные всегда 1, у transparent — фактор на альфу текстуры.
float computeMaterialAlpha(GpuMaterialData material, float baseColorAlpha)
{
  if ((material.flags & MATERIAL_FLAG_TRANSPARENT) != 0)
    return material.baseColorFactor.a * baseColorAlpha;
  return 1.0f;
}

// Итог освещённой поверхности: прямой свет плюс ambient плюс эмиссия.
float4 composeShadedColor(float3 direct, float3 ambient, float3 emissive, float alpha)
{
  return float4(ambient + direct + emissive, alpha);
}

// KHR_materials_unlit: базовый цвет (+ эмиссия) без освещения, AO и normal mapping.
float4 composeUnlitColor(float3 baseColorSample, float3 baseColorFactor, float3 emissive, float alpha)
{
  return float4(baseColorSample * baseColorFactor + emissive, alpha);
}
