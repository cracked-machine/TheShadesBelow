# TheShadesBelow

## Building

- Verify changes with the mingw builds only: `cmake --build build-x86_64-w64-mingw32-Debug` (or `-Release`).
  Skip the `build-x86_64-linux-gnu-*` build dirs; they aren't used locally.
- Use the mingw build dir for dependency analysis too (e.g. `ninja -C build-x86_64-w64-mingw32-Debug -t deps`).

## Code organisation

- Don't put a helper in a .cpp's anonymous namespace when it belongs in `Utils/` or `Factory/`: generic grid or
  geometry maths (e.g. `Utils::Grid`, `Utils::Cardinal`, `Utils::Compass`), or creating and destroying entities
  (e.g. `Factory::University`). Check those for an existing helper before writing one. Keep the anonymous namespace for
  helpers tied to that one file's logic.
