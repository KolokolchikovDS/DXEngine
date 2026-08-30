#pragma once


uint hash(uint value)
{
  value ^= value >> 16;
  value *= 0x7feb352d;
  value ^= value >> 15;
  value *= 0x846ca68b;
  value ^= value >> 16;
  return value;
}

float3 debugColor(uint id)
{
  uint hashedId = hash(id);

  return float3(
      float((hashedId >> 0) & 255) / 255.0,
      float((hashedId >> 8) & 255) / 255.0,
      float((hashedId >> 16) & 255) / 255.0);
}