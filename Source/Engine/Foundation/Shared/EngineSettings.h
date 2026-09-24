#pragma once


// ---------- Window ----------
#define WINDOW_FULLSCREEN 1
#define WINDOW_WIDTH 1800
#define WINDOW_HEIGHT 1200
#define WINDOW_FALLBACK_WIDTH 1280
#define WINDOW_FALLBACK_HEIGHT 720
#define WINDOW_CAPTION_COLOR_R 45
#define WINDOW_CAPTION_COLOR_G 45
#define WINDOW_CAPTION_COLOR_B 45
#define WINDOW_TEXT_COLOR_R 200
#define WINDOW_TEXT_COLOR_G 200
#define WINDOW_TEXT_COLOR_B 220
#define WINDOW_BORDER_COLOR_R 92
#define WINDOW_BORDER_COLOR_G 92
#define WINDOW_BORDER_COLOR_B 132

// ---------- Camera ----------
#define CAMERA_START_POS_X -30.0f
#define CAMERA_START_POS_Y 8.0f
#define CAMERA_START_POS_Z 5.0f
#define CAMERA_START_YAW_DEGREES 70.0f
#define CAMERA_FOV_DEGREES 60.0f
#define CAMERA_Z_NEAR 0.01f
#define CAMERA_Z_FAR 10000.0f
// Share of the scene radius the camera is raised above the scene centre when a scene is framed: a camera
// sitting exactly at the centre height ends up below the terrain in scenes whose bounds are low.
#define CAMERA_FRAME_ELEVATION 0.35f
#define CAMERA_MOVE_SPEED 10.0f
#define CAMERA_ACCELERATION_MULTIPLIER 10.0f
#define CAMERA_MOUSE_SENSITIVITY 12.0f

// ---------- Alpha mask ----------
// The level a mask material's alpha is tested at. A coverage decision taken on a mip-filtered alpha
// changes as the footprint grows - the same leaf at a grazing angle, or a metre further away, averages
// below the cutoff - and the foliage starts showing through while the camera moves. The test reads a
// clamped level instead and a pixel keeps the coverage it had; the aliasing that leaves at distance is
// what the temporal upscaler is there for.
#define ALPHA_MASK_MAX_MIP 3.0f

// ---------- Ray traced ambient occlusion ----------
// How far an occlusion ray reaches. Past this the question is no longer contact occlusion but what the
// volume and the environment already answer, and a longer ray costs without saying anything new.
#define RT_AO_DISTANCE 0.9f

// How much of the previous frame's occlusion survives into this one where the surface is the same. High
// enough to steady sixteen rays into a clean mask, low enough that the history cannot outvote the rays.
#define RT_AO_HISTORY 0.7f
// The rays a pixel traces for its occlusion: a pair, opposed in the hemisphere, reads as one estimate
// rather than two samples of the same direction.
#define RT_AO_RAYS 16
// The bias a ray leaves its own surface with. The trace is short, so a self-hit would read as heavy
// occlusion exactly where the surface is smooth.
#define RT_AO_NORMAL_BIAS 0.02f
// How much of the traced occlusion the shading takes, 1 being all of it. One ray pair per pixel
// carries noise, and the upscaler's history was not built to average it out of a multiplier the whole
// ambient rides on.
#define RT_AO_WEIGHT 1.3f

// TEMPORARY BISECT: with this on the occlusion pass writes 1.0 into every texel and traces nothing.
// The O view then answers one question - white means the texture the pass writes is the texture the
// shading and the view read, black means the two are not the same resource. Set it back to 0 once the
// answer is in.
#define RT_AO_DEBUG_WHITE 0

// ---------- Ray traced sun shadows ----------
// Where the traced sun shadow hands over to the cascades: through this band the shadow a pixel takes
// moves from the traced one to the cascade's. Traced is the better answer up close - one ray per pixel
// against the real geometry, no cascade resolution to run out of - and the worse one at range, where a
// hard undenoised edge and a bias that stopped being enough draw shadow on a distant facade the
// cascade knows is lit. The two are the same sun's visibility, so what moves across the band is only
// how well it is estimated.
// How much of the second bounce a probe ray adds to what it already carries: a mid grey surface's albedo
// with a share below one, which is what keeps the loop settling instead of letting a closed bright corner
// feed itself. The real albedo of the hit is not in the ray data; this stands in for it.
#define RT_DDGI_BOUNCE_SCALE 0.25f

#define RT_SUN_SHADOW_BLEND_NEAR 45.0f
#define RT_SUN_SHADOW_BLEND_FAR 75.0f

// ---------- Lighting ----------
// The sun follows a simple analytic day: it rises at SUN_RISE_AZIMUTH_DEGREES, peaks at
// SUN_MAX_ELEVATION_DEGREES halfway between sunrise and sunset and sets 180 degrees around.
// SUN_TIME_OF_DAY_HOURS picks the moment and SUN_TIME_SPEED_HOURS_PER_SECOND advances it (0.01
// is a day in about seven minutes); the azimuth is measured from +Z toward +X, the same way the
// camera yaw is.
#define SUN_TIME_OF_DAY_HOURS 14.8f
#define SUN_TIME_SPEED_HOURS_PER_SECOND 0.0f
#define SUN_SUNRISE_HOUR 6.0f
#define SUN_SUNSET_HOUR 18.0f
#define SUN_MAX_ELEVATION_DEGREES 60.0f
#define SUN_RISE_AZIMUTH_DEGREES 69.8f

// Illuminance of the sun above the atmosphere, in the engine's lighting units. The atmosphere
// takes its part on the way down, so what arrives on the ground is this times the atmospheric
// transmittance toward the sun.
#define SUN_INTENSITY 4.5f
#define SUN_COLOR_R 1.0f
#define SUN_COLOR_G 1.0f
#define SUN_COLOR_B 1.0f
// ---------- Atmosphere (procedural sky) ----------
// Physically based scattering in the style of Hillaire's "A Scalable and Production Ready Sky
// and Atmosphere Rendering Technique" (EGSR 2020, the model behind the UE5 Sky Atmosphere):
// Rayleigh, Mie and ozone scattering integrated into small lookup tables that are rebuilt on
// the GPU, so nothing about the sky comes from an asset and it stays dynamic.
//
// Distances are kilometers and scattering coefficients are 1/km; the Earth values below are the
// Bruneton 2017 ones used by the reference implementation of that paper.
#define ATMOSPHERE_BOTTOM_RADIUS_KM 6360.0f
#define ATMOSPHERE_TOP_RADIUS_KM 6460.0f
#define ATMOSPHERE_RAYLEIGH_SCALE_HEIGHT_KM 8.0f
#define ATMOSPHERE_RAYLEIGH_SCATTERING_R 0.005802f
#define ATMOSPHERE_RAYLEIGH_SCATTERING_G 0.013558f
#define ATMOSPHERE_RAYLEIGH_SCATTERING_B 0.033100f
#define ATMOSPHERE_MIE_SCALE_HEIGHT_KM 1.2f
#define ATMOSPHERE_MIE_SCATTERING 0.003996f
#define ATMOSPHERE_MIE_ABSORPTION 0.000444f
#define ATMOSPHERE_MIE_PHASE_G 0.8f
// Ozone only absorbs. Its tent shaped layer is what turns the zenith violet at dawn and dusk.
#define ATMOSPHERE_OZONE_ABSORPTION_R 0.000650f
#define ATMOSPHERE_OZONE_ABSORPTION_G 0.001881f
#define ATMOSPHERE_OZONE_ABSORPTION_B 0.000085f
#define ATMOSPHERE_OZONE_CENTER_KM 25.0f
#define ATMOSPHERE_OZONE_WIDTH_KM 15.0f
#define ATMOSPHERE_GROUND_ALBEDO 0.3f
// World space is in meters with the ground plane at y = 0, while the model works in planet
// centric kilometers: positions cross that boundary through worldToPlanetPosition.
#define ATMOSPHERE_WORLD_TO_KM 0.001f
// Rays are never marched further than this (the atmosphere itself is 100 km thick).
#define ATMOSPHERE_MAX_DISTANCE_KM 1000.0f
// Lookup tables are built for points this far above the ground: a ray tangent to the surface
// has no path at all, and the taller atmosphere degeneracies are what breaks the tables.
#define ATMOSPHERE_PLANET_RADIUS_OFFSET_KM 0.01f
// Position of the sample inside its march segment: 0.3 matches the reference and keeps the
// ground bounce stable at low sun.
#define ATMOSPHERE_SAMPLE_SEGMENT 0.3f

// The ground is the plane at y = 0, and where a scene draws no geometry of its own the background
// draws it: the lit ground the sky table already holds, carrying an editor grid, so distances (and
// what the cloud layer does to the light) can be read straight off the floor.
#define GROUND_GRID_MINOR_METERS 10.0f
#define GROUND_GRID_MAJOR_METERS 100.0f
// Width of a grid line in pixels, and how much of the floor's light it takes away.
#define GROUND_GRID_LINE_PIXELS 1.5f
#define GROUND_GRID_LINE_DARKNESS 0.5f

// Transmittance table: 256x64 texels of (height, view zenith cosine), sun independent, built
// once. 40 samples are the reference budget; energy loss becomes visible below ~10.
#define ATMOSPHERE_TRANSMITTANCE_LUT_WIDTH 256
#define ATMOSPHERE_TRANSMITTANCE_LUT_HEIGHT 64
#define ATMOSPHERE_TRANSMITTANCE_SAMPLES 40
// Multiple scattering table: 32x32 texels of (sun zenith cosine, altitude), rebuilt whenever
// the sun moves. The sphere integral uses 8x8 = 64 directions of 20 samples each.
#define ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE 32
#define ATMOSPHERE_MULTI_SCATTERING_SAMPLES 20
#define ATMOSPHERE_MULTI_SCATTERING_SQRT_DIRECTIONS 8
// The higher scattering orders are summed as a geometric series 1/(1-r), which only converges
// for r < 1; Earth stays far below this clamp, denser atmospheres saturate instead of exploding.
#define ATMOSPHERE_MULTI_SCATTERING_SERIES_CLAMP 0.9f
// Energy of the multiple scattering approximation: 1 is the full series, 0 disables it (the sky
// then turns too dark and yellow near the horizon).
#define ATMOSPHERE_MULTI_SCATTERING_SCALE 1.0f
// Sky-view table: the distant sky for the current camera altitude and sun, rebuilt every frame
// from the two tables above. The non linear latitude parameterisation spends its texels near the
// horizon, where the gradients are, and the sun disk is composited after the lookup because the
// table is far too coarse to hold it.
#define ATMOSPHERE_SKY_VIEW_LUT_WIDTH 192
#define ATMOSPHERE_SKY_VIEW_LUT_HEIGHT 108
// Marches over the screen space tables lerp their sample count by the ray length: long rays
// reach much further into the atmosphere and need the budget, short ones waste it.
#define ATMOSPHERE_MARCH_MIN_SAMPLES 4
#define ATMOSPHERE_MARCH_MAX_SAMPLES 14
// Aerial perspective: a froxel grid over the view frustum holding the in-scattered light and
// transmittance between the camera and every depth, applied to opaque geometry as a post pass.
// The slices are distributed quadratically, so the short range that our scenes cover keeps its
// precision while the far tail still reaches well past the last building.
#define ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE 32
#define ATMOSPHERE_AERIAL_PERSPECTIVE_DISTANCE_KM 16.0f
// The environment cubemaps are baked from the sky, so they follow the sun: moving it by more
// than this many degrees arms a re-bake. The prefilter chain is the expensive part, so the slack
// buys a lot of frames while a moving sun still keeps the reflections in step.
#define ATMOSPHERE_ENVIRONMENT_BAKE_DEGREES 1.0f
// Angular radius of the sun disk in degrees (the real sun is 0.2678; the reference uses the
// same value).
#define ATMOSPHERE_SUN_ANGULAR_RADIUS_DEGREES 0.2678f
// The scattering tables are transfer functions per unit of sun illuminance, so the sky radiance
// is this scale times SUN_INTENSITY. 2.0 puts the zenith at about a tenth of a sunlit white
// surface, which is the photometric ratio of a clear sky and what the tables were validated
// against; the reference implementation's own output sits in the same range.
#define ATMOSPHERE_SKY_INTENSITY 2.0f

// ---------- Clouds ----------
// The cloud field is procedural: three textures are generated once on the GPU at startup (see
// CloudsPass) and tile over world space - a base shape noise whose red channel is the gradient
// noise (the mass of a cloud) and whose green, blue and alpha channels are cell noise octaves (the
// billows, eroded into it by the march), a detail noise that frays the cloud edges at a much
// higher frequency, and a weather map holding the coverage and the cloud type.
#define CLOUDS_NOISE_SHAPE_SIZE 128
#define CLOUDS_NOISE_DETAIL_SIZE 32
#define CLOUDS_WEATHER_MAP_SIZE 512

// The layer the clouds live in, kilometers above the ground. It is crossed in planet centric
// space, so the deck bends with the planet the way the atmosphere does.
#define CLOUDS_LAYER_BOTTOM_KM 1.6f
#define CLOUDS_LAYER_TOP_KM 4.0f

// World size of one tile of the generated fields, kilometers: the base shape carves the billows,
// the detail noise frays their edges at a much smaller tile, the weather map holds the gaps
// between whole cloud fields. The shape tile has to stay a few times the height of the layer, so
// that a billow has a foot, a body and a top instead of being a column of one density.
#define CLOUDS_SHAPE_TILE_KM 10.0f
#define CLOUDS_DETAIL_TILE_KM 1.2f
#define CLOUDS_WEATHER_TILE_KM 160.0f

// Sky fraction: the coverage field of the weather map is stretched over this share of the sky, and
// CLOUDS_COVERAGE_SPAN is how far above that threshold the field has to rise before the sky is
// fully covered.
#define CLOUDS_COVERAGE 0.60f
#define CLOUDS_COVERAGE_SPAN 0.20f
// Weight of the cell noise when it erodes the gradient noise into billows. At full weight the cell
// noise eats the soft edges of the gradient field away and the sky is left with holes that no
// coverage can fill.
#define CLOUDS_SHAPE_EROSION 0.6f
// How much of the layer's height the dense part of a cloud fills, by cloud type: a stratus deck is
// a thin sheet low in the layer, a cumulus reaches most of the way up. The density fades in and
// out over CLOUDS_PROFILE_FADE of the layer's height.
#define CLOUDS_PROFILE_TOP_STRATUS 0.5f
#define CLOUDS_PROFILE_TOP_CUMULUS 0.95f
#define CLOUDS_PROFILE_FADE 0.3f
// The cell noise octaves of the base shape blend over this many height fractions, which is what
// makes a billow wide at its foot and narrow at its top.
#define CLOUDS_SHAPE_HEIGHT_BLEND 2.0f
// Erosion of the cloud edges by the detail noise (1 erodes a billow edge away completely), and the
// share of the coverage the fine variation of the weather map takes away at its darkest.
#define CLOUDS_DETAIL_STRENGTH 0.2f
#define CLOUDS_VARIATION_FLOOR 0.4f

// Extinction of the medium at full density, per kilometer: the density the noise fields carry is a
// relative one, so this is what turns it into an optical depth that a few hundred meters of cloud
// are opaque through.
#define CLOUDS_EXTINCTION 6.0f
// The layer fades out with distance: a ray that grazes the top of it picks up a hundred kilometers
// of cloud along the way, and drawing what a deck that far away contributes in full leaves a wall
// of white at the horizon. The contribution ramps down between these two distances and the march
// does not run past the second one at all - by then the haze between the camera and the layer
// covers everything anyway.
#define CLOUDS_FADE_DISTANCE_KM 25.0f
#define CLOUDS_MAX_DISTANCE_KM 45.0f
// March budget: steps of the view ray and of the light march reaching into the sun, plus the
// transmittance below which the remaining steps cannot contribute anything.
#define CLOUDS_STEPS 64
#define CLOUDS_LIGHT_STEPS 6
#define CLOUDS_TRANSMITTANCE_EPSILON 0.01f
// The march is the most expensive pass in the frame, so it covers the render size divided by this
// and the sky background upsamples its result.
#define CLOUDS_RESOLUTION_DIVISOR 2
// The march dithers its first step per pixel to trade banding for noise, and the cloud buffer keeps
// the last frames around: CLOUDS_TEMPORAL_BLEND is the weight the new frame gets when the history
// still describes the same cloud, and CLOUDS_TEMPORAL_REJECTION the transmittance difference at
// which the history is dropped instead (a disocclusion, or a cloud that left the pixel).
#define CLOUDS_TEMPORAL_BLEND 0.1f
#define CLOUDS_TEMPORAL_REJECTION 0.15f

// Phase function of the droplets: two Henyey-Greenstein lobes for the forward and the back
// scattering, blended, and the share of an isotropic phase mixed into the result - a cloud is not
// a mirror, and a purely forward lobe leaves the side facing away from the sun black.
#define CLOUDS_PHASE_FORWARD_G 0.8f
#define CLOUDS_PHASE_BACK_G -0.15f
#define CLOUDS_PHASE_ISOTROPIC 0.5f
// Powder: the light that scatters back out of the face it entered has shorter paths inside the
// medium than the light that crosses it, which is what keeps a thin edge from reading as a solid
// block. The scale is in units of the (normalised) density, the strength blends the term in.
#define CLOUDS_POWDER_SCALE 3.0f
#define CLOUDS_POWDER_STRENGTH 1.0f
// Ambient light of a cloud: the multiple scattering table of the atmosphere at the sample's
// altitude stands in for the light a cloud gathers from the sky and from its own neighbourhood.
// The cloud's own light transport - a transport table of the cloud medium - is the follow-up this
// stands in for.
#define CLOUDS_AMBIENT 3.0f
// Samples of the atmosphere between the camera and the layer, distributed quadratically in distance
// because that is where the haze of a grazing ray lives: its transmittance dims and tints the cloud
// the way the aerial perspective dims the geometry behind it.
#define CLOUDS_AIR_TRANSMITTANCE_SAMPLES 12

// Cloud shadow: the sun light that reaches the ground loses what the layer takes out of it, and the
// map holds that transmittance for the world square around the camera the shadows are drawn in. One
// texel is a column of the layer walked along the sun, so the shading only has to look its own spot
// up. CLOUDS_SHADOW_SAMPLES is the budget of that walk per texel.
#define CLOUDS_SHADOW_MAP_SIZE 256
#define CLOUDS_SHADOW_EXTENT_KM 10.0f
#define CLOUDS_SHADOW_SAMPLES 16
// The square the map covers travels with the camera, so its edge is a line across the world: the
// shadow hands itself back to the sun over the last stretch of it instead of ending in a hard step.
#define CLOUDS_SHADOW_EDGE_FADE_METERS 1000.0f
// The environment bake walks the same layer once per cube texel, which is what puts the clouds into
// the reflections: what the base cube holds is what a mirror of the sky reflects. It runs when the
// cubemaps are baked rather than every frame, and its budget is what keeps that bake affordable -
// the march of the frame itself walks the layer far more finely (see CLOUDS_STEPS).
#define CLOUDS_BAKE_STEPS 16
#define CLOUDS_BAKE_LIGHT_STEPS 2

// A cloud does not take the last of the light out of its shadow: what the layer scatters on arrives
// from the sky around it, and this share keeps a shadowed patch from going black. The rest of the
// ambient light comes from the sky itself, which the environment bake supplies.
#define CLOUDS_SHADOW_MIN_TRANSMITTANCE 0.2f

// Cubemaps baked from the source: the base cube feeds the bake, the radiance chain is
// prefiltered per roughness level and the irradiance cube stores the cosine convolution.
#define ENVIRONMENT_CUBE_SIZE 512
#define ENVIRONMENT_CUBE_MIPS 7
#define ENVIRONMENT_IRRADIANCE_SIZE 32
#define ENVIRONMENT_PREFILTER_SAMPLES 128

// Lighting response of the baked environment: the diffuse term uses the irradiance cube,
// the specular one the prefiltered radiance chain.
#define ENVIRONMENT_DIFFUSE_INTENSITY 1.0f
#define ENVIRONMENT_SPECULAR_INTENSITY 1.0f

// Night scenario look: the environment cubes are baked from the day sky and know nothing about the
// render mode, and neither does the flat background color. The ambient is scaled down for a night
// street here (the lamps stay as they are) and the background goes nearly black - full daylight
// values would wash the lamps out. Both are starting points for art tuning, not physical values.
#define NIGHT_ENVIRONMENT_INTENSITY 0.07f
#define NIGHT_SKY_LUMINANCE 0.012f

// ---------- Sun shadows (CSM, 2x2 atlas tiles) ----------
#define SHADOW_MAP_SIZE 2048
#define SHADOW_DISTANCE 400.0f
#define SHADOW_CASCADE_START 1.0f
#define SHADOW_SPLIT_LAMBDA 0.8f
#define SHADOW_CASCADE_BLEND 3.0f
#define SHADOW_BIAS_TEXEL_SCALE 1.0f
#define SHADOW_BIAS_LOD_SCALE 0.5f
#define SHADOW_NORMAL_BIAS_SCALE 1.0f
#define SHADOW_DEPTH_PAD 5.0f
// Sun-side extension of cascade boxes for casters: directional shadows fall
// along +forward at fixed (x, y), so laterally the slice fit is exact, but any
// caster more than a few meters sun-side of the slice would clip without this.
// Must stay below the eye backup (SHADOW_KEEP_MARGIN + 100) for a positive near.
#define SHADOW_CASTER_DEPTH 150.0f
// Coarsest mesh LOD (by tracked error) usable as shadow caster.
#define SHADOW_LOD_ERROR_BOUND 0.01f
// Meshes at or below this LOD0 meshlet count cast with LOD0: tiny/thin
// casters (poles, lamps) would otherwise simplify away entirely.
#define SHADOW_LOD_SMALL_MESH_MESHLETS 1024
// CPU keep volume: truncated view frustum (far = SHADOW_DISTANCE) with padded
// radius, so behind-camera and off-edge casters survive for the shadow map.
#define SHADOW_KEEP_MARGIN 100.0f

// ---------- Local shadows (atlas, v1) ----------
#define LOCAL_SHADOW_ATLAS_SIZE 2048
#define LOCAL_SHADOW_TILE_SIZE 512
#define LOCAL_SHADOW_BIAS 0.001f
// World-space lift along the shading normal, same role as the ray traced bias: without it the
// grazing cobbles around a lamp acne through depth quantization alone.
#define LOCAL_SHADOW_NORMAL_BIAS 0.02f
// Atlas tiles abut with no padding, and the comparison sampler filters: shrink every tile lookup by
// this many texels per side so neither the hardware 2x2 nor the shader 3x3 PCF kernel straddles
// into the neighbour tile and draws its depths as cut-off streaks.
#define SHADOW_TILE_INSET_TEXELS 1.5f
#define SPOT_SHADOW_NEAR 0.5f
#define LOCAL_SHADOW_DEFAULT_RANGE 200.0f

// ---------- Exposure ----------
#define TONEMAP_EXPOSURE 1.0f

// ---------- Bloom ----------
// Bright pass of the HDR scene color plus a down/up pyramid of that result; the tonemap adds it
// before the exposure curve. A sunlit white surface sits at about 3 scene units (SUN_INTENSITY times
// the transmittance) and the sky far below it, so the threshold keeps the diffuse range out and
// leaves the glow to emissive materials and the sun disk.
#define BLOOM_THRESHOLD 3.0f
#define BLOOM_SOFT_KNEE 0.5f
// A saturated sensor: the sun disk is about 1e5, four orders above an emissive fixture, so without a
// cap every level of the pyramid saturates and its glare swallows the screen. The cap keeps bright
// sources comparable without touching their colour, and BLOOM_INTENSITY is then the shared gain.
#define BLOOM_MAX_SOURCE 12.0f
#define BLOOM_INTENSITY 0.35f
// Reach of the glow: the coarsest level spans BLOOM_MIPS halvings of the render size, so the halo stays
// within a few dozen pixels of its source. BLOOM_SCATTER is the per level decay that makes it fade.
#define BLOOM_MIPS 4
#define BLOOM_SCATTER 0.75f
#define BLOOM_RESOLUTION_DIVISOR 2

// ---------- Refraction (KHR_materials_transmission) ----------
// The transmitted image comes from a mip chain of the frame copy: the material roughness picks the
// level, so a rough surface refracts a blurred image (microfacets bend the light in different
// directions) instead of a sharp one. The environment cubemap only stands in where the refracted ray
// leaves the screen.
#define TRANSMISSION_BACKGROUND_MIPS 6

// ---------- Debug overlay ----------
#define DEBUG_TEXT_COLOR_R 0.0f
#define DEBUG_TEXT_COLOR_G 0.0f
#define DEBUG_TEXT_COLOR_B 0.0f
#define DEBUG_BACKGROUND_COLOR_R 0.9f
#define DEBUG_BACKGROUND_COLOR_G 0.9f
#define DEBUG_BACKGROUND_COLOR_B 0.9f
#define DEBUG_BACKGROUND_ALPHA 0.5f
#define DEBUG_PANEL_PADDING 8.0f
#define DEBUG_PANEL_MAX_DYNAMIC_WIDTH 160.0f
#define DEBUG_TEXT_FONT_SIZE 15.0f
#define DEBUG_TEXT_START_X 20.0f
#define DEBUG_TEXT_START_Y 20.0f
#define DEBUG_TEXT_STATIC_PART_WIDTH 200.0f
#define DEBUG_TEXT_SPACE_OFFSET 0.25f
#define DEBUG_TEXT_GAMMA 1.8f
#define TEXT_KERNING_THRESHOLD 0.1f

// ---------- Text test ----------
#define TEXT_TEST_START_X 20.0f
#define TEXT_TEST_START_Y 20.0f
#define TEXT_TEST_PADDING 8.0f
#define TEXT_TEST_LINE_SPACING 1.5f

// ---------- Test scene ----------
#define TEST_SCENE_STEP 50.0f
#define TEST_SCENE_GRID_COUNT 200
#define TEST_SCENE_HELMET_OFFSET_Y 100.0f
#define TEST_SCENE_SUZANNE_OFFSET_Y 200.0f
#define TEST_SCENE_DUCK_SCALE 0.1f
#define TEST_SCENE_HELMET_SCALE 10.0f
#define TEST_SCENE_SUZANNE_SCALE 10.0f

// ---------- Performance ----------
#define GPU_STATS_SAMPLE_INTERVAL 60

// ---------- Frame limit ----------
// Maximum frames per second; the frame loop spins until the frame budget is reached.
// Set to 0 to disable the limit.
#define FPS_LIMIT 300

// ---------- Culling & LOD ----------
#define LOD_PIXEL_THRESHOLD 1.0f

// Share of the theoretical worst-case meshlet count the transient culling buffers are sized to.
// The candidate/instance buffers hold the early phase plus the appended late phase within one
// frame (the update pass re-tests the early meshlets), so the budget covers ~2x worst case.
// Excess candidates are dropped; raise if visible artifacts appear.
#define MESHLET_CANDIDATE_BUDGET_FACTOR 2.2f

// ---------- Mesh attribute generation ----------
// Faces deviating more than this from the smoothed vertex normal keep a hard edge: the shared
// vertex is split so each side keeps its own normal. This is cos(60 degrees).
#define MESH_NORMAL_HARD_EDGE_COSINE 0.5f

// ---------- Meshlet building (mesh LODs) ----------
#define MESHLET_CONE_WEIGHT 0.75f
#define MESHLET_MAX_LOD_COUNT 12
#define MESHLET_TARGET_MESHLETS_AT_LAST 2
#define MESHLET_SIMPLIFY_RATIO 0.5f
#define MESHLET_BASE_TARGET_ERROR 0.2f
#define MESHLET_ERROR_GROWTH_FACTOR 2.0f
#define MESHLET_INSUFFICIENT_REDUCTION_THRESHOLD 0.75f
#define MESHLET_PERMISSIVE_ERROR_MULTIPLIER 3.0f
#define MESHLET_INCREASED_ERROR_MULTIPLIER 5.0f
#define MESHLET_AGGRESSIVE_ERROR_MULTIPLIER 10.0f
#define MESHLET_ADAPTIVE_RATIO_MID 0.35f
#define MESHLET_ADAPTIVE_RATIO_MIN 0.25f
#define MESHLET_AGGRESSIVE_RETRY_ERROR_MULTIPLIER 20.0f
#define MESHLET_INSUFFICIENT_RETRY_THRESHOLD 0.95f

// ---------- Asset cache (cooked binary containers) ----------
// Первая загрузка ассета выполняет всю кухню (парсинг, нормали и тангенты, LOD, мешлеты, декодирование
// текстур) и складывает результат в Resources/<ASSET_CACHE_FOLDER>/v<N>; все последующие загрузки
// читают только контейнеры и блобы текстур. Кэш полностью производный: папку можно удалить в любой
// момент, движок просто загрузит ассет обычным путём.
#define ASSET_CACHE_ENABLED 1
// Писать контейнеры при промахе. Выключается, когда нужно измерить честную «холодную» загрузку.
#define ASSET_CACHE_WRITE 1
// Строгая проверка: полный хеш исходников и payload'ов блобов вместо размера+mtime и сэмплированного
// отпечатка. Стоит секунды на гигабайты, включается точечно (после переезда ассетов, проверки диска).
#define ASSET_CACHE_VERIFY_CONTENT 0
// Читать кэш игнорируя содержимое: каждая загрузка идёт полным путём и переписывает контейнер
// (блобы текстур переиспользуются). Нужно, когда кухня изменилась, а отпечаток это не поймал.
#define ASSET_CACHE_RECOOK 0
// Удалять при старте блобы текстур, на которые не ссылается ни один контейнер.
#define ASSET_CACHE_GC 0
// Папка кэша внутри deployed Resources, рядом со Scenes и Fonts.
#define ASSET_CACHE_FOLDER "Cache"

// ---------- Glyph meshlet building (fonts) ----------
#define GLYPH_MESHLET_MAX_VERTICES 128
#define GLYPH_MESHLET_MAX_TRIANGLES 128

// ---------- Debug draw ----------
#define DEBUG_SPHERE_SEGMENTS 32

// ---------- XeGTAO (Ultra preset, 3 soft denoise passes; heuristics below) ----------
// World-space occlusion radius in meters; bigger reaches further but
// exaggerates the depth-buffer heightfield mismatch on thin occluders.
#define XEGTAO_RADIUS 0.5f
// Companion heuristics, auto-tuned against ray-traced ground truth; the
// vendor defaults are kept. Final power is the effect strength:
// 1.0 = linear visibility, higher darkens mid-tones (vendor default 2.2).
#define XEGTAO_RADIUS_MULTIPLIER 1.457f
#define XEGTAO_FALLOFF_RANGE 0.615f
#define XEGTAO_SAMPLE_DISTRIBUTION_POWER 2.5f
#define XEGTAO_THIN_OCCLUDER_COMPENSATION 0.7f
#define XEGTAO_FINAL_VALUE_POWER 1.0f
// Lower samples coarser depth mips (less bandwidth, worse thin objects and
// temporal stability); below ~3.15 there is no measurable speedup.
#define XEGTAO_DEPTH_MIP_SAMPLING_OFFSET 3.15f
// Edge-aware blur strength of the spatial denoiser (high disables it).
#define XEGTAO_DENOISE_BLUR_BETA 0.2f

// ---------- Light fixtures (emissive geometry -> point lights) ----------
#define LIGHT_FIXTURE_THRESHOLD 2.5f
#define LIGHT_FIXTURE_INTENSITY_SCALE 0.5f
#define LIGHT_FIXTURE_MIN_INTENSITY 2.0f
#define LIGHT_FIXTURE_MAX_INTENSITY 15.0f

// ---------- Ray tracing ----------
// The debug view of the ray tracing foundation colours a pixel by how far its primary ray travelled
// before it found geometry, and this is the distance that maps to black: everything closer shows up
// against the miss colour, which is what makes the view readable at a glance.
#define RT_DEBUG_VIEW_DISTANCE 60.0f

// Instances the top level acceleration structure of the scene is created for. A scene that submits
// more rebuilds its structure, which replaces the handle the passes bound.
#define RT_INITIAL_TOP_LEVEL_INSTANCES 8192

// Bottom level structures a frame builds of the meshes whose ray tracing geometry arrived since the
// last one. A scene load hands over all of its meshes at once, and building them all inside that one
// submission piles up the acceleration structure builds, their scratch memory and the geometry
// uploads of the whole scene at once - which is enough to lose the device. Spreading them over the
// frames after the load keeps every submission small.
#define RT_MESH_BLAS_BUILDS_PER_FRAME 24

// ---------- DDGI (probe traced indirect light) ----------
// The probe grid the scene's indirect light is traced into: the volume covers this many probes per
// axis, this far apart, around the camera. Its origin snaps to the grid as the camera moves, so a
// probe keeps its world position while the plane crosses the scene, and every frame traces all of its
// rays - the volume in this integration carries no temporal history of its own.
// The probe grid is fitted to the scene that is being drawn, never to the camera: the counts below are
// the ceilings a fit may reach and the spacing is the resolution it asks for. A scene whose extent does
// not fit the ceiling spreads the spacing over the axis it does not fit, so the volume still covers the
// whole scene - covering less is what made the light of a fixed point change with the camera and put a
// visible edge on the hand-over between the traced light and the environment cube.
#define DDGI_PROBE_COUNT_MAX_X 32
#define DDGI_PROBE_COUNT_MAX_Y 16
#define DDGI_PROBE_COUNT_MAX_Z 32
#define DDGI_PROBE_SPACING 3.0f
// World units the fitted bounds grow by before probes are placed: a surface on the scene's own boundary
// still has a full set of probes around it.
#define DDGI_BOUNDS_MARGIN 4.0f
// How many frames may pass between two updates of the volume. The probes stand in a scene whose
// lighting is static, so what they trace only changes when that lighting does - and the atlases keep
// what the last update left in between, which is what lets the volume cover a whole scene instead of a
// box around the view. The interval is the safety net that catches a scene, sun or sky that changes.
// How often a volume with nothing new to say refreshes itself. It is what sets how long a wrong or
// half-settled probe can stand: the relocation that pulls probes out of geometry only lands on the
// update after the one whose rays found it, so the interval is the scene's settling time. A volume
// that covers less needs less: at the density above an update is cheap, so the safety refresh runs at
// a fifth of a second, not several.
#define DDGI_UPDATE_INTERVAL_FRAMES 128
// The grid is that many probes per axis, this far apart: 42 x 36 x 42 m around the camera, tall enough
// that the traced light reaches the street floor from any reasonable camera height.
#define DDGI_RAYS_PER_PROBE 144
// How many alpha masked cards (foliage, grilles) a probe ray steps past before it treats what it found
// as solid. The raster path clips those cards and the traced shadows see past them, so the light the
// probes carry has to as well - and the bound is what keeps a bush from costing a ray its whole budget.
// ---------- Ray traced reflections ----------
// How rough a surface may be for its reflection to be traced. Above this a single ray cannot say
// anything about the lobe that the prefiltered environment cube does not say better, and the pass
// writes nothing for the pixel (the shading keeps the cube there).
#define RT_REFLECTION_ROUGHNESS_MAX 0.09f
// The normal bias a reflection ray leaves its own surface with, so it cannot hit the triangle it
// started from.
#define RT_REFLECTION_NORMAL_BIAS 0.05f
#define RT_REFLECTION_MAX_DISTANCE 60.0f
// How much of the cube's prefiltered specular the traced sample replaces where the pass wrote one: one
// ray per pixel is noisy, so the cube keeps a share of the lobe.
#define RT_REFLECTION_WEIGHT 0.6f

#define DDGI_PROBE_MAX_ALPHA_HITS 4
// How far past a card a probe ray steps when it saw through one, in world units: far enough that
// rounding cannot hit the same card twice, small enough that nothing hides in the gap.
#define DDGI_PROBE_ALPHA_STEP 0.02f
#define DDGI_MAX_RAY_DISTANCE 100.0f
// Offsets of the shadow ray the probe trace starts with, along the surface normal and along the probe
// ray: they keep a probe that sits on a surface from hitting that surface.
#define DDGI_NORMAL_BIAS 0.25f
#define DDGI_VIEW_BIAS 0.1f
// What the volume hands the shading is scaled by this before it replaces the environment's ambient.
#define DDGI_INTENSITY 1.0f
// The share of a probe's previous frame each blend keeps (0 = this frame's rays alone). The volume sits
// in the scene, so a probe describes the same piece of the world every frame and its history is
// meaningful: it is what takes the per frame ray noise out of the ambient. The kernel drops the history
// itself where it is worthless - a probe that was black, a large lighting change - so a fresh volume
// converges within a few frames.
#define DDGI_HYSTERESIS 0.5f