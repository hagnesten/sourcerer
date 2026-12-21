# Sourcerer

Sourcerer is a browser for Source and Source 2 game archives, written from scratch in C++ with no C runtime. It opens VPKs and loose folders, then shows and exports what is inside.

![Weapon with a finish, stickers and a charm](docs/images/showroom.png)

## Archives
- Source 2 VPK (v2, `_dir` with parts), Source 1 VPK (v1 and v2), loose folders.
- Several archives open at once in tabs. Archives with 145,000 files (CS2 `pak01_dir.vpk`) list instantly and index their contents in the background.
- Mount another VPK on top of an open game VPK (the layers button beside the tabs). Its files join the archive and replace game files with the same path, so your own agents, weapons or mods browse, animate and hold weapons with the game's content.
- Export one file or a whole folder, decoded or as stored.

## Viewers
- Textures: every mip, separate channels, BC1-BC7, VTF (DXT, BGRA8888, RGBA16161616F, frames, cubemaps).
- Models: Source 2 `vmdl_c` and Source 1 MDL/VVD/VTX, with LODs, body groups, material groups, skeletons and animations. Views: lit, albedo, normals, UV, clay, wireframe, overdraw, roughness, metalness.
- Self-illuminated materials glow through their mask, tint and brightness. A material's dynamic expressions (the game's compiled expression code, such as a brightness that follows `time`) are evaluated every frame, so pulsing glows pulse.
- Materials (`vmat_c`, VMT), particles (`vpcf_c`, played back), sounds (`vsnd_c`, WAV, MP3), KV3 and KeyValues text.
- Any model or map exports to glTF.

## Maps
- CS2 maps: open `maps/<name>.vpk` and select `world.vwrld_c`. World nodes, aggregate meshes, props from the entity lumps, alpha-tested foliage and the sky. Dust 2, Mirage, Inferno, Ancient and Nuke load in under two seconds.
- Click a prop to open its model. Export what is in view to glTF.
- Source 1 BSP maps: brushes, displacements, static props, the 3D skybox at full scale, framed from a spawn point.

![Mirage](docs/images/map.png)

![Dust 2 from Counter-Strike: Source](docs/images/source1-map.png)

## Weapons
- Finishes from `items_game.txt`: pattern, wear (limited to each finish's wear range) and pattern seed, including the masked styles that mix a palette.
- Stickers in the weapon's sticker slots, searchable by name. They are baked into the finish through the model's sticker UV set, with a scrape slider per sticker. Holo stickers shift color with the view; foil and glitter stickers read as metal.
- Charms from the catalog, hung from the weapon's `keychain` attachment or clicked onto any of the gun's hook strips. They swing when the gun turns.

## Agents
- Hand an agent any weapon, with any of its finishes.
- Put a particle effect on the held weapon. It emits from the glowing parts of the weapon's self-illumination mask (from the whole weapon when nothing glows) and follows the hands. A weapon from a mounted VPK that also holds an effect gets that effect when the agent takes it.
- Poses come from the game's own clips: the main-menu idles for each weapon type (look-arounds, shrugs, gun checks) and the world moves: idle, walk, run, crouch, crouch walk and jump. Every other clip (strafes, turns, ladders, in-air) is searchable.
- Animations blend between keyframes, so they play at the display's frame rate instead of 30 fps.

![Agent holding an AK-47 with a finish](docs/images/agent.png)
- Showroom: a stage with a floor shadow, or a transparent background. Screenshots save as PNG at 1080p, 1440p, 4K or square.

## Search
- Contents search over every text-like file in the archive, with line previews.
- "Uses" and "used by" for every resource, from its external references.
- Sound events: list the events in `soundevents/*.vsndevts_c`, play them with their random pitch and volume and their layers, and export them as WAV.

## Modding
- Write VPKs (v1 or v2, single file or `_dir` with parts) from a folder.
- Edit text and KV3 files in place, save them compiled back to `_c`, and repack into a new VPK. For huge archives, Sourcerer writes an override VPK holding only the edited files.
- Open a model or a particle system in Kiln, with the files it uses extracted next to it.

## Building
Open `sourcerer.sln` in Visual Studio 2022 with the ClangCL toolset, or build from a Developer prompt:

```
msbuild sourcerer.vcxproj /p:Configuration=Release /p:Platform=x64
```

The program is written to `out\release\Sourcerer.exe`.

## Testing
Debug builds include the test harness:

- `--self-test --self-test-out <file>` runs the format and archive tests.
- `--script-file <file>` runs an offscreen capture script: `size`, `theme`, `open`, `assets`, `click`, `type`, `key`, `wheel`, `turn`, `skin`, `sticker`, `charm`, `shot` and more. Captures never touch saved settings.