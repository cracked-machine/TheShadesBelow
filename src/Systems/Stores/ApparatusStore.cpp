#include <Systems/Stores/ApparatusStore.hpp>
#include <Systems/Stores/LightningColoursJson.hpp>
#include <Utils/JsonDeserializer.hpp>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Game::Sys
{

namespace
{

using Config = Cmp::University::ApparatusConfig;

Config::Room make_room( const std::string &value )
{
  if ( value == "electrical" ) return Config::Room::ELECTRICAL;
  if ( value == "mechanical" ) return Config::Room::MECHANICAL;
  throw std::runtime_error( std::format( "unknown room '{}', expected electrical or mechanical", value ) );
}

Cmp::Player::Mortality::State make_death( const std::string &value )
{
  using State = Cmp::Player::Mortality::State;
  if ( value == "shocked" ) return State::SHOCKED;
  if ( value == "squished" ) return State::SQUISHED;
  if ( value == "ignited" ) return State::IGNITED;
  if ( value == "skewered" ) return State::SKEWERED;
  if ( value == "suffocated" ) return State::SUFFOCATED;
  throw std::runtime_error( std::format( "unknown player_death '{}', expected shocked, squished, ignited, skewered or suffocated", value ) );
}

//! @brief The bounds a number read by make_number() must keep to.
struct Range
{
  float min{ 0.f };
  float max{ std::numeric_limits<float>::max() };
  //! @brief Whether min itself is allowed.
  bool min_inclusive{ true };
  //! @brief Whether max itself is allowed.
  bool max_inclusive{ true };
};
//! @brief >= 0
constexpr Range kNonNegative{};
//! @brief > 0
constexpr Range kPositive{
    .min_inclusive = false,
};
//! @brief [0, 1]
constexpr Range kUnit{
    .max = 1.f,
};

//! @brief Read a number from an object. Throws on a missing key or a value outside the range.
//! @param where The object's name, for the error message.
float make_number( const nlohmann::json &j, std::string_view where, const char *key, Range range )
{
  const float value = j.at( key ).get<float>();
  const bool above_min = range.min_inclusive ? value >= range.min : value > range.min;
  const bool below_max = range.max_inclusive ? value <= range.max : value < range.max;
  if ( not above_min or not below_max )
  {
    std::string bounds = std::format( "{} {}", range.min_inclusive ? ">=" : ">", range.min );
    if ( range.max < std::numeric_limits<float>::max() ) bounds += std::format( " and {} {}", range.max_inclusive ? "<=" : "<", range.max );
    throw std::runtime_error( std::format( "{} {} {} must be {}", where, key, value, bounds ) );
  }
  return value;
}

//! @brief Read a phase's "shake" object.
//! @param where The phase's name, for the error message.
Config::Shake make_shake( const nlohmann::json &j, std::string_view where )
{
  const std::string shake_where = std::format( "{} shake", where );
  const auto &shake = j.at( "shake" );
  return Config::Shake{
      .start_px = make_number( shake, shake_where, "start_px", kNonNegative ),
      .end_px = make_number( shake, shake_where, "end_px", kNonNegative ),
  };
}

//! @brief Read the "warmup" "tint" object.
Config::Tint make_tint( const nlohmann::json &j )
{
  constexpr std::string_view kWhere = "warmup tint";
  return Config::Tint{
      .colour = Utils::JsonDeserializer::get_rgb( j, "colour" ),
      .strength = make_number( j, kWhere, "strength", kUnit ),
      .pulse_hz = make_number( j, kWhere, "pulse_hz", kPositive ),
      .trough = make_number( j, kWhere, "trough", kUnit ),
      .fade_rate = make_number( j, kWhere, "fade_rate", kPositive ),
      .off_strength = make_number(
          j,
          kWhere,
          "off_strength",
          Range{
              .max = 1.f,
              .max_inclusive = false,
          }
      ),
      .edge_cells = make_number( j, kWhere, "edge_cells", kNonNegative ),
      .add_weight = make_number( j, kWhere, "add_weight", kNonNegative ),
  };
}

//! @brief Read the "warmup" object.
Config::Warmup make_warmup( const nlohmann::json &j )
{
  return Config::Warmup{
      .duration = sf::seconds( make_number( j, "warmup", "duration", kPositive ) ),
      .sfx = j.at( "sfx" ).at( "loop" ).get<std::string>(),
      .shake = make_shake( j, "warmup" ),
      .tint = make_tint( j.at( "tint" ) ),
  };
}

//! @brief Read the "activation" object.
Config::Activation make_activation( const nlohmann::json &j )
{
  const auto &damage = j.at( "damage" );
  const auto make_damage = [&]( const char *key )
  {
    const int value = damage.at( key ).get<int>();
    if ( value < 0 ) throw std::runtime_error( std::format( "activation damage {} {} must be >= 0", key, value ) );
    return value;
  };
  Config::Activation activation{
      .duration = sf::seconds( make_number( j, "activation", "duration", kPositive ) ),
      .sfx = j.at( "sfx" ).at( "loop" ).get<std::string>(),
      .shake = make_shake( j, "activation" ),
      .player_damage = make_damage( "player" ),
      .npc_damage = make_damage( "npc" ),
      .damage_interval = sf::seconds( make_number( damage, "activation damage", "interval", kPositive ) ),
      .player_death = make_death( damage.at( "player_death" ).get<std::string>() ),
      .npc_death_anim = Sys::SpriteKey( damage.at( "npc_death_anim" ).get<std::string>() ),
      .npc_death_sfx = damage.at( "npc_death_sfx" ).get<std::string>(),
  };

  const auto &effect = j.at( "effect" );
  const auto type = effect.at( "type" ).get<std::string>();
  if ( type == "lightning" )
  {
    activation.effect = Config::Effect::LIGHTNING;
    activation.lightning_colours = Detail::make_lightning_colours( effect );
  }
  else if ( type == "steam" )
  {
    activation.effect = Config::Effect::STEAM;
    activation.steam_spread_interval = sf::seconds( make_number( effect, "activation effect", "spread_interval", kPositive ) );
  }
  else { throw std::runtime_error( std::format( "unknown activation effect type '{}', expected lightning or steam", type ) ); }
  return activation;
}

//! @brief Read the "deactivation" object.
Config::Deactivation make_deactivation( const nlohmann::json &j )
{
  return Config::Deactivation{
      .duration = sf::seconds( make_number( j, "deactivation", "duration", kPositive ) ),
      .sfx_end_pitch = make_number( j.at( "sfx" ), "deactivation sfx", "end_pitch", kPositive ),
  };
}

//! @brief Read one apparatus.json entry. Throws on a missing key or a bad value.
Config make_config( const nlohmann::json &j )
{
  Config config;
  config.room = make_room( j.at( "room" ).get<std::string>() );
  config.sprite = Sys::SpriteKey( j.at( "sprite" ).at( "name" ).get<std::string>() );
  if ( j.contains( "overlay" ) ) { config.overlay = Sys::SpriteKey( j.at( "overlay" ).at( "sprite" ).at( "name" ).get<std::string>() ); }
  config.unlock_delay = sf::seconds( make_number( j, "apparatus", "unlock_delay", kNonNegative ) );
  config.warmup = make_warmup( j.at( "warmup" ) );
  config.activation = make_activation( j.at( "activation" ) );
  config.deactivation = make_deactivation( j.at( "deactivation" ) );
  return config;
}

} // namespace

ApparatusStore::ApparatusStore( std::filesystem::path json_file_path )
    : StoreSingleton<ApparatusStore, Cmp::University::ApparatusConfig>( std::move( json_file_path ) )
{
  init_store();
  SPDLOG_DEBUG( "ApparatusStore initialized" );
}

std::vector<ApparatusStore::key_type> ApparatusStore::get_for_room( Cmp::University::ApparatusConfig::Room room ) const
{
  std::vector<key_type> keys;
  for ( const auto &[key, config] : m_store )
  {
    if ( config.room == room ) keys.push_back( key );
  }
  std::ranges::sort( keys );
  return keys;
}

void ApparatusStore::init_store()
{
  nlohmann::json json = Utils::JsonDeserializer::load_json_file( m_json_file_path );
  for ( const auto &[key, value] : json.items() )
  {
    try
    {
      m_store.emplace( key_type( key ), make_config( value ) );
    } catch ( const std::exception &e )
    {
      throw std::runtime_error( std::format( "{}: {}: {}", m_json_file_path.string(), key, e.what() ) );
    }
    SPDLOG_DEBUG( "Loaded apparatus: {}", key );
  }
  SPDLOG_DEBUG( "Apparatus store loaded with {} entries", m_store.size() );
}

} // namespace Game::Sys
