# План: собственный формат закешированных ассетов (asset cache)

Документ описывает переход DXEngine на собственный бинарный формат ассетов: один раз загружаем
исходный ассет (glTF/GLB + картинки), выполняем все вычисления (парсинг, восстановление нормалей и
тангентов, LOD, мешлеты, декодирование и блочное сжатие текстур) и сохраняем результат в кэш. Все
последующие загрузки этого ассета читают только кэш — исходные файлы не открываются вообще.

---

## 0. Кратко

* Кэшируем **результат** пайплайна подготовки, а не сам ассет: ровно тот `SPreparedScene`
  (геометрия мешлетов + материалы + граф сцены), который сегодня уезжает в `publish*`, плюс
  декодированные текстуры отдельными блобами.
* Кэш — **отдельная папка** (`<exeDir>/Resources/Cache`), оригинальные ассеты не перезаписываются и
  не перемещаются. Кэш полностью производный: удалили папку — движок работает как сейчас, только
  медленнее на первую загрузку.
* Формат — **бинарный контейнер с самодескрипцией**: заголовок, таблица секций, версия, отпечаток
  конвейера, список исходных файлов с размерами/mtime/хешами. Никаких указателей — только смещения.
* Ключи: `formatVersion` (структурные изменения формата) × `cookFingerprint` (изменения кухни:
  настройки мешлетов, генерация нормалей/тангентов, таблица целевых форматов текстур) × манифест
  исходников (размер + mtime, опционально хеш содержимого).
* Текстуры — **контент-адресуемые блобы** `Textures/<key16>.dxtex`: ключ тот же, что у рантайм-кэша
  текстур (`textureCacheKey(contentHash, semantic)`), поэтому дедупликация работает между сценами
  и при кухне (декодируем только то, чего ещё нет в кэше).
* Кухня выполняется **в рантайме, на воркер-потоке подготовки**, сразу после `prepareScene` (первая
  загрузка ассета); запись атомарная (`.tmp` + rename), поэтому битый файл невозможен.
* Publish-путь (GPU) не меняется: на попадании в кэш `SPreparedScene` заполняется чтением файла, и
  дальше идёт тот же `publishSlice` с его слайсами по 6 мс.

Ожидаемый эффект на текущих сценах:

| сцена | сейчас (`prepare`) | после кэша (hit) | что именно уходит |
|---|---|---|---|
| bistro | ~2.6 с (images ~1.8 с, мешлеты ~0.5 с, текстуры ~0.14 с) | ~1.0–1.5 с (чтение ~2.1 ГБ) | чтение 343 DDS (2 ГБ) + парсинг glTF + сборка мешлетов |
| ABeautifulGame | ~20 с (из них ~15 с текстуры) | ~1–2 с | BC7-кодирование 43 текстур 2048² |

---

## 1. Что есть сейчас и что именно надо покрыть кэшем

### 1.1 Пайплайн (`CSceneManager`)

| шаг | где | что делает | стоимость |
|---|---|---|---|
| `loadGltfScene` | `GLTFImporter.cpp` | fastgltf, чтение **всех** картинок в `encodedBytes`, конверсия в левостороннее пространство, генерация нормалей (area-weighted, hard edge) и тангентов (MikktSpace), `contentHash` картинок | bistro ~1.8 с и ~2 ГБ в ОЗУ |
| `buildMeshlets` | `MeshletBuilder.cpp` | dedupe вершин, `optimizeVertexCache/Fetch`, LOD-цепочка (`meshopt_simplify*`, 8 стратегий), `buildMeshlets` + `optimizeMeshlet`, bounds, RT-геометрия (LOD0 в float32) | bistro ~0.5 с, дальше по числу мешлетов |
| материалы | `SceneManager.cpp` | ключи текстур `textureCacheKey(contentHash, semantic)`, `materialHash` + `materialCacheKey`, `samplerFlags` | дёшево |
| декод текстур | `TextureDecoder.ixx` | WIC/DDS/TGA/HDR → mip-цепочка → BC7/BC5/BC4 (`TEX_COMPRESS_BC7_QUICK`), sRGB-конверсия | bistro 0.14 с (DDS прошли насквозь), ABeautifulGame ~15 с |
| publish | `SceneManager.cpp` + `GpuAssetAllocator` | слайсы по 6 мс: `allocateTexture` (mip-цепочка копируется в GPU-текстуру), `allocateMaterial`, `allocateMeshes` (батч, ~110–160 мс) | bistro ~0.7 с |

Кэш обязан закрыть всё, кроме publish: `prepare` целиком становится «прочитать файл и разложить по
структурам».

### 1.2 Три места, где publish/assembly требуют данных, которых в кэше «по-хорошему» быть не должно

1. **`accumulateNodeFacing`** (доминирующее направление сцены для кадрирования камеры) сегодня
   ходит по **сырым** вершинам/индексам `raw.meshes[...]`. Хранить сырую геометрию в кэше
   неоправданно (это ещё раз объём исходника). Решение: считать на кухне **сумму локальных нормалей
   по каждому примитиву** (`FVector<Vec3> facingSumPerPart`, 12 байт на примитив) и на попадании
   вращать её мировой матрицей узла — математика та же, объём ничтожный.
2. **`rtVertices`/`rtIndices`** (`MeshletGeometry`, ~20 Б на вершину LOD0) — чистая функция от уже
   сохранённых массивов (`buildRayTracingGeometry`). Не храним, а **пересчитываем** на чтении
   параллельно (`tbb::parallel_for`, как `buildMeshlets`).
3. **Ключи текстур/материалов** — их нельзя пересчитать без закодированных байтов картинок.
   Сохраняем в контейнере (`textureKeys[15]` на материал, `key` материала), иначе потеряется
   кросс-сценная дедупликация материалов и текстур в `m_textureCache`/`m_materialCache`.

Плюс мелкое: `meshRanges`, `materialIdx` примитивов, `meshBounds` — сохраняем как есть (структуры
мелкие), а `lightFixtures` — **пересчитываем** существующим кодом из сохранённых материалов, чтобы
настройки `LIGHT_FIXTURE_*` оставались рантаймовыми и не попадали в отпечаток кухни.

### 1.3 Что уже готово к кэшированию

* `prepareScene` — `const`, не трогает GPU и рантайм-кэши (`m_textureCache`/`m_materialCache`), уже
  работает на воркер-потоке. Дисковый кэш встаёт ровно в этот же поток, без новых гонок.
* `SPreparedTexture`/`SPreparedMaterial` — уже сериализуемая «плоская» форма (POD + массивы).
* `DecodedTextureData.pixels` — плотная mip-цепочка без паддингов (так её читает
  `GpuAssetAllocator::allocateTexture`: `rowPitch = blocksX * bytesPerBlock`, мипы подряд). Значит
  блоб текстуры — это header + `pixels` байт-в-байт, без перепаковки.
* `core::readFile`/`core::writeFile` + `core::getDirectoryWithExecutable()` — достаточно для IO.

---

## 2. Что сейчас НЕ обрабатывается при импорте glTF (и поэтому отсутствует в кэше)

**Правило: формат кэша — зеркало текущего пайплайна.** В контейнер попадает ровно то, что умеют
подготовить импортёр, генератор атрибутов и сборщик мешлетов *сегодня*. Поэтому добавление поддержки
любой glTF-функции ниже — это не только код импортёра, но и обязательная правка кодека:

1. новые данные — в соответствующую секцию (или новая секция) контейнера (`SceneCache.cpp`);
2. `c_cacheFormatVersion++`, если меняется раскладка/набор секций (старая папка `Cache/v<N>` при этом
   просто перестаёт читаться и остаётся на диске до ручного удаления);
3. кухонный `cookFingerprint` (см. 3.3) — он меняется сам, если правка затронула кухонные единицы
   трансляции; если данные приходят извне них (например, новый справочник форматов) — версия в коде
   поднимается руками.

Пропущенная правка выглядит так: «в сцене пропало X, но только со второго запуска» — первый (кухня)
показывает всё, попадание в кэш отдаёт усечённый результат, и в логе ничего похожего на ошибку нет.
Это ровно тот класс дефектов, который формат обязан исключать версией, а не аккуратностью.

| glTF-функция | сейчас | что появится в формате кэша при добавлении |
|---|---|---|
| Анимации (`animations`) | не парсятся вообще: `fastgltf::Options::ParseAnimations` не включён, каналов в `RawSceneData` нет | новая секция `Animations` (каналы/семплеры + целевые узлы по `nodeIndex`) |
| Скиннинг (`skins`, `JOINTS_0`, `WEIGHTS_0`) | игнорируется, лог `Skinning (JOINTS_0/WEIGHTS_0) ignored in N primitives` | секция скинов (иерархия суставов, inverse bind matrices) + skin-атрибуты в вершине → меняется раскладка `RawVertex`/`VertexAttribute`, значит и `formatVersion` |
| Морф-таргеты | игнорируются, лог `Morph targets ignored in N` | секция дельт по таргетам (или отдельные vertex-буферы) + веса как анимационный канал; раскладка вершин расширяется |
| `COLOR_0` (вершинные цвета) | игнорируются, лог `COLOR_0 vertex colors ignored in N` | канал цвета в вершинных структурах (`VertexAttribute`), флаг материала, ветка шейдера: секция Geometry меняет stride |
| UV-каналы 2+ | `channel > 1` → warning и откат в 0; поддержаны только `TEXCOORD_0` (`tu/tv`) и `TEXCOORD_1` (`tu1/tv1`) | расширение вершинного формата и осмысленные значения `TextureSlot.uvChannel` |
| KTX2 / BasisU, WebP | отказ с warning и белая заглушка (`WebP/KTX2 textures need a cook-time conversion`) | структура контейнера не меняется (блоб тот же), меняется содержимое → `cookFingerprint`; сама конвертация — кухня (этап 6, отложено) |
| Draco (`KHR_draco_mesh_compression`) | декодер не подключён (fastgltf требует внешний) | формат не меняется: распаковка целиком на стороне импортёра. `EXT_meshopt_compression` fastgltf декодирует сам, он до формата тоже не доходит |
| `KHR_materials_iridescence`, `KHR_materials_dispersion`, `KHR_materials_diffuse_transmission`, `MSFT_packing_*` | игнорируются с warning | новые слоты текстур (добавляются **в конец** `c_materialTextureSlotCount`, чтобы индексы существующих слотов не поехали) и новые факторы в `RawMaterialData`/`GpuMaterialData` → меняется `SPreparedMaterial` и секция Materials |
| `KHR_materials_variants` | не читается | варианты материалов в контейнере + выбор варианта на уровне узла/меша |
| Несколько сцен в файле (`scenes`) | импортируется только `defaultScene` (или первая), остальные узлы отфильтровывает `filterNodesToScene` | имя/индекс выбранной сцены в `Meta`; чтобы грузить другую сцену того же файла из одного кэша, контейнер надо ключевать не только именем папки |
| Cube-текстуры и массивы слоёв (DDS cubemap/array) | не поддержаны: `DecodedTextureData` описывает одну 2D-цепочку | поля `arraySize`/`isCubemap` в блобе и в GPU-аллокаторе; структура блоба расширяется |
| HDR как float | осознанно не сжимается (блочное сжатие срезало бы диапазон) | если появится HDR-пайплайн (например, IBL из файла) — расширяется конвенция формата текстур |

Уже поддержано и потому в формате **уже** отражено (для полноты картины): `KHR_materials_pbrSpecularGlossiness`,
`specular`/`ior`, `transmission`/`volume`, `clearcoat`, `sheen`, `anisotropy`, `emissive_strength`,
`KHR_texture_transform` (offset/scale/rotation), `KHR_lights_punctual`, камеры, генерация нормалей и
тангентов, LOD-цепочка мешлетов, RT-геометрия LOD0.

---

## 3. Ключи, инвалидация, дедупликация

### 3.1 Три уровня ключа

| уровень | значение | откуда берётся |
|---|---|---|
| `formatVersion` | целое, растёт при структурном изменении формата (новые секции, смена раскладки структур) | константа в коде; папка кэша — `Cache/v<N>/` |
| `cookFingerprint` (uint64) | отпечаток «кухни»: `MESHLET_*`, `MESH_NORMAL_HARD_EDGE_COSINE`, `SHADOW_LOD_*`, `MAX_MESHLET_VERTEXES/TRIANGLES`, конверсия handedness + reverse winding, `targetFormatFor`, `RT_VERTEX_STRIDE_FLOATS`, версии MikktSpace/meshoptimizer/DirectXTex | вычисляется из констант + автоматически меняется при пересборке кухонных единиц трансляции (см. 3.3) |
| манифест исходников | список файлов ассета: относительный путь, размер, mtime, `contentHash` | заполняется импортёром при чтении (glTF + все `.bin` + все картинки) |

Попадание = `formatVersion` совпал (папка) **и** `cookFingerprint` совпал **и** манифест совпал
(быстрый режим — размер+mtime, строгий — ещё и хеши).

### 3.2 Дедупликация блобов

* Текстура: `blobKey = textureCacheKey(contentHash, semantic)` — ровно тот же ключ, что у
  рантайм-кэша GPU-текстур, поэтому один и тот же файл переиспользуется между сценами, а
  `publishTexture` продолжает дедуплицировать по `m_textureCache`.
* Геометрия: пока **внутри контейнера сцены** (примитивы одной сцены); контент-адресуемые блобы
  геометрии (кросс-сценная дедупликация мешей) — отложенный этап 6, там нужен хеш исходного
  примитива и это уже другой уровень инвазивности.
* Кухня проверяет существующие блобы и **не декодирует** то, что уже лежит в кэше (например,
  общие текстуры двух сцен).

### 3.3 Отпечаток кухни без «забыл поднять версию»

Ручная константа рано или поздно рассинхронизируется с кодом. Предлагается гибрид: CMake считает
хеш содержимого кухонных файлов и прокидывает его дефайном.

```cmake
# Engine.Runtime.Assets
file(SHA256 "${SETTINGS}" _settingsHash)   # EngineSettings.h
file(SHA256 "${SHARED}" ...)               # SharedConstants.h (MAX_MESHLET_*, RT_*)
file(SHA256 "${MESHLETS}" ...)             # MeshletBuilder.cpp
file(SHA256 "${IMPORTER}" ...)             # GLTFImporter.cpp
file(SHA256 "${DECODER}" ...)              # TextureDecoder.ixx
target_compile_definitions(... PRIVATE ASSET_COOK_SOURCE_HASH=<hash>)
```

`cookFingerprint = hash(ASSET_COOK_SOURCE_HASH, hand-written version)`. Правка любой из этих
единиц трансляции пересобирает модуль и автоматически инвалидирует кэш — руками помнить нечего.
Дополнительно в контейнер пишется **человекочитаемый** список значений кухонных настроек (для
диагностики «почему перекухня»), и в лог уходит `[CACHE] ... miss: cookFingerprint 0x.... != 0x....`.

### 3.4 Таблица инвалидации

| что изменилось | следствие |
|---|---|
| настройки мешлетов/LOD/нормалей, кухонный код | `cookFingerprint` → полная перекухня сцены |
| раскладка структур в формате | `formatVersion` → другая папка, старый кэш остаётся (можно сравнить/удалить) |
| исходный glTF/GLB/картинка/bin | не совпал манифест → перекухня сцены |
| только текстура для другой сцены | её блоб переиспользуется, если `contentHash` совпал |
| рантаймовые настройки (`LIGHT_FIXTURE_*`, свет, камера) | ни на что не влияет: fixtures/узлы считаются на месте |

---

## 4. Формат

### 4.1 Раскладка папки

```
<exeDir>/Resources/Cache/          # ASSET_CACHE_FOLDER, рядом с deployed Resources, вне исходников
  v1/                              # formatVersion
    Scenes/bistro.dxscene          # контейнер сцены (ASSET_KIND_SCENE)
    Meshes/duck.dxmesh             # контейнер меша (loadMesh, shader-совместимый kind)
    Textures/3f9a...c41.dxtex      # контент-адресуемые блобы декодированных текстур
```

Никакого отдельного файла-индекса: **файловая система и есть каталог**, контейнер
самодескриптован (внутри лежит манифест и отпечаток). Инвентаризация = перечисление папки +
`stat` (~доли миллисекунды), проверка конкретного ассета = открыть один файл. Это убирает целый
класс багов «индекс разошёлся с файлами» и не требует атомарного обновления общего манифеста.

### 4.2 Контейнер (`.dxscene`, `.dxmesh`)

```
SCacheFileHeader                                  32 Б
  uint64 magic          "DXACACHE" (по 8 байт буквами)
  uint32 formatVersion
  uint32 kind           scene | mesh
  uint64 cookFingerprint
  uint32 sectionCount
  uint32 headerBytes    размер заголовка целиком (для forward-compat)
SCacheSection[sectionCount]                       24 Б каждая
  uint32 id             ESection: Meta, Sources, SceneGraph, Materials, Geometry, Textures, ...
  uint32 flags          compressed/checksummed
  uint64 offset         от начала файла, выровнен на 16
  uint64 bytes
  uint64 checksum       FNV-1a по секции (проверяется по настройке)
payload секций
```

Секции:

| секция | содержимое |
|---|---|
| `Meta` | имя ассета, время кухни (unix, для диагностики), счётчики (`meshlets`, `textures`, `meshes`, `materials`, байты текстур), значения кухонных настроек (читаемо) |
| `Sources` | манифест исходников: `{path (относительный, UTF-8), uint64 size, uint64 mtime, uint64 contentHash}` |
| `SceneGraph` | `RawNode[]` (имя, локальная матрица, parentIndex, meshIndex, cameraIndex, lightIndex), `RawCamera[]`, `RawLight[]`, `int32 meshIndexPerPart[]`, `Vec3 facingSumPerPart[]` |
| `Materials` | `SPreparedMaterial[]`: `RawMaterialData` (все `TextureSlot` + факторы + флаги), `textureKeys[15]`, `samplerFlags`, `key` |
| `Geometry` | по примитиву: `VertexPosition[]`, `VertexAttribute[]`, `Meshlet[]`, `MeshletBounds[]`, `uint32 meshletTriangleIndices[]` (упакованные байтовые индексы), `MeshLod[]`, `meshBounds`, `materialIdx`, `shadowLodIndex` |
| `Textures` | таблица ссылок: `{uint64 key, uint32 dxgiFormat, uint32 width, uint32 height, uint32 mipLevels, uint64 payloadBytes, uint64 payloadHash}` — сами пиксели лежат в `Textures/<key>.dxtex` (чтобы работала дедупликация между сценами) |

Правила сериализации (одно место, `BinaryIO`):

* только POD-массивы: `{uint64 count, uint32 stride, uint32 pad}` + байты; при чтении `stride`
  сверяется с `sizeof(T)` — смена структуры ловится сразу, а не «тихо разъезжается».
* `FString` → `{uint32 bytes, UTF-8}`; `Vec2/Vec3/Vec4/Matrix` — как есть (POD).
* выравнивание: начало секции 16 Б, внутри — по `alignof(T)`; никаких паддингов в данных текстур.
* порядок чтения = порядок записи; всё в LE (x64-only, отдельного свопа нет).
* `checksum`: FNV-1a 64 (тот же примитив, что уже используется для хешей в импортёре).

### 4.3 Блоб текстуры (`.dxtex`)

```
SBlobHeader            48 Б
  uint64 magic "DXTEXBLOB"
  uint32 formatVersion
  uint32 dxgiFormat
  uint64 key           (= textureCacheKey(contentHash, semantic))
  uint32 width, height, mipLevels
  uint64 payloadBytes
  uint64 payloadHash
pixels                 плотная mip-цепочка, байт-в-байт как в DecodedTextureData
```

Чтение блоба = открыть файл, прочитать 48 Б, сверить `key`/`dxgiFormat` с ожиданием из контейнера,
дальше либо прочитать payload целиком (этап 3), либо отдать ссылку на файл для потоковой загрузки
по слайсам (этап 4).

### 4.4 Почему не «один большой файл на всё»

Паки (все блобы сцены в одном файле) дают меньше файлов, но ломают кросс-сценную дедупликацию и
частичную перекухню. Контент-адресуемые мелкие файлы дают дедупликацию, дешёвый GC (сироты =
файлы, на ключи которых никто не ссылается) и независимую запись. Паки — отложенный этап 6,
исключительно как оптимизация числа открытий файлов.

---

## 5. Жизненный цикл в рантайме

### 5.1 Первая загрузка (cache miss)

1. `prepareScene` как сейчас: импорт → мешлеты → ключи → декод текстур (параллельно).
2. Новый шаг `cookScene(prepared)` на том же воркер-потоке: пишет контейнер и **только
   отсутствующие** блобы текстур во временные файлы `.tmp`, затем `rename` (атомарно). Лог
   `[COOK] bistro: 512 MB container + 332 textures (1894 MB) in 1240 ms`.
3. Ошибка записи (нет места/прав) — только warning, загрузка продолжается как раньше. Кэш никогда
   не является обязательным для работы движка.
4. Publish без изменений.

Порядок «сначала подготовили, потом записали» принципиален: пишем уже готовые данные, ничего не
пересчитываем, и к моменту, когда пользователь может запустить вторую загрузку, файл на диске уже
консистентен.

### 5.2 Повторная загрузка (cache hit)

1. `prepareScene` первым делом пробует `readCachedScene(name, prepared)`:
   * открыть `Scenes/<name>.dxscene`, проверить магию/версию/`cookFingerprint`;
   * сверить манифест исходников (размер+mtime, в строгом режиме — хеши);
   * заполнить `SPreparedScene` из секций (граф, материалы, геометрия);
   * пересчитать `rtVertices/rtIndices` (`buildRayTracingGeometry`, параллельно) и `lightFixtures`;
   * ссылки на текстуры — из таблицы `Textures` (в этапе 3 payload читается здесь же, в этапе 4 —
     откладывается до publish).
2. Любая несостыковка = аккуратный `miss` с причиной в логе и обычная загрузка с перекухней.
3. Publish без изменений (`publishSlice`, `allocateMeshes`, ...).

### 5.3 Инвентаризация («отслеживать наличие уже закешированных ассетов»)

* При старте (после инициализации `CSceneManager`) — скан `Cache/v<N>`: сколько контейнеров, блобов,
  суммарный объём, устаревшие по версии папки. Одна строка лога:
  `[CACHE] v1: 6 scenes, 412 textures, 3.4 GB (2.1 GB bistro) | legacy: none`.
* `CAssetManager`/`CSceneManager` получают `bool isCached(FStringView) const` и
  `size_t cachedBytes() const` — их можно показать в меню сцен (`CSceneMenu`) отдельным столбцом
  `[cached]` и в debug overlay. Это же место для будущей кнопки «перекухнить».
* Настройки (в `EngineSettings.h`):

```
ASSET_CACHE_ENABLED          1     # читать и писать
ASSET_CACHE_WRITE            1     # писать при miss (0 = только читать)
ASSET_CACHE_VERIFY_CONTENT   0     # 1 = строгая проверка хешей исходников и секций
ASSET_CACHE_LOG              1
ASSET_CACHE_FOLDER           "Cache"
```

### 5.4 Потоки и консистентность

* Чтение/запись — на воркер-потоке `prepareThreadProc` (COM на этом потоке уже инициализирован,
  GPU-объектов в кухне нет). `m_textureCache`/`m_materialCache` поток не трогает — правило
  «`prepareScene` const» сохраняется.
* Запись только через `.tmp` + `rename`; частично записанный файл не может быть прочитан как
  валидный (магия/размер секции не сойдутся → miss).
* Два процесса движка пишут один кэш — допустимо: последний `rename` побеждает, оба варианта
  валидны (одинаковый вход → одинаковый результат). Межпроцессный лок не вводим, но
  `[CACHE]`-лог пишет, если файл переписали поверх (mtime изменился между `stat` и `rename`).
* Отмена загрузки (`Esc`): проверяем `cancel` между секциями кухни, при отмене `.tmp` удаляется.

---

## 6. Модули, файлы, CMake

Новое (glob `*.ixx`/`*.cpp` в `Engine.Runtime.Assets` рекурсивный, отдельный `CMakeLists.txt` внутри
`Cache/` не нужен):

| файл | содержимое |
|---|---|
| `Source/Engine/Foundation/Hash/Hash.ixx` | `core::hashBytes`, `core::hashCombine`, `core::contentFingerprint` (перенос `mixBytes`/`imageFingerprint` из `GLTFImporter.cpp`, вместе с `c_fingerprintWindowBytes`) |
| `Source/Engine/Runtime/Assets/Cache/CacheFormat.ixx` | константы: магия, `c_cacheFormatVersion`, `ESection`, `EAssetKind`, пути (`cacheRootPath`, `containerPath`, `textureBlobPath`) |
| `Source/Engine/Runtime/Assets/Cache/BinaryIO.ixx` (+`.cpp`) | `CBinaryWriter`/`CBinaryReader`: секции, POD-массивы, `FString`, хеши, чтение файла в буфере |
| `Source/Engine/Runtime/Assets/Cache/CacheInventory.ixx` (+`.cpp`) | скан папки, статистика, `isCached`, GC сирот (этап 5) |
| `Source/Engine/Runtime/Assets/Common/SceneCache.cpp` | кодек `SPreparedScene` ↔ секции (реализационная единица модуля `Engine.Runtime.Assets.SceneManager`, чтобы не экспортировать `SPreparedScene` наружу) |
| `Source/Engine/Runtime/Assets/Common/MeshletBuilder.ixx/.cpp` | экспорт `buildRayTracingGeometry` (сейчас file-local static), чтобы пересчитывать RT-геометрию на попадании |
| `CMakeLists.txt` (корневой) | `ASSET_COOK_SOURCE_HASH` в `Engine.Runtime.Assets` |
| `EngineSettings.h` | блок `ASSET_CACHE_*` |

Правки существующего:

* `GLTFImporter.cpp` — заполнять `RawSceneData.sources` (путь/размер/mtime/`contentFingerprint` —
  хеши картинок уже считаются, добавка бесплатна), использовать `core::contentFingerprint`.
* `SceneManager.cpp` — `prepareScene`: ветка кэша; вынести `lightFixtures` в хелпер
  `buildLightFixtures(prepared)`, `accumulateNodeFacing` перевести на `facingSumPerPart`.
* `RenderTypes.ixx` — `RawSceneData.sources`, `SSourceFile` (или отдельная структура в Assets).
* `TextureDecoder.ixx` — без изменений (её выход и есть блоб).

Тест-таргет (`googletest`, `TEST_TARGETS` собирается рекурсивно по `Source`):
`Source/Engine/Runtime/Assets/Cache/Tests/` + `add_subdirectory` в `Source/Engine/Runtime/Assets/CMakeLists.txt`:
round-trip writer/reader на POD-массивах и строках, детект битого файла (обрезанный/испорченный
checksum), отклонение по `stride`, чтение контейнера с `formatVersion+1`.

---

## 7. Этапы (каждый этап — отдельный коммит с проверкой)

### Этап 0. Контракт формата (этот документ)

Никакого кода. Фиксируем секции, поля, ключи, настройки и правила инвалидации.

### Этап 1. Фундамент: примитивы формата и инвентарь

`Foundation/Hash`, `CacheFormat`, `BinaryIO`, `CacheInventory`, настройки, лог `[CACHE]`, юнит-тест
round-trip.

Проверка: сборка `/W4 /WX`, тест зелёный, при старте в логе `[CACHE] v1: 0 scenes, 0 textures`
(папка создана, ничего не читается и не пишется).

### Этап 2. Кухня (запись)

`buildLightFixtures`, `facingSumPerPart`, `RawSceneData.sources`, `SceneCache.cpp` (writer),
вызов из `prepareScene` после декода текстур, блобы текстур, атомарная запись, `[COOK]` лог,
`ASSET_CACHE_WRITE`.

Проверка: первый запуск bistro — `[COOK]` с размерами; `Scenes/bistro.dxscene` + `Textures/*.dxtex`
на диске; суммарный размер ≈ 1.9 ГБ текстуры + ~150 МБ геометрия (63814 мешлетов × ~2.2 КБ);
повторный запуск **ничего не перезаписывает** (mtime файлов не меняется) — значит, попадание уже
распознаётся; визуально сцена не изменилась.

### Этап 3. Попадание (чтение, цельком в память)

`readCachedScene` + `SceneCache.cpp` (reader), ветка в `prepareScene`, рекомпьют RT-геометрии и
fixtures, `[CACHE] hit bistro: read 2.1 GB in 980 ms`.

Проверка (числа должны сойтись с некэшированной загрузкой):
`meshlets 63814 | textures 332 (1894 MB) | meshes 551 | materials 254`; `prepare` падает до ~1 с;
визуально bistro / `MetalRoughSpheres` (эталон каналов текстур) / `ABeautifulGame` идентичны;
удаление кэша даёт те же числа (детерминизм); испорченный файл (обрезать на пару байт) → miss +
перекухня, без краха.

### Этап 4. Потоковые текстуры

`SPreparedTexture` получает ссылку на блоб (путь + смещение/payload), `publishTexture` читает
payload на слайсе и отдаёт его в `allocateTexture`; пик памяти падает с ~3.9 ГБ до ~0.3 ГБ на
bistro, чтение 1.9 ГБ перекрывается с GPU-загрузкой.

Проверка: пик RSS (`Engine.Foundation.ProcessMemory`) и `[LOAD]`-строка: `publish` не вырос,
`prepare` остался ~0.3–0.5 с.

### Этап 5. Меши, GC, наблюдаемость

`loadMesh` пишет `Meshes/<name>.dxmesh`; скан кэша в меню сцен/оверлее (столбец `[cached]`);
GC сирот-блобов (`ASSET_CACHE_GC`, скан контейнеров); флаг принудительной перекухни
(`ASSET_CACHE_RECOOK`).

### Этап 6 (отложено, по потребности)

Оффлайн-кухня отдельным исполняемым (`DXEngine.Cook`, тот же writer без RHI), конвертация
неподдерживаемых форматов (WebP/KTX2 → BC7) в кэш, пакинг блобов, сжатие геометрии, контент-
адресуемая геометрия (кросс-сценная дедупликация мешей), миграция версий формата.

---

## 8. Риски и открытые места

| риск | митигация |
|---|---|
| формат = копия внутренних структур: смена `VertexPosition`/`VertexAttribute`/`MeshletBounds` ломает чтение | `formatVersion` + записанный `stride` каждой вектора-секции, сверка при чтении → чистый miss вместо тихой порчи |
| «забыли поднять версию» после правки кухни | `ASSET_COOK_SOURCE_HASH` из CMake по кухонным единицам трансляции (см. 3.3) |
| ложное попадание при копировании файлов с сохранением mtime / `git checkout` | `ASSET_CACHE_VERIFY_CONTENT 1` (полная проверка хешей) как ручной режим; mtime — осознанный компромисс по умолчанию (иначе 2.3 ГБ хешировать на каждой загрузке) |
| битый/оборванный файл (крэш, диск) | магия + размеры секций + checksum; всё непрошедшее проверку = miss, файл перезаписывается |
| объём кэша (bistro ≈ 2.1 ГБ, плюс другие сцены) | лог с разбивкой по сценам, `ASSET_CACHE_GC`, ручное удаление папки; сжатие — этап 6 |
| кэш в `build/out/<Config>/bin/Resources/Cache` не делится между конфигурациями (Debug/RelWithDebInfo) | настройкой `ASSET_CACHE_FOLDER` можно указать общий путь; по умолчанию — локально, проще для отладки |
| `formatVersion` растёт → мёртвые папки `v0/v1` | инвентарь их перечисляет и логирует; удаление ручное (автоочистку не вводим — она может снести то, что человек хотел сравнить) |

Открытые вопросы для согласования — п. 9.

---

## 9. Решения, которые нужно подтвердить

1. ~~Папка кэша~~ — **согласовано**: `<exeDir>/Resources/Cache/` (рядом с deployed `Resources`, вне
   исходников, `CopyResources` её не трогает). Общий путь на конфигурации (переживающий
   `rm -rf build`) остаётся возможным через `ASSET_CACHE_FOLDER`, но по умолчанию — локально.
2. **Проверка инвалидации по умолчанию.** Рекомендация: размер+mtime для исходников, опция строгой
   проверки хешами.
3. **Юнит-тесты на формат** (новый тест-таргет с googletest, первый в репозитории) — делать сразу на
   этапе 1 или обойтись проверкой на живых сценах?
4. **Стриминг текстур** (этап 4) делать сразу после базового чтения или отдельным заходом после
   визуальной приёмки этапа 3?

---

## 10. Как проверять (сводка)

1. Сборка: `cmake --build build --config RelWithDebInfo --target Engine.App` (перед сборкой закрыть
   запущенный `Engine.App.exe`, иначе `LNK1104` и «свежий» лог от старого бинарника).
2. Запуск: `cd build/out/RelWithDebInfo/bin && ./Engine.App.exe`, Enter — загрузка bistro.
3. Числа: `[LOAD] bistro` (ожидаемо `meshlets 63814 | textures 332 (1894 MB) | meshes 551 |
   materials 254`), `[CACHE] hit/miss <причина>`, `[COOK] <размеры и тайминги>`.
4. Визуальная приёмка — за пользователем: bistro (общий вид, свет, тени) и
   `MetalRoughSpheres`/`ABeautifulGame` как численные/визуальные эталоны текстурных конвенций.
5. Детерминизм: загрузка без кэша и с кэшем дают одинаковые счётчики и одинаковую картинку; кэш
   можно удалить в любой момент без последствий.
