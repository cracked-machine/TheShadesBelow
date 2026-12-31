#ifndef SRC_SYSTEMS_PERSISTSYSTEMIMPL_HPP__
#define SRC_SYSTEMS_PERSISTSYSTEMIMPL_HPP__

#include "PersistSystem.hpp"

#include <Components/Persistent/BasePersistent.hpp>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace Game::Sys
{

//! @copydoc PersistSystem::add(entt::registry&)
template <typename T>
T &PersistSystem::add( entt::registry &reg )
{
  if ( not reg.ctx().contains<T>() ) { reg.ctx().emplace<T>(); }
  return reg.ctx().get<T>();
}

//! @copydoc PersistSystem::add(entt::registry&,Args&&...)
template <typename T, typename... Args>
T &PersistSystem::add( entt::registry &reg, Args &&...args )
{
  if ( not reg.ctx().contains<T>() ) { reg.ctx().emplace<T>( std::forward<Args>( args )... ); }
  return reg.ctx().get<T>();
}

//! @copydoc PersistSystem::get(entt::registry&)
template <typename T>
T &PersistSystem::get( entt::registry &reg )
{
  if ( not reg.ctx().contains<T>() )
  {
    SPDLOG_CRITICAL( "Attempting to access non-existent persistent component: {}", typeid( T ).name() );
    throw std::runtime_error( "Persistent component not found: " + std::string( typeid( T ).name() ) );
  }
  return reg.ctx().get<T>();
}

//! @copydoc PersistSystem::add_component()
template <typename T>
void PersistSystem::save_component( entt::registry &reg )
{
  auto json_data = load_json_file( kPersistFilePath ); // ordered, so the other keys keep their place
  if ( not json_data )
  {
    SPDLOG_ERROR( "Failed to save {}: could not read {}", T{}.class_name(), kPersistFilePath );
    return;
  }
  ( *json_data )[T{}.class_name()] = get<T>( reg ).serialize();
  write_json_file( kPersistFilePath, *json_data );
}

template <typename T>
void PersistSystem::add_component()
{
  const std::string name = T{}.class_name();
  m_components[name].initialise = [this, name]( const nlohmann::json &json )
  {
    auto &cmp = Sys::PersistSystem::add<T>( reg() );
    cmp.deserialize( json );
    m_components[name].setting = make_setting_ref( cmp );
  };
}

template <typename T, typename... Args>
void PersistSystem::add_runtime_component( std::string section, Args &&...args )
{
  auto &cmp = Sys::PersistSystem::add<T>( reg(), std::forward<Args>( args )... );
  cmp.set_section( std::move( section ) );
  auto &component_ops = m_components[cmp.class_name()];
  component_ops.setting = make_setting_ref( cmp );
  component_ops.runtime_only = true;
}

template <typename T>
PersistSystem::SettingRef PersistSystem::make_setting_ref( T &cmp )
{
  SettingRef ref{ .component = &cmp, .vslider_setting = nullptr, };
  if constexpr ( std::is_base_of_v<Cmp::Persist::BasePersistent<int>, T> ) { ref.vslider_setting = &cmp; }
  return ref;
}

} // namespace Game::Sys

#endif // SRC_SYSTEMS_PERSISTSYSTEMIMPL_HPP__
