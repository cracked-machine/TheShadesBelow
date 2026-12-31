#include <Components/Persistent/IBasePersistent.hpp>

#include <nlohmann/json.hpp>

namespace Game::Cmp::Persist
{

void IBasePersistent::serialize_menu_fields( nlohmann::json &json_data ) const
{
  json_data["section"] = m_section;
  json_data["developer_only"] = m_developer_only;
  if ( not m_group.empty() ) { json_data["group"] = m_group; }
  if ( not m_group_hint.empty() ) { json_data["group_hint"] = m_group_hint; }
}

void IBasePersistent::deserialize_menu_fields( const nlohmann::json &json_data )
{
  m_section = json_data.value( "section", std::string{} );
  m_developer_only = json_data.value( "developer_only", false );
  m_group = json_data.value( "group", std::string{} );
  m_group_hint = json_data.value( "group_hint", std::string{} );
}

} // namespace Game::Cmp::Persist
