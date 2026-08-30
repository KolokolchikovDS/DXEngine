export module Engine.Foundation.Random;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RandomEngine;

export void setSeed(uint32 seed)
{
  rnd::setSeed(seed);
}

export void resetGenerator()
{
  rnd::resetGenerator();
}

export int32 getRandInt(int32 min, int32 max)
{
  return rnd::getRandInt(min, max);
}

export float getRandFloat(float min, float max)
{
  return rnd::getRandFloat(min, max);
}

export double getRandDouble(double min, double max)
{
  return rnd::getRandDouble(min, max);
}

export double getRandNormal(double mean, double stddev)
{
  return rnd::getRandNormal(mean, stddev);
}

export double getRandExponential(double lambda)
{
  return rnd::getRandExponential(lambda);
}

export bool getRandBool()
{
  return rnd::getRandBool();
}