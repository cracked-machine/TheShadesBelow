#ifndef SRC_COMPONENTS_NPC_GRASSSLOWDOWN_HPP__
#define SRC_COMPONENTS_NPC_GRASSSLOWDOWN_HPP__

namespace Game::Cmp::Npc
{

//! @brief How much grass (Cmp::Plant::Grass) slows an NPC, see "movement": { "grass_slowdown" } in npc.json.
//! 0.0 is no slowdown, 1.0 blocks the NPC from entering grass. In grass its speed is multiplied by 1 - value.
class GrassSlowdown
{
public:
  explicit GrassSlowdown( float value )
      : m_value( value )
  {
  }

  [[nodiscard]] float get_value() const { return m_value; }
  void set_value( float value ) { m_value = value; }

  //! @brief Whether the NPC can't enter grass at all.
  [[nodiscard]] bool is_blocked() const { return m_value >= 1.0f; }

private:
  float m_value;
};

} // namespace Game::Cmp::Npc

#endif // SRC_COMPONENTS_NPC_GRASSSLOWDOWN_HPP__
