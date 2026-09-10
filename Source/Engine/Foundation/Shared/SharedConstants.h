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
#define CULLED_CONE_MESHLETS_COUNTER_OFFSET 44
// Snapshot of the early-phase visible-instance count, taken by ResetCounters before the late
// phase appends after it. The overlay subtracts it to display the late (frame-total) count.
#define EARLY_VISIBLE_INSTANCES_COUNTER_OFFSET 48
// Snapshot of the early-phase meshlet-candidate count. The late cull processes only appended
// candidates at/after it, the update cull only the early ones before it, so per-stage
// statistics count every meshlet once.
#define EARLY_MESHLET_CANDIDATE_COUNTER_OFFSET 52
// Detailed late-phase culling statistics: cone rejections split by screen-space meshlet size
// (below/above CONE_CULL_MIN_PIXEL_RADIUS) plus the number of meshlets that reached each test.
#define CONE_TESTED_MESHLETS_COUNTER_OFFSET 56
#define CONE_CULLED_SMALL_MESHLETS_COUNTER_OFFSET 60
#define CONE_CULLED_LARGE_MESHLETS_COUNTER_OFFSET 64
#define HZB_TESTED_MESHLETS_COUNTER_OFFSET 68

// Culling pass phases. Passed via push constants to culling shaders.
#define CULL_PASS_EARLY 0
#define CULL_PASS_LATE 1
#define CULL_PASS_UPDATE 2

// Visibility bitmask buffers are sized in uint32 words; one bit per entry.
#define VISIBILITY_UINTS_PER_ENTRY 32
#define MESHLET_VISIBILITY_UINTS 512 // 16 * 1024 meshlets, one bit each
#define MAX_VISIBLE_INSTANCES 262144
#define INSTANCE_VISIBILITY_UINTS (MAX_VISIBLE_INSTANCES / VISIBILITY_UINTS_PER_ENTRY)