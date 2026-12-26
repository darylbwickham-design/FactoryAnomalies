# Factory Anomalies

**Standalone** — Offer metallic Mercer Sphere presentation plus optional artefact research and salvage rewards compatible with the vanilla tech tree. Further salvage content is planned. Avoid consuming progression-critical items without an available route to replace them.

**Public interface to design** — Register pickup appearances by descriptor, scanning and discovery events, research trees, salvage tables and configurable reward rules. Provide world, inventory and UI artwork separately. Preserve the original interaction, outline and persistence when substituting visuals.

**Overtime** — Supply the Early Access artwork, metallic pickups and exploration content. Overtime owns the nine required payments. Outpost owns the animated reflector sockets. Keep the narrative and endgame reveal out of the standalone package.

Inspect PrepareSpheres, CommissionSphere and RefreshSpheres in [Station.cpp](../../mods/OvertimeDev/Source/Highwater/Private/Station.cpp), plus Research.cpp, RiftArtwork.h and [the supplied icon](../../mods/OvertimeDev/Resources/Rift/MercerSphere.png). The natural BP_WAT2 pickup already carries the metallic root at its native transform. Never introduce another 1× mesh over that root. See [the outline check](../../Context/Mercer-Sphere.png).

**Proof** — Inspect ground and hanging spawns, terrain occlusion, outline, collection, dropped inventory and save reload. Compare both UI sizes and verify that an already collected pickup stays absent.
