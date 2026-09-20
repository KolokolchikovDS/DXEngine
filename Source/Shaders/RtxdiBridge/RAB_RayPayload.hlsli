// RAB_RayPayload.hlsli — the ray payload of the bridge's ray traced shaders.
//
// There are none: this integration traces inline ray queries, which hand their result back through the
// RayQuery object instead of a payload, and the only question its rays ask is whether anything blocked
// them (see RAB_RTShaders.hlsli). The struct stays so that a future pass with hit shaders has one
// place to describe what a hit carries.

#ifndef RAB_RAY_PAYLOAD_HLSLI
#define RAB_RAY_PAYLOAD_HLSLI

struct RAB_RayPayload
{
  uint unused;
};

#endif // RAB_RAY_PAYLOAD_HLSLI
