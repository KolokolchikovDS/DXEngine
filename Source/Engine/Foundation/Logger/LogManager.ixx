export module Engine.Foundation.Logger:LogManager;
import :StringFormatter;
import :LogWriter;
import <string>;


namespace logger
{
  class CLogManager
  {
  public:
    template <typename... Ts>
    static void log(Ts&&... args)
    {
      m_formatter.createLog(std::forward<Ts>(args)...);
      m_writer.writeLog(m_formatter.getLog());
    }

    CStringFormatter& getFormatter() { return m_formatter; }

  private:
    static inline thread_local CStringFormatter m_formatter{};
    static inline thread_local CLogWriter m_writer;
  };
}