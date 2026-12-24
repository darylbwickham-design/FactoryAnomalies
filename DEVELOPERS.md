# Factory Anomalies integration

## Runtime dependencies

SML `^3.12.1`, FactoryParts `^0.4.1`. See [the dependency manifest](dependencies.json). Engine plugins in the descriptor are supplied by the game environment.

Read [AnomalyDiscovery.h](Public/AnomalyDiscovery.h). Define an FAnomalyDefinition with a stable Id, Pickup class, Finish and Preview references. Assign Reward and RewardCount for a rewarded discovery. Resolve AAnomalyDiscoveryState::Get(Context) in the active world and check RegisterDiscovery on authority. Keep cosmetic changes separate from issuing rewards.

Use DeliverPending for outstanding claims. Test collection with full inventory, reload, free one slot and claim twice. The second attempt must not award the same items again. Keep discovery IDs stable across save revisions.

[Browse the public C++ reference headers](Public). These are interface snapshots. The Steam ZIP is a runtime build. For native compilation use matching editor modules and generated headers in your Satisfactory development project. Do not put the reference headers into the game Mods folder.

## Consumer plugin

Add this entry to your .uplugin Plugins array. For C++ add `FactoryAnomalies` to PrivateDependencyModuleNames in Build.cs, or use PublicDependencyModuleNames when exposing its types from your public headers. Declare FactoryParts directly too if you call its API.

```json
{
  "Name": "FactoryAnomalies",
  "Enabled": true,
  "SemVersion": "^0.4.1"
}
```
