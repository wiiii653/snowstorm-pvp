# Project structure

The build foundation, client/server entry points, core movement helper, local world simulation, and tests exist. The tree below remains the intended full layout; add remaining directories
when their systems are implemented. Protocol and optional transport currently exist as CMake interface boundaries,
without networking implementation.

```text
CMakeLists.txt
cmake/                  dependency and compiler configuration
include/snowstorm/
  core/                 shared primitives and configuration
  simulation/           world state and gameplay API
  data/                 validated map/settings API
  protocol/             messages and serialization API
  transport/            session/socket API
src/
  core/
  data/
  simulation/
  protocol/
  transport/
client/                 executable, presentation, input, UI, ResourceManager
server/                 executable, admission, authoritative tick loop
assets/                 client textures, audio, fonts, and license manifest
data/maps/              shared map data; no rendering-only dependencies
tests/                  unit and integration tests
  fixtures/             minimal maps and packet/replay fixtures
third_party/            reviewed, pinned MIT JSON/Tweeny headers and licenses
tools/                  optional validation and developer tools
AgentDocs/              maintained design and engineering documentation
README.md
AGENTS.md
```

Public headers mirror library boundaries under `include/snowstorm/`; private
headers stay beside implementation. Client-only headers stay under `client/`.
Keep shared simulation out of both executable directories. Use `AgentDocs/` as
the documentation location rather than introducing a competing `docs/` tree.

Build output belongs in ignored `build/` directories. Do not commit generated
binaries, dependency archives, caches, or local machine paths. Reviewed vendored
headers under third_party/ are intentional source dependencies.
