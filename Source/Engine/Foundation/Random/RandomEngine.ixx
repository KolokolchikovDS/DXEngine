module;
#include <random>
export module Engine.Foundation.RandomEngine;
import Engine.Foundation.CoreTypes;


namespace rnd
{
  thread_local std::mt19937 g_generator{std::random_device{}()};

  export void setSeed(uint32 seed)
  {
    g_generator.seed(seed);
  }

  export void resetGenerator()
  {
    g_generator.seed(std::random_device{}());
  }

  export int32 getRandInt(int32 min, int32 max)
  {
    std::uniform_int_distribution<int32> dist{min, max};
    return dist(g_generator);
  }

  export float getRandFloat(float min, float max)
  {
    std::uniform_real_distribution<float> dist{min, max};
    return dist(g_generator);
  }

  export double getRandDouble(double min, double max)
  {
    std::uniform_real_distribution<double> dist{min, max};
    return dist(g_generator);
  }

  export double getRandNormal(double mean, double stddev)
  {
    std::normal_distribution<double> dist(mean, stddev);
    return dist(g_generator);
  }

  export double getRandExponential(double lambda)
  {
    std::exponential_distribution<double> dist(lambda);
    return dist(g_generator);
  }

  export bool getRandBool()
  {
    std::bernoulli_distribution dist(0.5);
    return dist(g_generator);
  }
}