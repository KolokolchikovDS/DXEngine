// Octahedral encoding of a unit direction into a [0, 1] pair and back. The G-buffer stores the world
// normal and tangent this way, and everything that reads them decodes with the same pair of functions.

float2 encodeOctahedral(float3 direction)
{
  const float3 normalized  = normalize(direction);
  const float  denominator = max(1.0f, abs(normalized.x) + abs(normalized.y) + abs(normalized.z));
  float2 octahedral        = normalized.xy / denominator;
  if (normalized.z < 0.0f)
    octahedral = (1.0f - abs(octahedral.yx)) * select(1.0f, -1.0f, octahedral >= 0.0f);
  return octahedral * 0.5f + 0.5f;
}

float3 decodeOctahedral(float2 encoded)
{
  const float2 octahedral = encoded * 2.0f - 1.0f;
  float3 direction        = float3(octahedral, 1.0f - abs(octahedral.x) - abs(octahedral.y));
  if (direction.z < 0.0f)
    direction.xy = (1.0f - abs(direction.yx)) * select(1.0f, -1.0f, direction.xy < 0.0f);
  return normalize(direction);
}
