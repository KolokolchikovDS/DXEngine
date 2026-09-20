# План: полноценный GI на RTXGI + RTXDI в DXEngine

Документ описывает внедрение трассировки лучей в DXEngine: анализ NVIDIA SDK (RTXDI 3.1,
RTXGI v1.3 DDGI и RTXGI v2.0 SHaRC/NRC), анализ текущего пайплайна и поэтапный план работ
с отдельным переключателем «растеризация ↔ трассировка лучей».

---

## 0. Кратко

Целевая схема — **не «выкинуть растр», а добавить RT-освещение**:

* первичная видимость остаётся за meshlet-растеризацией (G-buffer вместо forward-шейдинга);
* прямой свет считает **RTXDI (ReSTIR DI)** — выборка источников с ресемплингом по пространству
  и времени, с трассировкой теневых лучей inline RT;
* непрямой свет считает **RTXGI (DDGI, пробы irradiance/distance)** — кэш, который не требует
  path tracer'а и работает на любом DXR-устройстве;
* денойз — **DLSS-RR** (уже есть Streamline) либо **NRD**;
* всё остальное (атмосфера, облака, IBL-кубы, bloom, tonemap, DLSS SR) переиспользуется как есть;
* переключатель — рантаймовый флаг пути рендера: пассы регистрируются всегда, но активируются
  по флагу, без пересоздания конвейеров и аллокаций в кадре.

Полноценный path tracer (ReSTIR PT + SHaRC/NRC, трассированные первичные лучи) — **этап 7**,
после того как «RT-освещение» заработает.

---

## 1. Анализ текущего пайплайна

### 1.1 Порядок проходов (`RenderPassRegistry.ixx`)

Атмосфера (LUT) → шум/тень облаков → печь кубов окружения → «теневая волна» (cull инстансов и
мешлетов + CSM + локальные тени) → ранний непрозрачный проход (cull + `MeshletDraw`) → марш
облаков + копия истории → фон неба → построение HZB → поздний непрозрачный проход → копия
scene color + downsample → транспаренты → аэроперспектива → XeGTAO → HZB update + cull update →
debug draw → bloom → DLSS → tonemap → текст → composite.

### 1.2 Геометрия и culling

* Мешлеты meshoptimizer: `MeshletVertexPositions`/`MeshletVertexAttributes` (`FLOAT16`),
  `MeshletTriangles` (uint8-индексы внутри мешлета), `Meshlets` (`vertexOffset`/`triangleOffset` —
  глобальные), LOD-цепочка `MeshLods`, `MeshletBounds`.
* Непрозрачные рисует mesh-шейдер (`nvrhi::MeshletPipelineHandle`,
  `dispatchMeshIndirect` по GPU-аргументам), culling: CPU (render queue) → GPU instance cull →
  meshlet cull → HZB-окклюзия; видимость хранится битовыми масками между кадрами.
* `InstanceCull.hlsl` уже считает **world-матрицы видимых инстансов** и пишет
  `InstanceMatrices` в `VisibleInstanceMatrices` — готовый источник данных для TLAS.
* Сцена рисуется в 3-аттачментный framebuffer: color `RGBA16_FLOAT` (UAV), motion vectors
  `RG16_FLOAT`, normals `RGBA8_UNORM`, плюс depth `D24S8`. **Motion vectors и нормали уже есть** —
  это то, что нужно и ReSTIR'у (дельта линейной глубины), и DLSS-RR.

### 1.3 Материалы, свет, небо

* Материалы — `GpuMaterialData` (600 байт, StructuredBuffer) + bindless-текстуры; полный glTF
  (clearcoat, sheen, anisotropy, transmission, IOR…). Всё завязано на `MeshletDraw.hlsl`/`Pbr.hlsli`.
* Свет: `SunData` + `LightData[MAX_LIGHTS=64]` в `FrameData` (cbuffer 6624 байта, размер закреплён
  `static_assert` — новые поля только через существующие паддинги).
* Эмиссивная геометрия сейчас приближается **точечными** «light fixtures»
  (`LIGHT_FIXTURE_*` в `EngineSettings.h`, отбор в `SceneManager::prepareScene`, лишние гасятся
  после `MAX_LIGHTS`). Для RTXDI это заменяется настоящими mesh lights (эмиссивные треугольники).
* Небо — процедурная атмосфера (Hillaire), кубы окружения пекутся из неё; equirect HDR в движке
  больше нет, значит «environment map» для RTXDI надо генерировать из `EnvironmentRadiance`.

### 1.4 Что уже есть для RT и чего нет

| Требование | Состояние |
|---|---|
| RT API в RHI | **есть**: NVRHI c `rt::AccelStructDesc`, `rt::PipelineDesc`, `IShaderTable`, `buildBottomLevelAccelStruct`, `buildTopLevelAccelStruct(FromBuffer)`, `setRayTracingState`; `Feature::RayQuery`/`RayTracingAccelStruct`/`RayTracingPipeline` в query-API |
| Inline RT (tier 1.1, RayQuery в compute) | поддержка определяется рантаймом (`d3d12-device.cpp`: tier ≥ 1.1), но в движке ничего не проверяется и не используется |
| Device для RT | NVRHI сам делает `QueryInterface` на `ID3D12Device5`; наш `CD3D12NativeDevice` создаёт `ID3D12Device4` и проверяет только `OPTIONS9` (mesh shader stats) |
| Agility SDK | **нет**; для inline RT (DXR 1.1) на Win11 достаточно системного рантайма, для OMM (DXR 1.2) и SER нужен app-local `D3D12Core.dll` + экспорт `D3D12SDKVersion`/`D3D12SDKPath` |
| DirectX-Headers | есть (vendored внутри NVRHI: `External/NVRHI/thirdparty/DirectX-Headers`) |
| RTXMU | есть в NVRHI, выключен (`NVRHI_WITH_RTXMU=OFF`) |
| BLAS/TLAS | нет |
| G-buffer | нет (forward: color + normals + MV + depth) |
| RT-шейдеры | нет; ShaderMake собирает `--profile ms/ps/cs --shaderModel 6_6`, RT-профили не задействованы |
| Денойзер | DLSS SR/DLAA через Streamline 2.14.1; бинарников DLSS-RR (`sl.dlss_d.dll`, `nvngx_dlssd.dll`) в `External/Streamline/bin/x64` нет, хотя заголовок `sl_dlss_d.h` присутствует |
| Переключатель путей | нет; есть `CRenderMode` (клавиши → `RenderPayload.renderMode`), `DebugOverlay`, `EngineSettings.h` |

---

## 2. Что берём у NVIDIA

### 2.1 RTXDI 3.1 (ReSTIR)

Библиотека **интегрируемых исходников** (`NVIDIA-RTX/RTXDI-Library`: `Include/Rtxdi/{DI,GI,PT}` —
шейдерные функции, `Source` — host-контексты `ReSTIRDIContext`, `ReGIRContext`, `ReSTIRGIContext`,
`ImportanceSamplingContext`). Это не готовый рендерер: приложение обязано дать материал-модель,
представление сцены, реализацию RT, доступ к G-buffer и API — SDK даёт математику сэмплинга,
подключаемую через callback'и **RAB_** (RTXDI-Application-Bridge).

Что нужно от приложения (по `Doc/RtxdiApplicationBridge.md` и `Doc/Integration.md`):

* `RAB_Surface` / `RAB_Material` / `RAB_LightInfo` / `RAB_LightSample` / `RAB_RandomSamplerState`
  и функции: `RAB_GetGBufferSurface`, `RAB_GetGBufferMaterial`, `RAB_IsSurfaceValid`,
  `RAB_GetSurfaceWorldPos/Normal/LinearDepth`, `RAB_ClampSamplePositionIntoView`,
  `RAB_LoadLightInfo`, `RAB_StoreCompactLightInfo`/`RAB_LoadCompactLightInfo`,
  `RAB_TranslateLightIndex`, `RAB_SamplePolymorphicLight`,
  `RAB_GetLightSampleTargetPdfForSurface`, `RAB_GetLightTargetPdfForVolume`, `RAB_GetNextRandom`;
* G-buffer текущего **и предыдущего** кадра; motion vectors, у которых `.z` — разница линейных
  глубин между кадрами;
* световой буфер (локальные + «бесконечные» источники + env), двойная буферизация по кадрам
  (чётные/нечётные) и маппинг индексов между кадрами;
* PDF-текстуры: локальные — по Z-кривой (`RTXDI_LinearIndexToZCurve`) с полной цепочкой мипов
  (понижение 4:1 box), env — 1:1 к карте окружения, значение `luminance * pixelSolidAngle`;
* `NeighborOffsets` (инициализация `rtxdi::FillNeighborOffsetBuffer`), RIS-буфер (`uint2` на
  элемент), буферы резервуаров с **block-linear** раскладкой (`getReservoirBufferParameters()`), при
  необходимости — компактный буфер света;
* пассы: `PrepareLights` → presampling локальных/env → (опц.) ReGIR → генерация начальных
  сэмплов (`RTXDI_SampleLightsForSurface`) → temporal (`RTXDI_DITemporalResampling`) → spatial
  (`RTXDI_DISpatialResampling` / fused) → **шейдинг** (трасса видимости + BRDF) → confidence →
  денойз (NRD) → композит;
* mesh lights: эмиссивные треугольники со средней radiance (у SDK есть готовый разбор проблем —
  LOD'ы, деформация, материалы, перестановки шейдеров);
* опция checkerboard (`ContextParameters::CheckerboardSamplingmode`) для дешёвого режима;
* ReGIR (world-space, «buffer-less») нужен в первую очередь для шейдинга **вторичных**
  поверхностей — в доке прямо указан кейс «shading surfaces for RTXGI probes».

ReSTIR GI требует собственного path tracer'а (начальная выборка света на вторичной поверхности) —
это отдельный, самый дорогой этап. ReSTIR PT — ещё дальше (нужен полноценный path tracer с
`RTXDI_PathTracerContext`).

### 2.2 RTXGI

Два разных продукта с одинаковым именем:

**v1.3 (RTXGI-DDGI)** — DDGI: объём (`DDGIVolume`) с регулярной сеткой проб, кэширующих
irradiance **и** distance (октаэдральные атласы). SDK даёт host-класс `DDGIVolume` +
namespace `rtxgi::d3d12` и шейдеры (`rtxgi-sdk/shaders`). Приложение владеет AS, SBT и RT-PSO.
Цикл кадра: обновить константы (`UploadDDGIVolumeConstants`) → `GetRayDispatchDimensions` →
трассировка лучей проб (ray gen; директ-освещение + рекурсивная выборка irradiance из соседних
проб) → `UpdateDDGIVolumeProbes` → (опц.) `RelocateDDGIVolumeProbes`, `ClassifyDDGIVolumeProbes`,
`CalculateDDGIVolumeVariability` → выборка `DDGIGetVolumeIrradiance()` (с `DDGIGetSurfaceBias()` и
**геометрической** нормалью) в полноэкранном шейдере. Работает на любом DXR-устройстве.
Именно это и есть «GI без path tracer'а»: irradiance применима в дефферред-шейдинге.

**v2.0 (NVIDIA-RTX/RTXGI)** — кэши радианса для path tracer'а: **SHaRC** (spatial-hash radiance
cache, открытые шейдеры, любой DXR GPU) и **NRC** (Neural Radiance Cache: **бинарная библиотека**,
Tensor Cores, NVIDIA-only, драйвер ≥ 555.85, Windows SDK ≥ 10.0.20348). Оба заменяют вычисление
непрямого отскока в трассированном пути (lookup вместо дальнейшей трассировки), то есть полезны
только вместе с полноценным PT.

**Вывод:** для «полноценного GI» при растеризованной первичной видимости берём **DDGI**; SHaRC/NRC —
этап 7, когда появится PT.

### 2.3 Требования SDK ↔ наш движок

| Требование | Что у нас есть | Что нужно сделать |
|---|---|---|
| RT AS (BLAS/TLAS) | мешлет-буферы, квантованные позиции (half) | отдельные RT-буферы: float32 позиции + UV0, индексы из LOD0-мешлетов; BLAS на меш, TLAS на инстансы |
| G-buffer (cur+prev) | color/normals/MV/depth | новый G-buffer: albedo, roughness/metallic, world normal, emissive, material id + истории |
| Материал-эвал для RT | `Pbr.hlsli` + `MeshletDraw.hlsl` | вынести общий `Surface.hlsli`, вызываемый и из пиксельного, и из compute-шейдера |
| Световой буфер | `LightData[64]`, point-фикстуры | буфер RTXDI: sun + env/dome (из `EnvironmentRadiance`) + локальные + **mesh lights** из эмиссивных треугольников |
| RT-лучи | — | inline RT (`RayQuery`) в compute-шейдерах: не нужны SBT и `lib_6_6` (ShaderMake собирает как `cs`) |
| Денойз | DLSS SR/DLAA | DLSS-RR (добавить DLL) либо NRD |
| Матрицы инстансов | `VisibleInstanceMatrices` (row-major/транспонированные) | аккуратная упаковка в `rt::InstanceDesc` (SDK отдельно предупреждает про row/column-major) |

### 2.4 Лицензии и зависимости

* RTXDI (включая `RTXDI-Library`), RTXGI (обе версии), NRD поставляются под **NVIDIA RTX SDKs
  License**: можно модифицировать sample-исходники и распространять в составе приложения в
  объектном виде (для нас — как `External/`, как остальные вендоренные SDK).
* NRC — закрытые бинарные библиотеки, работает только на NVIDIA с Tensor Cores.
* Полезное совпадение: сэмплы RTXDI/Donut собирают шейдеры **тем же ShaderMake** (в `Samples/FullSample/Shaders` лежит `Shaders.cfg`), так что RT-профили нашему сборочному пайплайну не чужие.

### 2.5 Зафиксированные версии (проверено 19.09.2026)

| SDK | Версия | Что берём |
|---|---|---|
| RTXDI | **v3.1.0** | `Libraries/Rtxdi` (RTXDI-Library: `Include/Rtxdi/{DI,GI,PT}` + `Source`), NRD как отдельная зависимость |
| RTXDI-Library | ветка `main` (релизов не публикует) | шейдерные include'ы `Rtxdi/**` + host-контексты, лицензия NVIDIA RTX SDKs License |
| RTXGI (DDGI) | **v1.3.7** (`NVIDIAGameWorks/RTXGI-DDGI`) | `rtxgi-sdk/shaders` (probe update/relocate/classify + `DDGIGetVolumeIrradiance`) и `rtxgi-sdk/include` |
| RTXGI (v2) | **v2.7.0** | только как источник SHaRC-шейдеров на этапе 7 |
| NRD | **v4.17.3** | `Include` + `Shaders` + `Source` (REBLUR/RELAX, SIGMA) |
| Streamline | 2.14.1 (в движке) | добавить бинарники DLSS-RR (`sl.dlss_d.dll`, `nvngx_dlssd.dll`) на этапе 5 |
| Agility SDK | — | только если понадобятся OMM/SER; inline RT (DXR 1.1) идёт на системном рантайме Windows 11 |

Agility SDK не подключается на этапе 0: `RaytracingTier 1.1` (inline ray queries) доступен через системный
рантайм, а OMM (DXR 1.2) и SER подключаются, когда до них дойдёт дело.

---

## 3. Архитектура

### 3.1 Роли пайплайнов

| | Raster path (текущий) | RT path (новый) |
|---|---|---|
| Первичная видимость | meshlet mesh-шейдер, forward-шейдинг | тот же meshlet-проход, но в **G-buffer** |
| Culling / HZB | без изменений | без изменений (те же буферы) |
| Прямой свет | солнце (CSM) + `LightData[64]` + point-фикстуры | **RTXDI ReSTIR DI** + теневые лучи inline RT |
| Непрямой свет | IBL-кубы от неба + XeGTAO | **RTXGI DDGI** (пробы) + IBL-кубы вне объёма |
| Тени солнца | CSM + облачная карта | опционально RT-тени |
| Денойз | — (нет шума) | DLSS-RR / NRD |
| Небо, облака, туман, bloom, tonemap, DLSS SR, текст | без изменений | без изменений |

Это важно: RT-путь переиспользует **всё**, кроме шейдинга — атмосфера, облака, аэроперспектива,
пост-обработка и апскейл остаются общими, поэтому переключение не «ломает» кадр, а меняет
источник освещения.

### 3.2 Переключатель «растр ↔ трассировка»

* Тип: `ERenderPath { Raster, RayTraced }` + два независимых тумблера внутри RT-пути:
  `rtDiEnabled` (прямой свет через RTXDI) и `rtGiEnabled` (DDGI) — чтобы этапы принимались
  и проверялись по отдельности.
* Место хранения: `core::RenderPayload` (App) → `RenderFrameContext` (Graphics) + флаги в
  `FrameData` (шейдеры) через свободные паддинги (размер 6624 закреплён).
* Ввод: новые `InputConstants` (`c_renderPath`, `c_toggleRtDi`, `c_toggleRtGi`) рядом с
  существующими `c_renderMode*`, обработка в `app::CRenderMode`/`CDebugOverlay`.
* FrameGraph: пассы RT регистрируются всегда, включение — `CRenderPass::activate()/disable()`
  по флагу (у пасса уже есть `m_disabled`). Никаких пересборок конвейеров и аллокаций в кадре:
  ресурсы RT-пути создаются лениво при первом входе в режим и живут до смены размера рендера.
* Отсутствие поддержки (нет `Feature::RayQuery` / tier < 1.1): лог + принудительный возврат в
  растер, в оверлее — строка «RT: no».
* Debug overlay: активный путь, N инстансов в TLAS, число источников/сэмплов, тайминги пассов
  (у `CFrameGraph` уже есть `passTimesMs`/`passNames`).

### 3.3 G-buffer

Аттачменты (в RT-пути вместо forward-color):

1. `RGB10A2` или `RGBA8`: base color (albedo) + metalness/roughness;
2. `RGBA8/16`: world shading normal + geometric normal (в `RGB10A2` не влезет с точностью; можно
   `R16G16B16A16_FLOAT` для нормали);
3. `RGBA8`: emissive (rgb) + material id/флаги;
4. depth (`D24S8`, уже есть), motion vectors (`RG16_FLOAT`, уже есть);
5. история: копии G-buffer предыдущего кадра (механизм копий в движке уже есть —
   `SceneColorCopyPass`), плюс дельта линейной глубины в MV.z для ReSTIR.

### 3.4 RT-геометрия

* Источник: **LOD0-мешлеты**. Из `MeshletGeometry` (индексы — упакованные uint8 внутри мешлета,
  `Meshlet.vertexOffset` глобальный) собираем плоский индексный буфер и заполняем RT-вершины
  (`float3 position`, `float2 uv0`) из `vertexPos`/`vertexAttrs` — half-точность для BLAS не
  годится (ограничения формата + точность на больших сценах).
* BLAS: один на меш (LOD0), статические — собираются при загрузке (`PreferFastTrace`).
  У нас уже есть соответствие «инстанс → батч → материал» (`InstancedBatch.materialIndex`), поэтому
  материал хита берётся на уровне инстанса, отдельный lookup по треугольникам не нужен.
* TLAS: v1 — CPU-упаковка `rt::InstanceDesc` из видимых инстансов (render queue — супермножество,
  включающее позднюю фазу) → `buildTopLevelAccelStruct`; v2 — GPU-driven: та же видимость, что у
  растра, из `InstanceCull.hlsl` (там уже считается world-матрица), счётчик — из CPU-знания
  (без readback).
* Alpha-mask (листва, решётки в bistro): в inline RT `any-hit` шейдеров нет. Варианты:
  (а) ручной alpha-тест по UV0 в шейдере + повторная трассировка с отбрасыванием хита
  (рекомендую для первой версии, нужен UV0 в RT-вершинах);
  (б) opacity micromaps (DXR 1.2 + Agility SDK);
  (в) отдельный RT-пайплайн с any-hit только под тени. Выбор фиксируем на этапе 1.
* Двусторонность (`MATERIAL_FLAG_DOUBLE_SIDED`) → `InstanceFlags::TriangleCullDisable`;
  не-равномерный масштаб учтён (matrix-based построение, без пересчёта нормалей вне шейдера).

### 3.5 Общая шейдерная библиотека поверхностей

Материал-эвал вынести из `MeshletDraw.hlsl` в `Source/Shaders/Include/Surface.hlsli`
(сэмплирование текстур bindless + сборка `GpuMaterialData` → альбедо/шероховатость/металличность/
эмиссия/F0), чтобы одинаково шейдить и в пиксельном шейдере растра, и в compute-шейдингах RT.
`Pbr.hlsli` уже проектировался как переиспользуемый (не читает глобальные биндинги) — идём тем же
путём.

### 3.6 Световой буфер, mesh lights, небо как infinite light

* Локальные источники: `LightData[64]` + расширение лимита для RT (ограничение 64 — следствие
  cbuffer'а; в light buffer RTXDI лимит куда выше).
* Mesh lights: эмиссивные треугольники (LOD0) со средней radiance → в light buffer. Текущие
  точечные фикстуры оставляем как fallback/тумблер для сравнения.
* Небо: генерируем из `EnvironmentRadiance` октаэдральную (или equirect) карту + мипы + PDF
  (значение `luminance * pixelSolidAngle`, понижение 4:1) — солнце идёт отдельным
  directional/dome источником. Пересборка — по тому же триггеру, что и печь кубов
  (`ATMOSPHERE_ENVIRONMENT_BAKE_DEGREES`).

### 3.7 Денойз

* **DLSS-RR** (предпочтительно): SDK 2.14.1 уже в `External/Streamline`, нужны только бинарники
  `sl.dlss_d.dll` + `nvngx_dlssd.dll` и фича `eDLSSD` в `DlssManager`; guide-буферы почти все уже
  пишутся (MV, depth, нормали), добавить diffuse/specular albedo, roughness, hit distance.
* **NRD** — как кросс-вендорный fallback (REBLUR/RELAX + SIGMA_SHADOW) отдельным этапом, если
  понадобится работа без RTX.
* Первые этапы принимаются **без** денойзера (сырые резервуары) — так видно, что сэмплинг
  корректен, а не «размазан».

### 3.8 Порядок проходов в RT-режиме

```
атмосфера/облака/печь окружения        (без изменений)
теневая волна + CSM/локальные тени     (пока без изменений; отключаются на этапе 3)
ранний cull → MeshletGBuffer (early)   (вместо forward-шейдинга)
марш облаков + история → фон неба      (без изменений)
HZB → поздний cull → MeshletGBuffer (late)
RtSceneBuild: TLAS + light buffer + PDF/env      ← новый
копия scene color → транспаренты       (транспаренты пока forward, как сейчас)
RtDiPipeline: presample → RIS → temporal → spatial → shade (inline RT)
RtGiPipeline: probe trace → update → relocate/classify → выборка irradiance в шейдинге
денойз (DLSS-RR / NRD) → композит освещения в scene color
аэроперспектива → (XeGTAO выключен) → bloom → DLSS/RR → tonemap → текст → composite
```

---

## 4. Этапы (каждый этап — отдельный коммит/серия коммитов)

### Этап 0. Фундамент RHI
`D3D12NativeDevice.ixx`: проверка `RaytracingTier` (OPTIONS5) и `Feature::RayQuery`/`RayTracingAccelStruct`
через NVRHI, лог; решить по Agility SDK (для OMM/SER — нужен, добавляется как
`External/D3D12AgilitySDK` + экспорт `D3D12SDKVersion`/`D3D12SDKPath`). Smoke-пасс `RtSmoke`
(шейдер `Source/Shaders/RtSmoke/*.hlsl`, cfg как у остальных): трассирует лучи по TLAS из одной
сцены, пишет hit distance/нормали в отладочный вид.
**Приёмка:** лог сообщает tier; отладочный вид показывает корректные hit distance, падение
производительности ожидаемое; на GPU без RT — понятный лог и растер.

### Этап 1. RT-геометрия (BLAS/TLAS)
Генерация RT-индексов/вершин из LOD0-мешлетов (`MeshletBuilder.cpp`), новые
`EBufferInstance` под RT-буферы и их загрузка (`SceneUploader`), новый модуль
`Engine.Graphics.RtScene` (BLAS на меш, TLAS на инстансы, упаковка `rt::InstanceDesc`),
пасс `RtSceneBuildPass`, опционально RTXMU. Отладочный вид «глубина RT против растера».
**Приёмка:** в отладочном виде `|rtDepth − rasterDepth|` — нули (кроме alpha-mask краёв);
счётчик инстансов в TLAS совпадает с числом видимых.

### Этап 2. G-buffer и паритет освещения с растером

**Задача.** Разделить первичную видимость и освещение: мешлет-проход пишет G-buffer вместо готового
цвета, а свет считает отдельный проход по G-buffer'у. Это точка ветвления гибридного рендеринга — обе
ветки (растровая и RT) читают **одни и те же** данные поверхности, различается только источник света.

**Что переключается, а что нет:**

| Стадия | Raster path | RT path |
|---|---|---|
| Инстанс/мешлет-cull, HZB | общий | общий |
| Первичная видимость | мешлет-шейдер → **G-buffer** | тот же мешлет-шейдер → **тот же G-buffer** |
| Материал (текстуры, нормали, F0) | пиксельный шейдер, пишет G-buffer | там же |
| Освещение | дефферред-проход: солнце + CSM + локальные тени + IBL-кубы; математика переносится из forward 1:1 | те же `Surface`-данные, свет из трассировки (этапы 3–6) |
| Тени | CSM + карта облаков (пока) | RT-тени (этап 3) |
| Непрямой свет | IBL-кубы + XeGTAO | DDGI-пробы (этап 6) |
| Небо, облака, аэроперспектива, bloom, tonemap, DLSS SR, текст | общие | общие |
| Транспаренты | forward, как сейчас | forward, как сейчас |

**Работы**

1. **G-buffer.** Аттачменты этапа (к уже существующим depth `D24S8` и MV `RG16_FLOAT`). G-buffer хранит
   **входы** материала, а не разрешённые параметры: материал движка несёт clearcoat, sheen, анизотропию
   и specular (KHR-расширения со своими картами и нормалями), и компактная раскладка «albedo+metallic /
   normal+roughness / emissive» их бы приблизила — паритет с forward перестал бы достигаться на
   материалах, которые уже сделаны. Поэтому шейдинг-проход **повторно** оценивает материал общим
   `Surface.hlsli` по одним и тем же входам, и паритет получается по построению.
   | Таргет | Формат | Содержимое |
   |---|---|---|
   | `GBuffer0` | `RGBA16_FLOAT` | `uv` (базовые координаты) + `uv1` |
   | `GBuffer1` | `RGBA16_UNORM` | мировая нормаль и тангента (октаэдрически) |
   | `GBuffer2` | `R32_UINT` | индекс материала (16 бит) + знак тангенты + флаг лицевой стороны |
   | история | копии `GBuffer0..2` прошлого кадра | механизм копий в движке есть (`SceneColorCopyPass`); нужна ReSTIR'у (этап 4) и денойзу (этап 5) |

   Память на 2560×1351: 8 + 8 + 4 = 20 байт на пиксель ⇒ ~69 МБ без истории и ~138 МБ с ней (бюджет VRAM
   2,8/11,2 ГБ — влезает).
2. **`Surface.hlsli`.** Материал-эвал и освещение вынести из `MeshletDraw.hlsl` в общий include:
   `struct Surface { albedo, normal, roughness, metallic, emissive, F0, … }` + `loadSurface(...)` +
   `shadeSurface(Surface, …)`. Перенос — **дословный**, без «улучшений»: цель этапа — паритет, а не
   рефакторинг картинки. `Pbr.hlsli` уже проектировался переиспользуемым.
3. **`MeshletGBuffer`** — вариант `MeshletDraw.hlsl` через `#define` в шапке шейдера (**не** через
   `--define` в `.cfg`: ShaderMake хэширует имя варианта и `CShaderFactory` его не найдёт). Пишет
   G-buffer вместо готового цвета; отсечение alpha-mask остаётся в пиксельном шейдере, как сейчас.
4. **Проход дефферред-шейдинга** `DeferredShadingPass`: читает G-buffer + depth, строит `Surface` и
   вызывает общий `shadeSurface`, пишет в scene color (с depth-маской, чтобы не затирать фон).
   Порядок: `MeshletGBuffer → DeferredShading → небо → транспаренты → облака → атмосфера → bloom → …`
   (сегодня forward-проход идёт первым и небо рисуется поверх — порядок сохраняется, меняется только
   место расчёта света).
5. **Переключатель пути** по 3.2: `ERenderPath { Raster, RayTraced }` + `rtDiEnabled`/`rtGiEnabled`,
   ввод/оверлей/флаги кадра. На этом этапе RT-ветка рисует тем же дефферред-проходом (источник света
   ещё растровый) — важно, что вся инфраструктура (регистрация/активация пассов, ленивое создание
   ресурсов, лог «RT: no» при отсутствии поддержки, строка в оверлее) уже работает и проверяется.
6. **Отладочные виды G-buffer'а**: пикер albedo / normal / roughness / metallic / emissive /
   materialId / linear depth через существующий механизм `RENDER_MODE_*` и `CDebugOverlay`.
7. **Паритет.** Временный тумблер «forward ↔ deferred» в оверлее: одна камера, две картинки.
   Дополнительно — **численная** проверка тем же приёмом, что уже отработан на отладочном виде RT:
   прочитать обе картинки обратно (staging-текстура) и посчитать среднюю и 95-ю разницу по пикселям;
   допустимая разница — кромки, полупрозрачность и точность G-buffer'а.

**Порядок коммитов:** (1) `Surface.hlsli` + G-buffer-таргеты + `MeshletGBuffer` + отладочные виды;
(2) `DeferredShadingPass` + паритетный тумблер; (3) переключатель пути и оверлей; (4) история копий
G-buffer'а.

**Приёмка:** дефферред-картинка совпадает с forward (глазами + численно, кроме кромок и
полупрозрачности); переключение пути не пересоздаёт ресурсы и не роняет кадры (тайминги пассов в
оверлее); транспаренты, небо, облака и атмосфера не изменились; G-buffer читается отладочными видами;
VRAM и тайминги зафиксированы в разделе 7.

**Решения к согласованию**

1. Формат нормали: октаэдр в `RGBA8` (рекомендую: так делают почти все RT-тайтлы, включая DLSS-RR-
   приложения) против `R16G16B16A16_FLOAT` (точнее, +14 МБ).
2. Материал-индекс: упакован в 16 бит внутри `GBuffer2` (сейчас 234 материала) — если сцена когда-нибудь
   перевалит за 65536 материалов, понадобится отдельный таргет.
3. Историю копий заводить сразу (рекомендую: да, иначе на этапе 4 переделывать разом ReSTIR и денойз).
4. Alpha-mask: оставить отсечение в пиксельном шейдере (как сейчас) и не тащить листву в шейдинг
   вторичных хитов до этапа 3 — иначе к паритету добавятся расхождения по краям.
5. Нужен ли тумблер «forward ↔ deferred» как постоянная фича (для отладки регрессий) или как
   временный на время этапа.


### Этап 3. Тени через inline RT
`RtShadowPass` (compute + `RayQuery`), обрабатывающий alpha-mask/двусторонность; отключение CSM и
локальных теней в RT-пути.
**Приёмка:** тени не хуже CSM, корректно работают на листве/решётках; CSM-пассы в RT-режиме не
выполняются.

### Этап 4. RTXDI: ReSTIR DI
Световой буфер (sun + env/dome + локальные + mesh lights), PDF-текстуры (Z-кривая для локальных,
env отдельно), neighbor offsets, RIS/reservoir-буферы (block-linear, двойная буферизация),
пассы presample/initial/temporal/spatial/shade, `RtxdiApplicationBridge.hlsli` (наш RAB).
**Приёмка:** ночная сцена (много локальных источников) — заметно лучше point-приближения; шум
убывает во времени; устойчивость к движению камеры.

### Этап 5. Денойз
DLSS-RR (добавить бинарники + фича в `DlssManager` + guide-буферы), затем опционально NRD.
**Приёмка:** стабильная картинка в движении, нет «кипения»; сравнение «сырой/денойз» сохранено в
отладочных видах.

### Этап 6. RTXGI DDGI
Объёмы проб (параметры в `EngineSettings.h`, объём следует за камерой шагом сетки), probing-пасс
на нашем inline RT с хелперами SDK (`DDGIGetProbeRayIndex/Origin/Direction`, `DDGIGetSurfaceBias`,
`DDGIGetVolumeIrradiance` для рекурсивного отскока), шейдеры update/relocate/classify/blend из SDK
через ShaderMake, выборка irradiance в шейдинге (непрямой диффуз, опц. спекуляр), вне объёма —
IBL-куб.
**Приёмка:** непрямой свет реагирует на перенос источника; ночная сцена с одним источником даёт
заполняющий свет; нет утечек света сквозь стены при включённой релокации; бюджет кадра в пределах
настроек.

### Этап 7 (опция). Полный PT: SHaRC/NRC, ReSTIR GI/PT
Трассированные первичные лучи (или G-buffer остаётся), кэш радианса вместо непрямого отскока,
ReSTIR PT, DLSS-RR. Отдельный тумблер «RT lighting ↔ RT PT».
**Приёмка:** картинка уровня path tracing; сравнение с этапом 6 по шуму/производительности; NRC —
только на NVIDIA (fallback SHaRC/DDGI).

### Этап 8. Полировка
Debug overlay (путь, счётчики, тайминги), настройки, документация (обновление `AGENTS.md`-раздела
про RT и/или отдельный документ), профилирование и бюджеты лучей/проб.

---

## 5. Риски и открытые места

1. **Alpha-mask в inline RT** — any-hit недоступен; ручной alpha-тест требует UV0 в RT-вершинах и
   аккуратного цикла «отбросить хит и трассировать снова» (ограничение числа итераций).
2. **Матрицы row/column-major** — движок хранит транспонированные матрицы; упаковка в TLAS и в
   RAB-бридж требует явного соответствия (SDK отдельно предупреждает про формат).
3. **`FrameData` фиксированного размера** — новые флаги только через паддинги (иначе —
   пересчёт `static_assert` и всех cbuffer'ов).
4. **Полуточность вершин** — RT-геометрия из LOD0 требует де-квантования в float32 и отдельной
   памяти (несколько МБ на сцену: две копии вершин).
5. **TLAS каждый кадр** — стоимость сборки на N инстансов; начинаем с CPU-упаковки, дальше
   GPU-driven + компактификация (RTXMU); статичные меши — блочно-кешированные BLAS.
6. **Mesh lights из Bistro** (гирлянды) — это тысячи эмиссивных треугольников: main-кейс для
   ReSTIR, но нужен контроль размера light buffer и PDF-пресэмплинга.
7. **Небо процедурное** — env-импортэнс для RTXDI надо генерировать из `EnvironmentRadiance`
   (октаэдр/equirect + мипы + PDF); рассинхрон с печью кубов даст «двойное» небо.
8. **DLSS-RR только на RTX** — нужен fallback (NRD или сырой шум) и аккуратный выбор фичи.
9. **Производительность** — RT-путь обязан укладываться в бюджет; бюджеты (лучи/пиксель,
   лучи проб/кадр, число источников) — настройки, а не константы в коде.
10. **Не удалять растровые тени раньше времени** — транспаренты и облачная тень остаются на
    растре до этапа 6+.

---

## 6. Согласованные решения

1. **Объём первого захода** — «RT-освещение» (этапы 0–6), первичная видимость остаётся на текущем
   геометрическом пайплайне с mesh-шейдерами. Полный PT (SHaRC/NRC, ReSTIR GI/PT) — этап 7.
2. **Денойзер** — NRD (v4.17.3) подключается как зависимость; DLSS-RR (Streamline) — как основной
   вариант на RTX, NRD остаётся кросс-вендорным путём.
3. **Agility SDK** — только по необходимости (OMM/SER); inline RT идёт на системном рантайме.
4. **Версии SDK** — последние актуальные (см. 2.5), вендоринг по этапам: RTXDI на этапе 4,
   NRD на этапе 5, RTXGI-DDGI на этапе 6.

## 7. Состояние работ

* **Этап 0 — сделан** (коммит «add ray tracing foundation»): проверка tier/фич устройства, реестр
  acceleration structures в плумбинге пассов (`accelStructSrvDesc`, `EAccelStructInstance`),
  пасс `RtSmoke` с inline ray queries в compute-шейдере, отладочный вид на клавише `R`.
* **Этап 1 — сделан**: RT-геометрия из LOD0-мешлетов (`MeshletGeometry::rtVertices/rtIndices`,
  позиция + UV0 в float32), буферы `RtVertexData`/`RtIndexData`, TLAS сцены (`CRtScene::update`) из
  инстансов кадра, сравнение отладочного вида с растровой глубиной (зелёный = совпало, жёлтый = луч
  видит то, что растр не рисовал, пурпурный = растр нарисовал то, что луч не видит).
  * Сборка структур вынесена в **отдельный командный лист**, и кадр дожидается её завершения: сборки,
    пересекавшиеся на GPU с рендером сцены, уносили устройство (`DXGI_ERROR_DEVICE_HUNG`) через
    несколько кадров после загрузки. Данные, дескрипторы, состояния ресурсов и память при этом чисты —
    слой отладки D3D12 не находит ни одного нарушения, метрики геометрии «падающих» мешей не отличаются
    от успешно собранных, и воспроизводится дефект только фактом пересечения работы на GPU.
  * BLAS собираются **порциями по `RT_MESH_BLAS_BUILDS_PER_FRAME` (24) за кадр** и только в тех режимах,
    которые трассируют: сцена отдаёт геометрию всех мешей сразу.
  * TLAS пересобирается **только когда меняется список инстансов** (`CRtScene::sameInstances`), поэтому
    статичная сцена после догрузки трассирует без остановки на каждый кадр.
* **Отладочный вид этапа 1 сходится** (коммит «fix the ray tracing debug view against the raster depth»):
  сравнение брало ближнюю плоскость не из того элемента проекции — `proj[2][3]` вместо `proj[3][2]`.
  Кадр хранит матрицу камеры транспонированной, а HLSL читает cbuffer-матрицу транспонированной ещё
  раз, поэтому в шейдер проекция приходит такой, какой её собрали, и `-proj[3][2]/proj[2][2]` = near,
  а в `[2][3]` стоит 1. Из-за чтения не того элемента получалось `near = -1`, `far = -1e6`,
  линеаризованная глубина ≈ 10¹² (в fp16 — насыщение на 65504), и совпасть не мог **ни один** пиксель.
  Численно (чтение отладочной текстуры обратно через staging-текстуру, подсчёт классов и отношений):
  до правки — совпадений 0 из 110 080 общих пикселей, отношение дистанций 0.0024, средняя «растровая»
  дистанция 65504; после — **109 853 совпадения (99.8 %)**, медиана отношения 1.000 (p05 0.9986,
  p95 1.0017), средние дистанции 171.43 (растр) против 171.41 (луч). Остаток — кромки LOD и листва
  с alpha-маской (растр режет по альфе и рисует подобранный LOD, луч — целые треугольники LOD0).
* **Этап 2 — сделан**: G-буфер (uv/uv1, октаэдрические нормаль и тангенс, индекс материала с флагами),
  общий `Surface.hlsli` (`loadSurface`/`shadeSurface`, один код для forward и deferred), дефферред-проход
  и тумблер `T`. После первых прогонов нашли и исправили два дефекта этого же этапа:
  * полноэкранный треугольник дефферред-прохода отбраковывался backface-куллингом: проход «выполнялся»
    и не писал ни одного пикселя, поэтому при движении камеры застывший кадр «размазывался» (коммит
    «disable back face culling on the deferred shading triangle»);
  * пасс объявлял bindless-таблицу, но не биндил её binding set: все выборки текстур материалов
    возвращали 0 (null-дескриптор), из-за чего материалы со spec-gloss-текстурой (навесы, окна, балконы,
    листва, кирпич) рисовались чёрными, а остальные — без albedo и бликов (коммит «bind the texture table
    in the deferred shading pass»).
  После правок deferred-кадр несёт полный HDR (максимумы ~20, как в forward) и совпадает с forward по
  составу. Численный паритет «бит-в-бит» на этой сцене шумит (даже два подряд идущих forward-кадра
  совпадают на ~29 % — джиттер, история SSAO и облака меняются каждый кадр), поэтому паритет меряется
  относительно same-mode базовой пары, а не абсолютом.
* **Этап 3 — сделан**: `RtShadowPass` (compute + inline `RayQuery`) — по одному лучу к солнцу на пиксель
  из поверхностей G-буфера, с ручным alpha-тестом хита (индекс материала и смещения геометрии берутся
  из per-instance буфера, UV0 интерполируется по барицентрике треугольника из общих RT-буферов;
  отбракованный по альфе хит оставляется позади, луч идёт дальше — не более `RT_SHADOW_MAX_ALPHA_HITS`),
  запись теневого фактора в `ETextureInstance::RtShadow` (R16_UNORM), ветка выборки в `shadeSurface`.
  Тумблер пути — клавиша `P` (`CRenderMode::rtPathEnabled`): RT-путь шейдит дефферред-проходом и включает
  трассированные тени, при этом CSM и локальные теневые пассы в кадре не выполняются (их exec выходит по
  флагу), а локальные кастеры не попадают в кадр (их тени вернутся с RTXDI, этап 4).
  * Проверено численно: теневая карта 1.8 % в тени (дальний план) и 47 % (крупный план улицы), различия
    с CSM `>10 %` — 0.98 % и 24.7 % пикселей соответственно, и это тонкая геометрия (тени кованых перил
    и откосов), которую карта каскадов не разрешает; акне и шума на карте нет.
  * Грабли: TLAS пересобирается только в тех кадрах, для которых `usesRayTracing(payload)` истинно —
    новый RT-пасс обязан добавить туда свой флаг, иначе он трассирует пустую структуру (все лучи «свет»),
    а per-instance буфер остаётся неинициализированным (мусорные индексы материалов → потеря устройства
    без единой записи в логе).
* **Следующий — этап 4**: RTXDI ReSTIR DI (световой буфер, PDF-текстуры, резервуары, RAB).
* Приёмы отладки отладочных видов (чтение таргета обратно, подсчёт классов и отношений) — в скилле
  `dxengine-ray-tracing`; матричные конвенции движка (транспонирование, проекция, упаковка инстансов) —
  в скилле `dxengine-matrix-conventions`.
* Этапы 2–6 — ожидают.

### Приёмы отладки GPU (отработаны на этом дефекте)

* `ID3D12Device::GetDeviceRemovedReason()`: `0x887A0006` = `DXGI_ERROR_DEVICE_HUNG`. Читать его надо
  **до** создания следующего командного листа: после удаления устройства NVRHI падает сам (не проверяет
  `HRESULT` в `createInternalCommandList`), и без этой проверки виден только `0xc0000005` в `nvrhi`.
* **DRED** включается до создания устройства (`D3D12GetDebugInterface` → `ID3D12DeviceRemovedExtendedDataSettings`
  → автобредкрумы). Маркеры фаз (`ICommandList::beginMarker`) попадают в историю операций, и по
  `D3D12_AUTO_BREADCRUMB_OP` (31 = сборка AS, 15 = барьер, 42 = mesh draw, 46 = BEGIN_COMMAND_LIST) видно,
  на какой операции встал GPU. Читается через `ID3D12DeviceRemovedExtendedData` (`GetAutoBreadcrumbsOutput`,
  `GetPageFaultAllocationOutput`).
* Слои отладки D3D12 и валидация NVRHI включены в Debug **и RelWithDebInfo**
  (`ENGINE_CONFIG_RELWITHDEBINFO`). GPU-based validation сборки AS не проверяет и замедляет загрузку
  сцены в разы.
* Параметр `CommandListParameters::enableImmediateExecution` по умолчанию `true`, и слой валидации NVRHI
  из-за этого **отбрасывает команды второго одновременно открытого листа** (движок держит загрузочный лист
  и кадровые). Все листы создаются через `gfx::createCommandList` с выключенным режимом — иначе
  валидационный прогон выполняет не то, что записано, и «чистый» лог ничего не доказывает.
