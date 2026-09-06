export module Engine.App.ToggleButton;

export namespace app
{
  export class CToggleButton
  {
  public:
    bool poll(bool held) noexcept
    {
      const bool risingEdge = held && !m_prevHeld;
      m_prevHeld            = held;
      return risingEdge;
    }

  private:
    bool m_prevHeld = false;
  };
}