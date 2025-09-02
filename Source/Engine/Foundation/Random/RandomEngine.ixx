export module Engine.Foundation.Random:RandomEngine;
import <random>;


namespace rnd
{
  export class CRandomEngine
  {
  public:
    static void setSeed(unsigned int seed)
    {
      m_generator.seed(seed);
    }

    static void resetGenerator()
    {
      m_generator.seed(std::random_device{}());
    }

    static int getRandInt(int min, int max)
    {
      std::uniform_int_distribution<int> dist{min, max};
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