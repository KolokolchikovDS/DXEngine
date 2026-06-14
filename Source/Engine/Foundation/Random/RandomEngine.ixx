module;
#include <random>
export module Engine.Foundation.Random:RandomEngine;
import Engine.Foundation.CoreTypes;


namespace rnd
{
  export class CRandomEngine
  {
  public:
    static void setSeed(uint32 seed)
    {
      m_generator.seed(seed);
    }

    static void resetGenerator()
    {
      m_generator.seed(std::random_device{}());
    }

    static int32 getRandInt(int32 min, int32 max)
    {
      std::uniform_int_distribution<int32> dist{min, max};
      return dist(m_generator);
    }

    static float getRandFloat(float min, float max)
    {
      std::uniform_real_distribution<float> dist{min, max};
      return dist(m_generator);
    }

    static double getRandDouble(double min, double max)
    {
      std::uniform_real_distribution<double> dist{min, max};
      return dist(m_generator);
    }

    static double getRandNormal(double mean, double stddev)
    {
      std::normal_distribution<double> dist(mean, stddev);
      return dist(m_generator);
    }

    static double getRandExponential(double lambda)
    {
      std::exponential_distribution<double> dist(lambda);
      return dist(m_generator);
    }

    static bool getRandBool()
    {
      std::bernoulli_distribution dist(0.5);
      return dist(m_generator);
    }

  private:
    static inline thread_local std::mt19937 m_generator{std::random_device{}()};
  };
}