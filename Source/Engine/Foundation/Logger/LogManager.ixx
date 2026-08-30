module;
#include <utility>
export module Engine.Foundation.LogManager;
import Engine.Foundation.StringFormatter;
import Engine.Foundation.LogWriter;


namespace logger
{
  export class CLogManager
  {
  public:
    template <typename... Ts>
    void log(Ts&&... args)
    {
      m_formatter.createLog(std::forward<Ts>(args)...);
      writeLog(m_formatter.getLog());
    }

    CStringFormatter& getFormatter() { return m_formatter; }

  private:
    CStringFormatter m_formatter{};
  };
}