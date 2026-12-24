# Factory Anomalies · 0.4.1-dev

Collectible appearances and optional discovery rewards.

[Download the Steam ZIP](https://github.com/darylbwickham-design/FactoryAnomalies/releases/download/v0.4.1-dev/FactoryAnomalies-0.4.1-dev-Steam.zip) · [Release notes](https://github.com/darylbwickham-design/FactoryAnomalies/releases/tag/v0.4.1-dev) · [Developer guide](DEVELOPERS.md)

**Development build · Windows Steam build 588266 · tested with SML 3.12.1**

## In a vanilla world

Use `/anomalies settings` in chat. Try `/anomalies metal` for the metallic presentation or `/anomalies stock` to restore the original appearance. You can change the appearance without opting into rewards.

Use `/anomalies rewards-on` or `/anomalies rewards-off` to change rewards. If your inventory filled up, make room and run `/anomalies claim`. These options do not start the Overtime campaign.

## Install

1. Close the game. Use a clean test profile with SML 3.12.1. Start with a disposable save.
2. Install [Factory Parts 0.4.1](https://github.com/darylbwickham-design/FactoryParts/releases/tag/v0.4.1-dev) first. One copy serves every module.
3. Extract the Steam ZIP into `FactoryGame/Mods`. Check for `Mods/FactoryAnomalies/FactoryAnomalies.uplugin`. Remove any Highwater campaign selection for vanilla play.
4. Launch with `-d3d12` and confirm Factory Anomalies 0.4.1 in the mod list. Vulkan shutdown remains unreliable in our SML tests.

## Using the full campaign

[Overtime Modular 8.7.4](https://github.com/darylbwickham-design/OvertimeModular) includes this version. Use its complete bundle in a separate profile for the combined experience. Avoid duplicate plugin folders.

| Component | What it provides | Steam build |
|---|---|---|
| [Factory Parts](https://github.com/darylbwickham-design/FactoryParts) | Shared artwork and integration contracts | [0.4.1](https://github.com/darylbwickham-design/FactoryParts/releases/tag/v0.4.1-dev) |
| [Factory Industry](https://github.com/darylbwickham-design/FactoryIndustry) | An optional processing line alongside vanilla production | [0.4.1](https://github.com/darylbwickham-design/FactoryIndustry/releases/tag/v0.4.1-dev) |
| [Factory Anomalies](https://github.com/darylbwickham-design/FactoryAnomalies) | Collectible appearances and optional discovery rewards | [0.4.1](https://github.com/darylbwickham-design/FactoryAnomalies/releases/tag/v0.4.1-dev) |
| [Factory Sounds](https://github.com/darylbwickham-design/FactorySounds) | Optional machine audio and event captions | [0.4.1](https://github.com/darylbwickham-design/FactorySounds/releases/tag/v0.4.1-dev) |
| [Factory Outpost](https://github.com/darylbwickham-design/FactoryOutpost) | A new home for the HUB and Space Elevator | [0.11.4](https://github.com/darylbwickham-design/FactoryOutpost/releases/tag/v0.11.4-dev) |

## Development history

[Build timeline and source checksums](HISTORY.md)

## Source and artwork

The [plugin directory](Plugin/FactoryAnomalies) contains the release source, descriptor and editable Unreal packages. [Tools](Tools) contains authoring or build helpers. The original scripts assume the development workspace layout and local SDK paths. Supply your own matching Satisfactory SDK, SML and dependencies. Do not install this checkout as a Steam build. Use the release ZIP for play.

[Original art and audio inputs](ArtSource) for this module are stored separately from the editable plugin.

## Support

[Report an issue](https://github.com/darylbwickham-design/FactoryAnomalies/issues/new) with the game build, plugin versions, renderer, reproduction steps and relevant log lines. Remove personal paths and account details.
