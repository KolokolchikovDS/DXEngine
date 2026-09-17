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
};

// Прямые объявления: поиск кастера используется раньше определения.
float calcSpotShadowFactor(float3 posW, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler);
float calcPointShadowFactor(float3 posW, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler);
float calcLocalShadowFactor(
    uint lightIndex,
    float3 posW,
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
                               float transmission, float clearcoat, float clearcoatRoughness)
{
  const bool hasMR = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS) != 0;

  float roughness = material.metallicRoughnessFactor.y;
  float metalness = material.metallicRoughnessFactor.x;
  float iorF0 = pow(saturate((material.ior - 1.0f) / (material.ior + 1.0f)), 2.0f);
  // KHR_materials_specular: strength = factor (specularColorFactor.a) * specular texture alpha,
  // F0 color = factor (rgb) * specular color texture (sRGB decoded).
  float3 dielectricRf0 = iorF0 * material.specularColorFactor.rgb * specularColor
      * material.specularColorFactor.a * specular;
  // Доля энергии, остающаяся диффузу. У металлического spec-gloss (specular = 1) диффуза нет вовсе.
  float diffuseScale = 1.0f;

  if (material.flags & MATERIAL_FLAG_SPEC_GLOSS)
  {
    // KHR_materials_pbrSpecularGlossiness задаёт BRDF-входы напрямую (спека, раздел Specular-Glossiness):
    // F0 = specular, alpha = (1 - glossiness)^2, cdiff = diffuse * (1 - max(specular)). Фактор и текстура
    // перемножаются, а без текстуры компонента считается равной единице — поэтому отсутствие карты не
    // должно обнулять F0 (раньше терялся сам фактор, и материал рисовался диэлектриком 0.04).
    const float4 specGlossSample = hasMR ? mrSample : float4(1.0f, 1.0f, 1.0f, 1.0f);
    const float3 specularGlossinessF0 = material.specGlossFactors.rgb * specGlossSample.rgb;

    dielectricRf0 = specularGlossinessF0;
    roughness     = 1.0f - saturate(material.specGlossFactors.a * specGlossSample.a);
    metalness     = 0.0f;
    diffuseScale  = 1.0f - max(specularGlossinessF0.r, max(specularGlossinessF0.g, specularGlossinessF0.b));
  }
  else if (hasMR)
  {
    roughness = mrSample.g * material.metallicRoughnessFactor.y;
    metalness = mrSample.b * material.metallicRoughnessFactor.x;
  }

  PbrMaterial params;
  const float3 surfaceColor = baseColor * saturate(1.0f - metalness) * diffuseScale;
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
  return params;
}

// Коат (KHR_materials_clearcoat) — диэлектрический слой с фиксированным F0 0.04 над базой:
// часть света он отражает сам (френель по углу взгляда), остаток пропускает дальше, поэтому база
// затеняется множителем (1 - F * clearcoat).
float calcClearcoatFresnel(float3 normal, float3 viewDir)
{
  const float coatF0 = 0.04f;
  return coatF0 + (1.0f - coatF0) * pow(1.0f - saturate(dot(normal, viewDir)), 5.0f);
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

  if (material.clearcoat <= 0.0f)
  {
    diffuse  = baseDiffuse;
    specular = baseSpecular;
    return;
  }

  const float3 coatF0 = 0.04f;
  float3 coatDiffuse;
  float3 coatSpecular;
  ml::BRDF::DirectLighting(coatNormal, lightDir, viewDir, coatF0, material.clearcoatRoughness, coatDiffuse, coatSpecular);

  const float3 attenuation = 1.0f - calcClearcoatFresnel(normal, viewDir) * material.clearcoat;
  diffuse  = baseDiffuse * attenuation;
  specular = baseSpecular * attenuation + coatSpecular * material.clearcoat;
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

  float shadow = calcLocalShadowFactor(lightIndex, posW, localCasters, localCasterCount, localShadowAtlas, shadowSampler);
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

  float2 uv          = cascade.atlasRect.xy + tileUv * cascade.atlasRect.zw;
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
float calcSpotShadowFactor(float3 posW, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler)
{
  float4 shadowPos = mul(float4(posW, 1.0f), caster.viewProj);
  if (shadowPos.w <= 0.0f)
    return 1.0f;

  float3 ndc    = shadowPos.xyz / shadowPos.w;
  float2 tileUv = float2(ndc.x * 0.5f + 0.5f, 0.5f - ndc.y * 0.5f);
  if (any(tileUv < 0.0f) || any(tileUv > 1.0f))
    return 1.0f;

  float4 rect  = caster.atlasRect[0];
  float2 uv    = rect.xy + tileUv * rect.zw;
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
float calcPointShadowFactor(float3 posW, LocalShadowCaster caster, Texture2D<float> shadowAtlas, SamplerComparisonState shadowSampler)
{
  float3 rel   = posW - caster.lightPos.xyz;
  float dist   = length(rel);
  float depth  = dist * caster.lightPos.w;
  if (depth >= 1.0f)
    return 1.0f;

  float3 dir   = rel / max(dist, 1e-4f);
  bool front   = dir.z >= 0.0f;
  float denom  = (front ? dir.z : -dir.z) + 1.0f;
  float2 parabUv = float2(dir.x, -dir.y) / denom * 0.5f + 0.5f;

  float4 rect = front ? caster.atlasRect[0] : caster.atlasRect[1];
  float2 uv   = rect.xy + parabUv * rect.zw;
  return shadowAtlas.SampleCmp(shadowSampler, uv, depth - caster.params.y);
}

// Видимость локального света: поиск своего кастера коротким uniform-циклом.
// Без кастера (вне бюджета) — освещено (1).
float calcLocalShadowFactor(
    uint lightIndex,
    float3 posW,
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
      return calcSpotShadowFactor(posW, localCasters[slot], localShadowAtlas, shadowSampler);
    return calcPointShadowFactor(posW, localCasters[slot], localShadowAtlas, shadowSampler);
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

float3 calcEnvironmentIbl(PbrMaterial material, float3 normal, float3 coatNormal, float3 viewDir, float ao,
                          TextureCube<float4> radiance, TextureCube<float4> irradiance, SamplerState linearClamp)
{
  const float viewAngleCos = saturate(dot(normal, viewDir));

  const float3 diffuseIbl = material.albedo * sampleEnvironmentIrradiance(irradiance, linearClamp, normal) * ENVIRONMENT_DIFFUSE_INTENSITY;

  const float3 reflectDir  = normalize(reflect(-viewDir, normal));
  const float3 prefiltered = sampleEnvironmentSpecular(radiance, linearClamp, reflectDir, material.linearRoughness) * ENVIRONMENT_SPECULAR_INTENSITY;
  const float3 specularIbl = prefiltered * evaluateEnvironmentSplitSum(material.rf0, viewAngleCos, material.linearRoughness);

  if (material.clearcoat <= 0.0f)
    return (diffuseIbl + specularIbl) * ao;

  // Коат отражает окружение своей шероховатостью и своей нормалью и ослабляет базу под собой.
  // AO относится к базовому слою, коат лежит над ним и затенению не подвержен.
  const float3 coatF0 = 0.04f;

  const float3 coatReflectDir = normalize(reflect(-viewDir, coatNormal));
  const float3 coatPrefiltered = sampleEnvironmentSpecular(radiance, linearClamp, coatReflectDir, material.clearcoatRoughness)
                                 * ENVIRONMENT_SPECULAR_INTENSITY;
  const float3 coatIbl = coatPrefiltered
                         * evaluateEnvironmentSplitSum(coatF0, saturate(dot(coatNormal, viewDir)), material.clearcoatRoughness)
                         * material.clearcoat;

  const float3 attenuation = 1.0f - calcClearcoatFresnel(normal, viewDir) * material.clearcoat;

  return (diffuseIbl + specularIbl) * attenuation * ao + coatIbl;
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
