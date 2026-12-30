#ifndef SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
#define SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__

#include <Components/University/LeverPath.hpp>
#include <Components/University/StructureBase.hpp>
#include <PathFinding/SmartPointers.hpp>
#include <Systems/BaseSystem.hpp>
#include <Systems/ProcGen/UniversityLeverRouter.hpp>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <entt/entity/entity.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <random>
#include <utility>
#include <vector>

// clang-format off
namespace Game::Sprites { class SpriteSheet; }
namespace Game::Scene { class SceneData; }
// clang-format on

namespace Game::Sys::ProcGen
{

//! @brief Generates the university scene's building: a maze of corridors, with typed rooms packed into the space between.
//! @details Each structure is recorded as a component on its own entity as it's made, as the crypt does: a
//!          Cmp::University::ObjectiveRoom, Cmp::University::Room (tagged with its type) or Cmp::University::CorridorBlock
//!          (one per corridor cell). Generation runs in phases over a per-cell mask of the map:
//!          0. Scene structures. The scene's own walls (the boundary, and the walls of any authored room) are marked, and
//!             every objective cell (levelgen "objective" tile) becomes part of an authored room (the ObjectiveRoom) that
//!             nothing below touches. Each gap in its wall ring is a doorway.
//!          1. Corridors, Cmp::Persist::UniversityCorridorWidth cells wide. The spawn area becomes corridor and the first
//!             hub; up to Cmp::Persist::UniversityCorridorHubMaxCount more hubs (corridor junctions) are placed at random,
//!             Cmp::Persist::UniversityCorridorHubClearance cells apart. L-shaped corridors join them along a minimum
//!             spanning tree, plus Cmp::Persist::UniversityCorridorExtraLinks percent extra links to make loops. The spawn
//!             area gets a corridor out of its N, E and S sides to the nearest hub that way, and every ObjectiveRoom
//!             doorway a straight stub out of it and a corridor to the nearest hub. Corridors are routed around the
//!             ObjectiveRoom.
//!          2. Walls. Every empty cell bordering a corridor (8-neighbourhood) becomes a wall.
//!          3. Rooms. The largest empty rectangle left is repeatedly packed with a room in one of its corners, sharing
//!             walls with its neighbours: a main room while any type is under Cmp::Persist::UniversityMainRoomMaxCount
//!             (Cmp::University::ElectricalLab, Cmp::University::MechanicalLab and Cmp::University::AdminOffice taking
//!             turns, interior area within [Cmp::Persist::UniversityRoomMinArea, Cmp::Persist::UniversityRoomMaxArea]),
//!             else a small Cmp::University::UtilityRoom up to Cmp::Persist::UniversityUtilityRoomMaxCount. A room is only
//!             made where its walls touch a corridor or an earlier room, so every room can be reached; a main room only
//!             where a wall touches a corridor, so its lever or chest line can reach it. Once both counts are
//!             reached, the space left over is walled in (FILL).
//!          4. Doors. On every room side, the centre of the longest stretch of wall facing a corridor (else an earlier
//!             room, else a later one) becomes a doorway with a door (Cmp::University::RoomDoor, see
//!             Factory::University::create_door()), randomly open or closed. A wall shared by two rooms gets one door at most.
//!             Then the sides still without a door are linked to nearby rooms' sides by corridors through the
//!             walled-in space, up to Cmp::Persist::UniversityRoomLinkMaxLength cells long (see link_rooms()).
//!          4b. Secret passages. Up to Cmp::Persist::UniversitySecretPassageMaxCount straight runs of walled-in space
//!             between two corridors, as wide as a corridor and up to Cmp::Persist::UniversitySecretPassageMaxLength cells
//!             long, one per region of the map at most, become secret passages (Cmp::University::SecretPassage, see add_secret_passages()). The corridor
//!             walls at each end are their doors.
//!          5. Every wall cell becomes a blocking "sprite.university.building.wall.main" wall, with a
//!             "sprite.university.building.wall.cap" in the cell above (same scheme as VillageBuildingGenerator). Walls
//!             and caps are added to the scene's reserved grid. A secret passage's doors are built the same way with the
//!             "sprite.university.building.secret.main" and ".cap" sprites, and tagged Cmp::University::SecretPassageDoor.
//!          6. Apparatus, levers and doors. Every electrical and mechanical lab gets an apparatus
//!             (Cmp::University::Apparatus, a random res/json/apparatus.json entry for its room type that fits) centred in
//!             it, with a free cell all round. The ObjectiveRoom's doorways are closed with blocking
//!             "sprite.university.door" doors (Cmp::University::ObjectiveDoor). Every main room gets a
//!             "sprite.university.lever" (Cmp::University::Lever: electrical and mechanical labs, starting the room's
//!             apparatus) or "sprite.university.chest" (Cmp::University::Chest: admin offices), with a line from the
//!             central door (Cmp::University::LeverPath, see UniversityLeverRouter): the wires group leads to the
//!             electrical labs, the pipes group to the mechanical labs and the admin group to the admin offices. The
//!             lines keep to the main corridors, entering only the room they lead to; a room without a door onto them is
//!             reached through room links and utility rooms, never another main room. Lines of one group form a tree and never
//!             cross; a line may cross another group's straight across. A chest stands on its office's north, east or
//!             west edge, like the passage key chests (see step 7). A lever is kept a free cell away from its
//!             apparatus, and its line clear of it. An apparatus whose room gets no lever is removed again. The lines
//!             placed per group are logged against Cmp::Persist::UniversityMainRoomMaxCount.
//!          7. Storage, then decorations, along the north, east and west edges of the main rooms. Storage first: up to
//!             Cmp::Persist::UniversityTntBarrelMaxCount blocking "sprite.university.tntbarrel" barrels
//!             (Cmp::University::TntBarrel) in each electrical and mechanical lab, and up to
//!             Cmp::Persist::UniversityPassageKeyMaxCount blocking "sprite.university.chest" passage key chests
//!             (Cmp::University::PassageKeyChest) in each admin office. Then blocking "sprite.university.furniture.desk"
//!             desks (Cmp::University::Desk), Cmp::Persist::UniversityDeskChance percent of the free edge cells. Each desk
//!             has "sprite.university.decoration.books" or "sprite.university.decoration.glassware" on it
//!             (Cmp::Persist::UniversityDeskDecorationChance percent), or nothing. Neither stands beside a doorway, on a
//!             lever line, or where it would cut part of its room off; a desk never directly above or below another.
//!          Each structure entity and each wall, cap and scene wall entity is added to the building grid at its cells, for
//!          Utils::University's lookups. A second generate() call replaces the structures and doors of the first.
class UniversityBuildingGenerator : public BaseSystem
{
public:
  //! @brief Construct a new UniversityBuildingGenerator object
  UniversityBuildingGenerator( entt::registry &reg, sf::RenderWindow &window, Audio::SoundBank &sound_bank )
      : BaseSystem( reg, window, sound_bank )
  {
  }

  //! @brief Set the scene-owned grids used by generate().
  //! @param reserved_sm Scene structures: hubs avoid them, and every wall/cap/closed door is added to it.
  //! @param item_sm Ground world items: hubs avoid them.
  //! @param world_tile_sm World tile lookup: wall cells reuse an existing world tile, new ones are added to it.
  //! @param building_sm The building's structure and wall entities, by cell; cleared and refilled by generate().
  void init(
      const PathFinding::SpatialHashGridSharedPtr &reserved_sm, const PathFinding::SpatialHashGridSharedPtr &item_sm,
      const PathFinding::SpatialHashGridSharedPtr &world_tile_sm, const PathFinding::SpatialHashGridSharedPtr &building_sm
  );

  //! @brief Generate the corridors, the rooms between them, their doors and all their walls.
  //! @param map_grid_size Map size in grid cells.
  //! @param spawn_cells The player spawn area in grid cells; it becomes corridor.
  //! @param objective_cells Interior cells of the scene's authored rooms (levelgen "objective" tiles), in grid cells.
  void generate( const Scene::SceneData &scene_data, const std::vector<sf::Vector2i> &objective_cells );

  //! @brief Whether a cell (grid space) is walled-in fill with walls all round, from the last generate(). It blocks, but has
  //!        no wall or cap sprite of its own, no cap is drawn over it, and the scene gives it no floor: it is left blank.
  [[nodiscard]] bool is_hidden_fill( sf::Vector2i cell ) const;

private:
  //! @brief What a mask cell holds. WALL is created dynamically as an entity, FILL is leftover space walled in (built as a
  //!        WALL, but room links and secret passages may be carved through it), BOUNDARY uses the scene data, OBJECTIVE is
  //!        the final objective room. SECRET is a secret passage door (built as a WALL with the secret sprites), PASSAGE
  //!        the floor between its doors.
  enum class CellKind : std::uint8_t { EMPTY, ROOM, CORRIDOR, DOOR, WALL, FILL, BOUNDARY, OBJECTIVE, SECRET, PASSAGE };

  //! @brief Placement attempts before giving up on reaching the hub count.
  static constexpr int kMaxAttempts{ 3000 };
  //! @brief Minimum interior width/height in grid cells of a main room.
  static constexpr int kMinInteriorSide{ 3 };
  //! @brief Maximum ratio between the longer and shorter interior side of a main room.
  static constexpr int kMaxInteriorSideRatio{ 3 };
  //! @brief Smallest interior width/height in grid cells of a utility room.
  static constexpr int kUtilityMinSide{ 3 };
  //! @brief Largest interior width/height in grid cells of a utility room.
  static constexpr int kUtilityMaxSide{ 5 };
  //! @brief Cells of wall kept between any two secret passages, so none run side by side or touch.
  static constexpr int kSecretPassageGap{ 3 };
  //! @brief Extra cost of a turn in route_corridor(), so routed corridors run straight where they can.
  static constexpr int kTurnCost{ 8 };
  //! @brief m_room_ids value of a cell outside every room.
  static constexpr std::size_t kNoRoom{ std::numeric_limits<std::size_t>::max() };
  //! @brief The main room types, in the order they take turns to be placed.
  static constexpr std::array<Cmp::University::LeverPath::Group, 3> kMainRoomTypes{
      Cmp::University::LeverPath::Group::WIRES,
      Cmp::University::LeverPath::Group::PIPES,
      Cmp::University::LeverPath::Group::ADMIN,
  };

  //! @brief Read the generation settings, clear the per-call state and destroy the structures and doors of any earlier
  //!        call, ready for a map of the given size.
  void reset( sf::Vector2u map_grid_size );

  //! @brief A uniform random int in [lo, hi], from the generator seeded by reset(); hi below lo gives lo.
  int roll( int lo, int hi );

  //! @brief Mark every empty cell holding a scene wall (Cmp::Wall), e.g. the boundary, as BOUNDARY.
  void mark_boundary();

  //! @brief Mark the authored rooms' interiors as OBJECTIVE, and create a Cmp::University::ObjectiveRoom for each, with its
  //!        doorways.
  //! @param objective_cells Interior cells of the authored rooms, in grid cells.
  void mark_objective_rooms( const std::vector<sf::Vector2i> &objective_cells );

  //! @brief Mark the spawn area as corridor and make it the first hub, then place the random hubs, see the class details.
  void place_hubs();

  //! @brief Whether a hub's corridor-wide block fits: clear of the other hubs, the spawn area, the authored rooms and the
  //!        approach to their doorways by the hub clearance, and of the scene walls and anything in the reserved and item
  //!        grids.
  [[nodiscard]] bool can_place_hub( const sf::IntRect &block ) const;

  //! @brief The hub nearest `from` (Manhattan) lying past the corridor at `from` heading `dir`, else the nearest at all.
  //! @param include_spawn Whether the spawn hub (the first) may be picked.
  [[nodiscard]] std::optional<sf::Vector2i> nearest_hub( sf::Vector2i from, sf::Vector2i dir, bool include_spawn ) const;

  //! @brief Carve a corridor out of each of the spawn area's N, E and S sides to the nearest hub that way.
  void connect_spawn();

  //! @brief Join the random hubs by corridors along a minimum spanning tree, plus the extra links.
  void connect_hubs();

  //! @brief Carve each authored room doorway, a straight stub out of it and a corridor to the nearest hub.
  void connect_objective_doorways();

  //! @brief Carve a corridor-wide L-shaped corridor between two anchors (top-left cells of corridor-wide blocks), the
  //!        preferred shape first, else the other, else routed around the authored rooms by route_corridor().
  void carve_corridor( sf::Vector2i from, sf::Vector2i to, bool horizontal_first );

  //! @brief The two legs of an L-shaped corridor between two anchors, meeting at the corner.
  [[nodiscard]] std::array<sf::IntRect, 2> corridor_legs( sf::Vector2i from, sf::Vector2i to, bool horizontal_first ) const;

  //! @brief The anchors of a corridor between two anchors that never crosses an authored room or scene wall (Dijkstra over
  //!        the anchor cells, with kTurnCost per turn); empty if there is none.
  [[nodiscard]] std::vector<sf::Vector2i> route_corridor( sf::Vector2i from, sf::Vector2i to ) const;

  //! @brief The part of `cells` that new floor may go on, see is_carvable().
  [[nodiscard]] sf::IntRect carvable( const sf::IntRect &cells ) const;

  //! @brief Whether the carvable part of `cells` holds an authored room or scene wall cell.
  [[nodiscard]] bool is_carve_blocked( const sf::IntRect &cells ) const;

  //! @brief Mark the empty, carvable cells of `cells` as CORRIDOR.
  void carve( const sf::IntRect &cells );

  //! @brief Mark every empty cell bordering a corridor (8-neighbourhood) as WALL.
  void mark_walls();

  //! @brief Pack the empty space left with rooms, see the class details.
  void pack_rooms();

  //! @brief The largest rectangle of empty, carvable cells, if any (the first found, row by row, on a tie).
  [[nodiscard]] std::optional<sf::IntRect> largest_empty_rect() const;

  //! @brief A main room interior size that fits within `space`, if one can be rolled.
  [[nodiscard]] std::optional<sf::Vector2i> roll_main_size( sf::Vector2i space, int min_area, int max_area );

  //! @brief Mark a room's interior ROOM and the empty cells of its wall ring WALL, then create its entity: a
  //!        Cmp::University::Room plus the given type tag.
  template <typename Tag>
  void add_room( const sf::IntRect &interior );

  //! @brief Mark every empty cell of `cells` as FILL.
  void wall_in( const sf::IntRect &cells );

  //! @brief Wall in the building's empty space left over; the empty space outside it (reached from the map edge without
  //!        crossing a wall) stays as it is.
  void wall_leftovers();

  //! @brief Create a Cmp::University::CorridorBlock for every corridor cell, one corridor id per connected region.
  //! @return The number of corridor cells.
  std::size_t add_corridor_blocks();

  //! @brief The best stretch of a room's wall on one side for a door, see door_run().
  struct DoorRun
  {
    //! @brief The centre cell of the stretch: the door cell.
    sf::Vector2i cell;
    //! @brief Whether the stretch already holds a door.
    bool has_door{ false };
  };

  //! @brief The best stretch of wall on the `outward` side of a room interior to put a door in: runs of wall (or door) cells
  //!        with a corridor or another room's interior beyond them, a run per neighbour. A corridor is best, then a room
  //!        made earlier than `room_id`, then a later one; then the longest, then the first.
  [[nodiscard]] std::optional<DoorRun> door_run( const sf::IntRect &interior, sf::Vector2i outward, std::size_t room_id ) const;

  //! @brief Open a doorway with a door on every room side with a door_run(), unless that run already holds one.
  //! @return The number of doors.
  std::size_t add_room_doors();

  //! @brief Make a wall cell of a room a doorway with a door (randomly open or closed), shared with the room past it if any.
  //! @param room_id The room's Room::id.
  //! @param outward The step out of the room through the cell.
  void add_door( std::size_t room_id, sf::Vector2i cell, sf::Vector2i outward );

  //! @brief Link the unused sides of nearby rooms: from every room side without a door, the shortest path (at most
  //!        Cmp::Persist::UniversityRoomLinkMaxLength cells) through the leftover FILL to a side without a door of another
  //!        room becomes a corridor as wide as the others, with a door at each end. The path keeps a wall on every side.
  //! @return The number of links.
  std::size_t link_rooms();

  //! @brief Turn up to Cmp::Persist::UniversitySecretPassageMaxCount straight runs of FILL into secret passages: each
  //!        joins two corridors, as wide as a corridor, through at most Cmp::Persist::UniversitySecretPassageMaxLength
  //!        cells of FILL with no floor around them, between a stretch of each corridor's wall. The FILL becomes PASSAGE
  //!        and the two wall stretches SECRET, its doors. The map is split into Cmp::Persist::UniversitySecretPassageMaxCount
  //!        regions of about the same size, each getting at most one passage (the region holding its centre), and
  //!        passages are kept kSecretPassageGap cells apart; none stands beside a room doorway. Logs how many regions got
  //!        one.
  //! @return The number of passages.
  std::size_t add_secret_passages();

  //! @brief Whether a cell kind is built as a wall: WALL, FILL or SECRET.
  static bool is_wall( CellKind kind );

  //! @brief Every component of type T, in the order they were created (entt views iterate newest first). The pointers
  //!        stay valid until the next T is created.
  template <typename T>
  [[nodiscard]] std::vector<const T *> in_creation_order() const;

  //! @brief Add an entity to the building grid at a cell (a no-op without the grid).
  void add_to_building_grid( entt::entity e, sf::Vector2i cell );

  //! @brief Create the wall and cap entities of every building wall cell.
  void build_wall_entities();

  //! @brief Put an apparatus in the centre of every electrical and mechanical lab, see the class details.
  //! @return The number of apparatus.
  std::size_t place_apparatus();

  //! @brief Close every authored room doorway, and put a lever or chest in every main room, each with a line to it from
  //!        the central door: the doorway nearest the spawn area. Leaves the doorways open if none fits, so the authored
  //!        rooms can always be entered.
  void place_levers_and_doors();

  //! @brief Destroy every apparatus place_levers_and_doors() gave no lever, which could never be started.
  //! @return The number of apparatus left.
  std::size_t remove_unlevered_apparatus();

  //! @brief Per lever path group: one random cell per main room of that type that a lever or chest could go in, in random
  //!        order. Each is reachable from the spawn area and not under a wall cap. A lever's best is a cell with only its own
  //!        room's floor around it, so it never blocks a doorway or splits the room; else one against a wall, but not just
  //!        inside a doorway. An admin office's chest is on an edge cell (edge_cells()) a storage tile could stand on
  //!        (can_place_storage()). In a room with an apparatus it is a free cell away from it (else just clear of it), and its spur
  //!        doesn't cross it. Marks a spur to each in `floor`: from the room's door onto the main corridors (those reached
  //!        from the central door) nearest it, straight in, then across; for a room with no such door, the shortest way
  //!        out to them through room links, doors and utility rooms, never another main room. Drops those the lines can't
  //!        reach from the central door over `floor`.
  //! @param floor The router's floor: the corridors and the doors onto them.
  [[nodiscard]] UniversityLeverRouter::Candidates lever_candidates( std::vector<bool> &floor, const sf::IntRect &central_door );

  //! @brief Per cell, row-major: whether it can be reached over the floor from the spawn area, through the room
  //!        doorways whether their doors are open or not, without passing through an authored room.
  [[nodiscard]] std::vector<bool> reachable_from_spawn() const;

  //! @brief A main room's cells along its north edge, and its west and east edges below that, which storage and
  //!        decorations stand along. The south edge sits under the wall caps.
  [[nodiscard]] static std::vector<sf::Vector2i> edge_cells( const sf::IntRect &interior );

  //! @brief Put TNT barrels in the labs and passage key chests in the admin offices, along their edges, see the class
  //!        details.
  //! @return The number of barrels and of chests.
  std::pair<std::size_t, std::size_t> place_room_storage();

  //! @brief Whether a storage tile (a TNT barrel or passage key chest) can stand on an edge cell of a room: off the lever
  //!        lines, not under a wall cap, not taken, not beside a doorway, and not cutting part of the room off from `seed`.
  [[nodiscard]] bool can_place_storage( sf::Vector2i cell, const sf::IntRect &interior, sf::Vector2i seed ) const;

  //! @brief Line the main rooms' north, east and west edges with desks, see the class details.
  //! @return The number of desks.
  std::size_t place_room_decorations();

  //! @brief Whether a cell holds something that can't be walked through: an obstacle in the reserved grid (a lever,
  //!        chest or desk; not a wall cap) or an apparatus.
  [[nodiscard]] bool is_obstructed( sf::Vector2i cell ) const;

  //! @brief Whether a cell holds a Cmp::University::Desk.
  [[nodiscard]] bool has_desk( sf::Vector2i cell ) const;

  //! @brief Whether every unobstructed cell of a room interior can be reached from `seed` without leaving the interior,
  //!        were `blocked` obstructed too.
  [[nodiscard]] bool is_interior_connected( const sf::IntRect &interior, sf::Vector2i seed, sf::Vector2i blocked ) const;

  //! @brief Turn a cell's world tile into a blocking obstacle with the given sprite, and add it to the reserved grid.
  //! @param sprite_idx Index into the sprite sheet's "sprite_indices".
  //! @return The world tile entity.
  entt::entity add_blocking_tile( sf::Vector2i cell, const Sprites::SpriteSheet &ss, std::size_t sprite_idx );

  //! @brief Log a warning if any authored room doorway can't be reached over the floor from the spawn area.
  void verify_objective_reachable() const;

  //! @brief Every authored room's doorways, flattened, in the order the rooms were created.
  [[nodiscard]] std::vector<Cmp::University::StructureBase::Doorway> objective_doorways() const;

  //! @brief Whether an interior size keeps the minimum side, the minimum area and the aspect ratio limit.
  static bool is_allowed_interior( sf::Vector2i interior, int min_area );

  //! @brief Whether any cell of `cells` (grid space) is taken by a structure or a world item, or has a wall cap drawn over it.
  [[nodiscard]] bool is_area_blocked( const sf::IntRect &cells ) const;

  //! @brief Whether any cell of `cells` (grid space) holds a scene wall (Cmp::Wall), e.g. the boundary wall.
  [[nodiscard]] bool is_wall_within( const sf::IntRect &cells ) const;

  //! @brief Whether a cell holds a scene wall (Cmp::Wall) in the given reserved grid.
  [[nodiscard]] bool has_scene_wall( const PathFinding::SpatialHashGrid &reserved_sm, sf::Vector2i cell ) const;

  //! @brief Whether a wall cap is drawn over a cell: every building wall draws its cap over the cell above it.
  [[nodiscard]] bool is_capped( sf::Vector2i cell ) const;

  //! @brief Whether a cell kind is the scene's own (authored room or scene wall), which nothing is carved over.
  static bool is_protected( CellKind kind );

  //! @brief Whether a cell kind can be walked on: room, corridor, doorway or secret passage.
  static bool is_floor( CellKind kind );

  //! @brief Whether new floor may go on a cell: two cells off the left/right/bottom map edge and three off the top, room
  //!        for the boundary, a wall and (at the top) the wall's cap.
  [[nodiscard]] bool is_carvable( sf::Vector2i cell ) const;

  //! @brief Whether a cell lies inside the map.
  [[nodiscard]] bool in_bounds( sf::Vector2i cell ) const;

  //! @brief Index of `cell` in m_mask and the other per-cell grids; must be in bounds.
  [[nodiscard]] std::size_t cell_index( sf::Vector2i cell ) const;

  //! @brief Get the mask cell at `cell`; must be in bounds.
  [[nodiscard]] CellKind get_cell( sf::Vector2i cell ) const;

  //! @brief Set the mask cell at `cell`; must be in bounds.
  void set_cell( sf::Vector2i cell, CellKind kind );

  //! @brief Get the world tile entity at a grid cell, creating one if the cell has none.
  entt::entity world_tile_at( sf::Vector2i cell );

  //! @brief Scene-owned reserved grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_reserved_sm;
  //! @brief Scene-owned item grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_item_sm;
  //! @brief Scene-owned world tile grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_world_tile_sm;
  //! @brief Scene-owned building grid, see init().
  PathFinding::SpatialHashGridWeakPtr m_building_sm;

  //! @brief Map size in grid cells, for the current generate() call.
  sf::Vector2i m_map_size;
  //! @brief Per-cell mask of the map, row-major, for the current generate() call.
  std::vector<CellKind> m_mask;
  //! @brief The player spawn area, in grid cells, for the current generate() call.
  sf::IntRect m_spawn_cells;
  //! @brief The main room interiors placed in the current generate() call, with their types.
  std::vector<std::pair<sf::IntRect, Cmp::University::LeverPath::Group>> m_main_rooms;
  //! @brief The utility room interiors placed in the current generate() call.
  std::vector<sf::IntRect> m_utility_rooms;
  //! @brief The top-left cells of the corridor hubs' corridor-wide blocks; the spawn hub is first.
  std::vector<sf::Vector2i> m_hubs;
  //! @brief The Cmp::University::Room entities made in the current generate() call, by Room::id.
  std::vector<entt::entity> m_room_entts;
  //! @brief Per cell, row-major: whether it is hidden fill, see is_hidden_fill().
  std::vector<bool> m_hidden_fill;
  //! @brief Per cell, row-major: the Room::id of the room whose interior holds it, else kNoRoom.
  std::vector<std::size_t> m_room_ids;
  //! @brief An apparatus placed by place_apparatus().
  struct PlacedApparatus
  {
    //! @brief The cells it covers.
    sf::IntRect cells;
    //! @brief Its root entity.
    entt::entity entity{ entt::null };
  };
  //! @brief The apparatus placed in the current generate() call, by Room::id (std::nullopt for a room with none).
  std::vector<std::optional<PlacedApparatus>> m_apparatus;
  //! @brief Per cell, row-major: room cells that lever lines run through (their spurs), which desks and storage keep off.
  std::vector<bool> m_keep_clear;
  //! @brief A secret passage made by add_secret_passages().
  struct PlannedPassage
  {
    //! @brief The PASSAGE cells between the doors.
    sf::IntRect interior;
    //! @brief The SECRET door cells at each end: the north or west one first.
    std::array<sf::IntRect, 2> ends;
  };
  //! @brief The secret passages made in the current generate() call.
  std::vector<PlannedPassage> m_secret_passages;
  //! @brief The number of Cmp::University::Room entities made in the current generate() call: the next Room::id.
  std::size_t m_room_count{ 0 };
  //! @brief Cmp::Persist::UniversityCorridorHubClearance for the current generate() call.
  int m_hub_clearance{ 0 };
  //! @brief Cmp::Persist::UniversityCorridorWidth for the current generate() call.
  int m_corridor_width{ 1 };
  //! @brief The random generator for the current generate() call, seeded by reset() (from the global seed, if set).
  std::mt19937 m_rng;
};

} // namespace Game::Sys::ProcGen

#endif // SRC_SYSTEMS_PROCGEN_UNIVERSITYBUILDINGGENERATOR_HPP__
