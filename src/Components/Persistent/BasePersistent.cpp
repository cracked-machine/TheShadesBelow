#include <Components/Persistent/BasePersistent.hpp>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <string_view>

namespace Game::Cmp::Persist
{

void log_msg( const std::string &msg, const std::source_location &loc )
{
  if ( spdlog::default_logger()->should_log( spdlog::level::debug ) )
  {
    spdlog::log( spdlog::source_loc{ loc.file_name(), static_cast<int>( loc.line() ), loc.function_name() }, spdlog::level::debug, "{}", msg );
  }
}

void BasePersistent::serialize_menu_fields( nlohmann::json &json_data ) const
{
  if ( not m_longhint.empty() ) { json_data["longhint"] = m_longhint; }
  if ( not m_inlinehint.empty() ) { json_data["inlinehint"] = m_inlinehint; }
  json_data["section"] = m_section;
  json_data["developer_only"] = m_developer_only;
  if ( not m_group.empty() ) { json_data["group"] = m_group; }
}

void BasePersistent::deserialize_menu_fields( const nlohmann::json &json_data )
{
  m_longhint = json_data.value( "longhint", std::string{} );
  m_inlinehint = json_data.value( "inlinehint", std::string{} );
  m_section = json_data.value( "section", std::string{} );
  m_developer_only = json_data.value( "developer_only", false );
  m_group = json_data.value( "group", std::string{} );
}

float BasePersistent::format_step( const char *fmt )
{
  if ( fmt == nullptr ) return 0.001f;
  const std::string_view sv( fmt );
  const auto pct = sv.find( '%' );
  if ( pct == std::string_view::npos ) return 0.001f;
  const auto dot = sv.find( '.', pct );
  if ( dot == std::string_view::npos ) return 0.001f;

  int precision = 0;
  bool has_digits = false;
  for ( auto i = dot + 1; i < sv.size() and sv[i] >= '0' and sv[i] <= '9'; ++i )
  {
    precision = precision * 10 + ( sv[i] - '0' );
    has_digits = true;
  }
  if ( not has_digits ) return 1.f; // "%.f" means precision 0
  return std::pow( 10.f, -static_cast<float>( std::min( precision, 6 ) ) );
}

} // namespace Game::Cmp::Persist
