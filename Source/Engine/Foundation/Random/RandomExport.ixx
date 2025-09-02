export module Engine.Foundation.Random;
import :RandomEngine;

export void setSeed(unsigned int seed)
{
  rnd::CRandomEngine::setSeed(seed);
}

export void resetGenerator()
{
  rnd::CRandomEngine::resetGenerator();
}

export int getRandInt(int min, int max)
{
  return rnd::CRandomEngine::getRandInt(min, max);
}

export float getRandFloat(float min, float max)
{
  return rnd::CRandomEngine::getRandFloat(min, max);
}

export double getRandDouble(double min, double max)
{
  return rnd::CRandomEngine::getRandDouble(min, max);
}

export double getRandNormal(double mean, double stddev)
{
  return rnd::CRandomEngine::getRandNormal(mean, stddev);
}

export double getRandExponential(double lambda)
{
  return rnd::CRandomEngine::getRandExponential(lambda);
}

export bool getRandBool()
{
  return rnd::CRandomEngine::getRandBool();
}