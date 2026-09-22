// Octahedral encoding of a unit direction into a [0, 1] pair and back. The G-buffer stores the world
// normal and tangent this way, and everything that reads them decodes with the same pair of functions.

float2 encodeOctahedral(float3 direction)
{
  // Placeholder vertex data (a mesh that carries no tangent frame) can hand a zero length or a non
  // finite direction in, and the normalize below answers with a NaN that the G-buffer then carries into
  // every consumer of the surface. Such a direction has no octahedral image, so the +Z pole stands in
  // for it: a wrong frame shades a wrong normal map, a NaN shades everything.
  const float lengthSq = dot(direction, direction);
  if (!(lengthSq > 0.0f) || !all(isfinite(direction)))
    return float2(0.5f, 0.5f);

  const float3 normalized  = normalize(direction);
  const float  denominator = max(1.0f, abs(normalized.x) + abs(normalized.y) + abs(normalized.z));
  float2 octahedral        = normalized.xy / denominator;
  if (normalized.z < 0.0f)
  {
    // The fold mirrors the lower hemisphere across the diamond edge; the sign is per component, and the
    // components differ in sign along that edge. select(1.0f, -1.0f, octahedral >= 0.0f) collapses the
    // vector condition to its first component under dxc, so it negated the pair and stored a direction
    // near the equator as its opposite.
    const float foldSignX = octahedral.x >= 0.0f ? 1.0f : -1.0f;
    const float foldSignY = octahedral.y >= 0.0f ? 1.0f : -1.0f;
    octahedral            = (1.0f - abs(octahedral.yx)) * float2(foldSignX, foldSignY);
  }
  return octahedral * 0.5f + 0.5f;
}

float3 decodeOctahedral(float2 encoded)
{
  const float2 octahedral = encoded * 2.0f - 1.0f;
  float3 direction        = float3(octahedral, 1.0f - abs(octahedral.x) - abs(octahedral.y));
  if (direction.z < 0.0f)
  {
    const float foldSignX = direction.x >= 0.0f ? 1.0f : -1.0f;
    const float foldSignY = direction.y >= 0.0f ? 1.0f : -1.0f;
    direction.xy          = (1.0f - abs(direction.yx)) * float2(foldSignX, foldSignY);
  }
  return normalize(direction);
}
