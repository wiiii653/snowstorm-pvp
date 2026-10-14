# Third-party sources

These MIT-licensed headers are vendored so normal builds need no new downloads.
Upstream copyright notices and full licenses accompany each dependency.

| Dependency | Pinned version / commit | Purpose | License |
| --- | --- | --- | --- |
| [nlohmann/json](https://github.com/nlohmann/json) | v3.12.0 / `65ee68451d8eb2b5f3a30b410476ab83deb3289b` | Native maps, LDtk import, settings serialization; file I/O outside simulation | [MIT](nlohmann/LICENSE.MIT) |
| [Tweeny](https://github.com/mobius3/tweeny) | v4.0.0 / `bdaae43ad11ef783a2b6a0c550995d438b70aac8` | Tick-based presentation easing for recoil, damage flash, score popups | [MIT](tweeny/LICENSE) |

Release archive SHA-256 values:

- nlohmann/json v3.12.0: `4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187`
- Tweeny v4.0.0: `01b485734a69f80fae9e5665b238213f1326d80fe7ff79936f78082b7fe776fd`

Archives came from `https://codeload.github.com/OWNER/REPO/tar.gz/refs/tags/VERSION`.
JSON includes its upstream single header; Tweeny includes its upstream include tree.
When upgrading, review APIs/licenses, replace the complete header tree, update pins
and checksums here, then run Debug/Release and headless builds/tests.

The structure of `data/maps/frosty-crossroads.ldtk` derives from LDtk 1.5.3 example
JSON in [deepnight/ldtk](https://github.com/deepnight/ldtk): `tests/_empty.ldtk`,
`app/extraFiles/samples/Entities.ldtk`, and `AutoLayers_1_basic.ldtk` in that same
samples directory. The arena geometry is original; no upstream artwork is included.
LDtk's [MIT license](LDtk-LICENSE.txt) is retained for the template structure.
The editor is an optional authoring tool, not a linked runtime dependency.
