#ifndef SRC_SYSTEMS_STORES_LIGHTNINGCOLOURSJSON_HPP__
#define SRC_SYSTEMS_STORES_LIGHTNINGCOLOURSJSON_HPP__

#include <Components/LightningColours.hpp>
#include <Utils/JsonDeserializer.hpp>

#include <nlohmann/json.hpp>

namespace Game::Sys::Detail
{

//! @brief Read a lightning entry's optional "colours" object: { "main": { r, g, b }, "branch": { r, g, b }, "flash":
//! { r, g, b, a } }, all three required when it is given. Used for the "lightning" side effects in items.json/npc.json
//! and the "lightning" apparatus effects in apparatus.json.
//! @param j The lightning entry.
//! @return Its colours, or the Cmp::LightningColours defaults without a "colours" object.
//! @throws std::runtime_error on a missing colour or a channel outside [0, 255].
inline Cmp::LightningColours make_lightning_colours( const nlohmann::json &j )
{
  if ( not j.contains( "colours" ) ) return {};
  const auto &colours = j.at( "colours" );
  return Cmp::LightningColours{
      .main = Utils::JsonDeserializer::get_rgb( colours, "main" ),
      .branch = Utils::JsonDeserializer::get_rgb( colours, "branch" ),
      .flash = Utils::JsonDeserializer::get_rgba( colours, "flash" ),
  };
}

} // namespace Game::Sys::Detail

#endif // SRC_SYSTEMS_STORES_LIGHTNINGCOLOURSJSON_HPP__
