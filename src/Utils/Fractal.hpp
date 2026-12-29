#ifndef SRC_UTILS_FRACTAL_HPP__
#define SRC_UTILS_FRACTAL_HPP__

#include <Components/FractalCurve.hpp>

#include <SFML/Graphics/Vertex.hpp>

#include <vector>

//! @brief Generating the zig-zag vertex sequences of fractal curves (Cmp::FractalCurve): lightning strikes and obstacle
//! cracks.
namespace Game::Utils::Fractal
{

//! @brief One subdivision step: split every segment of `sequence` in two, offsetting each new dividing vertex by a
//! random perpendicular distance. Call it N times to get 2^N segments.
//! @param sequence Rows of vertices, see Cmp::FractalCurve::sequence. Needs at least two rows.
//! @param deviations Max perpendicular offsets for the main-line vertex and the branch vertices.
//! @param lines_per_row Meant to cap the vertices in each new row, but not applied yet: every new row gets up to three
//! (the main line and two branches), whatever this is.
void subdivide( std::vector<std::vector<sf::Vertex>> &sequence, Cmp::FractalCurve::AngleDeviations deviations, int lines_per_row );

} // namespace Game::Utils::Fractal

#endif // SRC_UTILS_FRACTAL_HPP__
