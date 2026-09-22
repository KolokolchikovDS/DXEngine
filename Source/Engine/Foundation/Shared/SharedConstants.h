#pragma once

#define VISIBLE_INSTANCE_PIXEL_THRESHOLD 2.0f
#define VISIBLE_MESHLET_PIXEL_THRESHOLD 1.5f
#define QUATERNION_COMPONENT_SCALE 32767.0f


#define MAX_MESHLET_VERTEXES 64
#define MAX_MESHLET_TRIANGLES 96
#define MIN_MESHLET_TRIANGLES 64


#define COMPUTE_GROUP_SIZE_X 64
#define AS_GROUP_SIZE 32
#define MAX_MS_DISPATCH_DIM 65535
#define MS_GROUP_X 256

#define MAX_LIGHTS 64

// RTXDI light buffer capacity: the local pool holds the light fixtures the scene publishes (the
// emissive mesh triangles will join the same pool), the infinite pool the sun. The sky is not a light
// there: its contribution stays with the image based lighting the shading already applies.
#define RTXDI_MAX_LOCAL_LIGHTS MAX_LIGHTS
#define RTXDI_MAX_INFINITE_LIGHTS 1

// Radius of the light buffer's spheres: the fixtures are point lights in the engine, and a small
// sphere is what gives them a finite area for the resampling to sample on.
#define RTXDI_SPHERE_LIGHT_RADIUS 0.05f
// The raster local shadows clip their own light's fixture away with the near plane of their shadow
// projection (SPOT_SHADOW_NEAR): a lamp stands inside its own light, and without that clip it would
// shade itself through its glass, its globe and its housing. The ray traced visibility of a local
// light has no such plane, so it gets the same blind zone - the rays of the resampling stop this far
// short of the light's centre, or every lamp of the night scene lights nothing at all.
#define RTXDI_LOCAL_LIGHT_VISIBILITY_CLIP 0.5f

// Sun CSM: 2x2 atlas tiles; cascade box fitted per view slice, texel-snapped.
#define SUN_CASCADE_COUNT 4

// Local shadow atlas: 2048 / 512 = 4x4 tiles; spots take 1 tile,
// point lights take 2 (dual-paraboloid front/back).
#define MAX_LOCAL_SHADOW_CASTERS 6
#define MAX_LOCAL_SHADOW_TILES 16

#define FRAME_COUNTERS_BUFFER_SIZE 1024
#define VISIBLE_INSTANCES_COUNTER_OFFSET 0
#define MESHLET_CANDIDATE_COUNTER_OFFSET 4
#define VISIBLE_MESHLETS_COUNTER_OFFSET 8
#define TRIANGLES_COUNTER_OFFSET 12
#define VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET 16
#define TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET 20
#define OCCLUDED_MESHLETS_COUNTER_OFFSET 24
// Frame-wide scene totals, accumulated in the late instance cull over every instance's selected LOD.
#define ALL_MESHLETS_COUNTER_OFFSET 28
#define ALL_TRIANGLES_COUNTER_OFFSET 32
// Per-stage meshlet culling rejections, counted in the late meshlet cull on first rejecting test.
#define CULLED_FRUSTUM_MESHLETS_COUNTER_OFFSET 36
#define CULLED_SUBPIXEL_MESHLETS_COUNTER_OFFSET 40
// Snapshot of the early-phase visible-instance count, taken by ResetCounters before the late
// phase appends after it. The overlay subtracts it to display the late (frame-total) count.
#define EARLY_VISIBLE_INSTANCES_COUNTER_OFFSET 48
// Snapshot of the early-phase meshlet-candidate count. The late cull processes only appended
// candidates at/after it, the update cull only the early ones before it, so per-stage
// statistics count every meshlet once.
#define EARLY_MESHLET_CANDIDATE_COUNTER_OFFSET 52
// Number of late-pass meshlets tested against the HZB.
#define HZB_TESTED_MESHLETS_COUNTER_OFFSET 68

// Culling pass phases. Passed via push constants to culling shaders.
#define CULL_PASS_EARLY 0
#define CULL_PASS_LATE 1
#define CULL_PASS_UPDATE 2
// Brute-force shadow wave: no frustum/HZB/subpixel/temporal/stats tests,
// every CPU-kept instance emits its shadow LOD.
#define CULL_PASS_SHADOW 3

// MeshletDepth view selector (shares push constants across depth passes).
#define VIEW_KIND_CAMERA 0
#define VIEW_KIND_SUN_CASCADE 1
#define VIEW_KIND_LOCAL_CASTER 2

// Visibility bitmask buffers are sized in uint32 words; one bit per entry.
#define VISIBILITY_UINTS_PER_ENTRY 32
#define MESHLET_VISIBILITY_UINTS 512 // 16 * 1024 meshlets, one bit each
#define MAX_VISIBLE_INSTANCES 262144
#define INSTANCE_VISIBILITY_UINTS (MAX_VISIBLE_INSTANCES / VISIBILITY_UINTS_PER_ENTRY)

// Ray tracing vertex layout: position and the first UV channel in float32, five floats per vertex.
// The acceleration structures reject the quantized half precision the meshlet pipeline stores, and
// the UV channel is what an alpha tested hit needs to look its own texture up.
#define RT_VERTEX_STRIDE_FLOATS 5

// Per instance data of the ray tracing scene (material and geometry offsets), one entry per render
// batch; covers the instance count the top level structure grows to, and the scene logs when a frame
// submits more batches than that.
#define RT_INSTANCE_DATA_CAPACITY 8192

// Ray traced sun shadows: the bias that lifts a shadow ray off the surface it starts on, the distance
// beyond which nothing can stand between a surface and the sun (the scenes are far smaller), how many
// alpha rejected hits one ray may walk through before it counts as blocked, and the step it advances
// beyond a rejected hit.
#define RT_SHADOW_NORMAL_BIAS 0.02f
#define RT_SHADOW_MAX_DISTANCE 2000.0f
#define RT_SHADOW_MAX_ALPHA_HITS 4
#define RT_SHADOW_RETRACE_EPSILON 0.01f