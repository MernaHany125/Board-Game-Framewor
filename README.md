# Board-Game-Framewor
A modular framework for developing board games, providing reusable components and tools to simplify game logic, design, and development.

## Build and run

Needs CMake and a C++17 compiler. The GUI also needs Qt 6 (macOS: `brew install qt`).

```sh
cmake -S . -B build
cmake --build build
./build/games_gui          # window version
cd build && ./games        # console version
```

Without Qt, only the console version is built. Run the tests with `ctest --test-dir build`.

The GUI code is in `gui/`. It uses the same boards, players and `GameEngine` as the console version.
