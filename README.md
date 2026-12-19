# LooseAmmo

Adds loose-ammunition stacks for the rifle and pistol calibers used by the
vanilla factions. A stack behaves like a magazine for the purpose of the
vanilla repacking mechanic, but it uses its own magazine well so no weapon can
load it.

## Items

| Item | Rounds | Factions |
|---|---:|---|
| 5.56x45mm Loose Ammunition | 60 | US |
| 7.62x51mm Loose Ammunition | 40 | US |
| 9x19mm Loose Ammunition | 30 | US |
| 5.45x39mm Loose Ammunition | 60 | USSR |
| 7.62x54mmR Loose Ammunition | 40 | USSR, FIA |
| 9x18mm Loose Ammunition | 30 | USSR, FIA |
| 7.62x39mm Loose Ammunition | 60 | FIA |
| 12.7x99mm Loose Ammunition | 100 | US |
| 12.7x108mm Loose Ammunition | 50 | USSR, FIA |

The stacks are listed under the **Ammunition** category in the faction
arsenals. Rifle stacks are gated behind `CORPORAL`; FIA rifle and pistol stacks
are free like the rest of the FIA ammunition catalogue. The heavy machine-gun
stacks cost 20 supply and are available at `CORPORAL`.

## Ammunition packs

Every caliber also has a paper ammunition pack - a plain yellow-orange paper
carton with the same rounds as the matching loose stack. Rifle and pistol
calibers use the small carton, the heavy machine-gun calibers use a larger
carton made of the same paper:

| Item | Rounds | Factions |
|---|---|---:|
| 5.56x45mm Ammunition Pack | 60 | US |
| 7.62x51mm Ammunition Pack | 40 | US |
| 9x19mm Ammunition Pack | 30 | US |
| 5.45x39mm Ammunition Pack | 60 | USSR |
| 7.62x54mmR Ammunition Pack | 40 | USSR, FIA |
| 9x18mm Ammunition Pack | 30 | USSR, FIA |
| 7.62x39mm Ammunition Pack | 60 | FIA |
| 12.7x99mm Ammunition Pack | 100 | US |
| 12.7x108mm Ammunition Pack | 50 | USSR, FIA |

To unpack a pack, put it in a quick slot, take it in your hand and use it.
When the action finishes the pack is consumed and the matching loose
ammunition stack appears in your inventory. If the inventory is full, the
stack is left on the ground at your feet.

The 12.7x99mm and 12.7x108mm packs are unpacked from a bigger carton
(`Assets/LooseAmmo/AmmoPackLarge/AmmoPackLarge.xob`, 13.2 x 6.6 x 22 cm) so a
heavy machine-gun belt is not squeezed into a rifle-sized pack. It uses the
same paper material as the small carton.

All packs share the same inventory attributes, hand animation and paper
material; the heavy machine-gun packs only swap the mesh and the inventory
size:

- `Prefabs/Items/AmmoPack/AmmoPack_Base.et` - shared base for rifle and pistol
  packs: inventory attributes, preview, hand animation, mesh, `RigidBody` and
  the `SCR_ConsumableItemComponent` with `LooseAmmoUnpackEffect`.
- `Prefabs/Items/AmmoPack/AmmoPackLarge_Base.et` - the same base for the heavy
  machine-gun packs: bigger carton mesh, `ItemDimensions 13 22 7`, larger
  volume and a preview framed from further away.
- `Prefabs/Items/AmmoPack/AmmoPack_<caliber>.et` - only the display name,
  weight and the loose ammunition prefab the effect spawns.
- `Assets/LooseAmmo/AmmoPack/AmmoPack.xob` - a small plain paper carton,
  6 x 3 x 10 cm.
- `Assets/LooseAmmo/AmmoPackLarge/AmmoPackLarge.xob` - the large carton,
  13.2 x 6.6 x 22 cm. Its `AmmoPackLarge.fbx` is the same carton mesh scaled
  2.2x in Blender, imported by Workbench with the material assignment pointing
  at the shared `PaperPack.emat`.
- `Assets/LooseAmmo/AmmoPack/Data/PaperPack.emat` - plain yellow-orange paper,
  used by both cartons.

The inventory preview is configured on the base prefabs
(`PreviewRenderAttributes`), so the flat pack is framed properly in the
inventory and the arsenal instead of showing up as a tiny speck. The large
carton uses a bigger `CameraDistanceToItem` (2.6) than the small one (1.4).

To add another caliber, create one prefab that inherits `AmmoPack_Base.et` (or
`AmmoPackLarge_Base.et` for a heavy caliber), override `Name`/`Description`,
`Weight`/`Mass` and `m_sAmmoPrefab`, and add both items to the faction
catalogue.

A pack weighs exactly the rounds inside it plus the paper: 60 rounds of
5.56x45mm weigh 0.74 kg and the small pack weighs 0.76 kg, while the large
carton adds about 0.1 kg. Unpacking a pack therefore leaves you lighter, never
heavier.

## Packs on spawn

Every player receives ammunition packs for the caliber of the weapon they
spawn with - two packs by default. A short moment after the spawn the server
reads the caliber of the primary weapon, picks the matching pack prefab and
puts that many packs into the player's inventory. A pack that does not fit is
left on the ground at the player's feet. Nothing is given when the weapon uses
a caliber the addon does not cover.

The amount is a mission header property, `m_iLooseAmmoPacks` on
`SCR_MissionHeader` (`Scripts/Game/LooseAmmo/LooseAmmoMissionHeader.c`), so a
scenario can set it in its header config:

```
SCR_MissionHeader MyConflict : "{...}Missions/MyConflict.conf" {
 m_iLooseAmmoPacks 4
}
```

and a server can override it in `server.json` without touching the scenario:

```json
"game": {
	"missionHeader": {
		"m_iLooseAmmoPacks": 0
	}
}
```

`0` disables the packs completely, and so does a negative value. When the
scenario has no mission header at all the default of two is used.

## Standalone ammunition arsenal

`Prefabs/Props/EH_AmmoArsenal/EH_AmmoArsenalBox.et` is a faction-neutral
arsenal crate for sandbox scenarios and testing. It inherits the vanilla
`ArsenalBox_Base.et` (the generic metal crate, no faction assigned) and
replaces the faction catalogue with its own inline `m_OverwriteArsenalConfig`
(`SCR_ArsenalItemListConfig`):

- the addon's nine loose ammunition stacks - and nothing else - as
  `AMMUNITION`;
- the nine paper packs as `EQUIPMENT` / `CONSUMABLE`;
- `m_iSupplyCost 0` on every entry, so the crate works without a faction
  supply network;
- `m_bCheckFactionForOverwriteArsenalConfig 0`, so neither the crate's faction
  nor the faction catalogues filter the list.

Vanilla magazines and boxes are deliberately not listed: the crate only holds
this addon's loose ammunition and packs.

The crate keeps the vanilla arsenal storage, service point, resupply actions
and `Save loadout` action from `ArsenalBox_Base.et`. Its display name is
`#LA-AmmoArsenal_Name` ("Ammunition Arsenal"). To stock more items, append
entries to `m_aArsenalItems` in the prefab; no extra config resource is
needed.

### Game Master

Game Master only lists prefabs that are registered as editable entities and
exposed in a placeable-entities registry. Two extra files handle that:

- `PrefabsEditable/Auto/Props/EH_AmmoArsenal/E_AmmoArsenalBox.et` - the
  editable variant (`SCR_EditableSystemComponent` with the `SYSTEM` entity
  type, the arsenal map icon, neutral faction and the `TRAIT_ARSENAL` label,
  plus a `SCR_PreviewEntityComponent` for the placement preview).
- `Configs/Editor/PlaceableEntities/Systems/Systems.conf` - the vanilla
  systems registry, overridden with the same GUID and one extra entry for the
  crate, so it shows up in the GM place menu next to the vanilla arsenals.

The editable variant inherits the normal crate, so both prefabs always share
the same contents.

## How it works

Loose ammunition is an entity with:

- `InventoryMagazineComponent` - so it appears in magazine slots and can be
  dragged in the inventory.
- `SCR_MagazineComponent` - so the vanilla repacking system understands it.
- `LooseAmmoMagazineWell` - a custom `BaseMagazineWell` that no weapon
  references.

To refill a magazine, open the inventory and **drag the loose ammunition stack
onto the magazine you want to fill**. Repacking uses the normal vanilla
mechanic, animation and sound. The loose stack is consumed one round at a
time and disappears when it reaches zero.

Two loose stacks of the same caliber can be merged the same way: **drag one
stack onto the other** and the rounds are poured from the source into the
target. This is the stack's `m_eRepackingRule` set to `CAN_WITH_SAME_MAGAZINE`,
which only accepts another copy of the same prefab.

Dragging a real magazine onto a loose stack still does nothing: a magazine is a
different prefab, so the same rule rejects it. A stack also cannot be merged
into a stack of another caliber, for the same reason.

## Handful model

A stack does not use a single cartridge model: the entity's own `MeshObject`
holds one round and a `SlotManagerComponent` adds nine more rounds on top,
scattered with small offsets and yaws. The extra rounds are lightweight
prefabs in `Prefabs/Weapons/Magazines/LooseAmmo/Parts/` (`Round_<caliber>.et`)
that contain nothing but a `MeshObject` pointing at the vanilla cartridge
model of that caliber. That way a stack looks like a handful of rounds in the
world, in the hand and in the inventory preview, while still being one item.

Because the rounds are entity slots - the same mechanism weapons use for
attachments - they are attached to the stack, replicate with it, move with it
and disappear together with it.

The inventory preview of the stacks was widened for the bigger model
(`CameraDistanceToItem 0.45`, `FOV 16`) and `ShowAllChildrens` is enabled so
the slotted rounds are rendered in the preview too.

## Placement on the ground

The vanilla cartridge models carry no collision geometry, so a stack that is
thrown on the ground gets no physics body and would stay in the air exactly
where the inventory system put it. `LooseAmmoStackComponent` (on every loose
stack prefab) watches the stack on the server and, as soon as it is no longer
inside an inventory, a hand or a container, calls the vanilla
`InventoryItemComponent.PlaceOnGround()` once. The stack is then placed on the
terrain or on whatever surface is below it.

## Keeping empty magazines

Vanilla throws the magazine that was in the weapon on the ground during a
reload, and the engine does not expose a switch to turn that off. The only
vanilla flag is `DeleteWhenEmpty` on `SCR_MagazineComponent`: an empty magazine
that is unloaded is deleted on the spot instead of being dropped.

The addon uses that flag plus one small script component:

`Prefabs/Weapons/Core/Magazine_Base.et` is a full copy of the vanilla prefab
with two changes:

- `DeleteWhenEmpty 1` on `SCR_MagazineComponent` - so an unloaded empty
  magazine is not simply thrown away by the engine.
- `LooseAmmoEmptyMagazineComponent` - receives the delete callback, spawns an
  empty copy of the same magazine prefab and gives it to the character that
  unloaded it.

The copy goes straight into the inventory when there is room. If the inventory
is full, the copy is placed on the ground at the character's feet, lying on its
side, where it can be picked up. It is placed there instead of being "dropped",
because a freshly spawned item is not always simulated right away - in Workbench
Play mode in particular - and would then hang in the air.

Nothing is polled and no world system is registered: the work happens once, at
the moment the engine deletes the magazine.

The default player search radius is 3 m and can be changed on
`LooseAmmoEmptyMagazineComponent` in the prefab.

This applies to every magazine that inherits `Magazine_Base.et`, which is all
vanilla magazines as well as the loose ammunition stacks. Loose ammunition
stacks are excluded from the restore step - they are consumed by repacking and
must disappear.

Because `Magazine_Base.et` is a full copy, another mod that overrides the same
prefab will conflict with this one; load order decides which version wins.

## Configuration

Each stack has its own `MagazineConfig`:

```
Configs/Weapons/Ammo/LooseAmmo/Ammo_556x45_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_545x39_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_762x39_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_762x51_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_762x54_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_9x19_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_9x18_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_127x99_Loose.conf
Configs/Weapons/Ammo/LooseAmmo/Ammo_127x108_Loose.conf
```

The list of projectile prefabs in that config is the **only** thing that
decides which magazines the stack can refill. A magazine can be refilled when
every ammo type it uses is present in the loose stack's list.

Out of the box every stack is **universal** for its caliber: it lists every
projectile of that caliber from
`Configs/Weapons/Ammo/AmmoList.conf`, so it can refill ball, AP, API, OTM,
tracer and HP magazines.

### Restricting a stack to specific ammo types

Edit the stack's `.conf` and keep only the entries you want. Then update the
stack's `AmmoMapping` in its prefab so that the indices still point at the
entries of the shortened config (see below).

Example - a 5.56x45mm ball-only stack:

```c
MagazineConfig {
 AmmoResourceArray {
  "{AC26AB660097633D}Prefabs/Weapons/Ammo/Ammo_556x45_Ball_M855.et"
 }
}
```

Example - a 5.56x45mm AP-only stack:

```c
MagazineConfig {
 AmmoResourceArray {
  "{9C1E802A384C6F9B}Prefabs/Weapons/Ammo/Ammo_556x45_AP_M995.et"
 }
}
```

Example - a 5.56x45mm tracer-only stack:

```c
MagazineConfig {
 AmmoResourceArray {
  "{9F01DD8C46AD2618}Prefabs/Weapons/Ammo/Ammo_556x45_Tracer_M196.et"
  "{A0CEFA7FA41091F7}Prefabs/Weapons/Ammo/Ammo_556x45_Tracer_M856.et"
 }
}
```

`AmmoMapping` is an array of **indices into that stack's `AmmoResourceArray`,
one entry per round**. Its length should equal `MaxAmmo`, and every index that
can be used must be inside the config. The shipped universal mappings cycle
through all indices (for example `0 1 2 3 4 5 6 7 0 1 2 3 ...`). If you remove
entries from the config, trim or remap the mapping accordingly.

### Other per-stack settings

Edit the prefab in `Prefabs/Weapons/Magazines/LooseAmmo/`:

| Property | Purpose |
|---|---|
| `MaxAmmo` | Number of rounds in the stack. |
| `m_iRoundExtractingTime` | Milliseconds to take one round out of the stack. |
| `m_iRoundLoadingTime` | Only relevant if the stack is ever used as a target; keep it non-zero. |
| `m_eRepackingRule` | `CAN_WITH_SAME_MAGAZINE` lets two identical stacks merge but keeps real magazines from filling a stack. `CANNOT` disables stack merging too. |
| `WeightPerAmmo` | Weight of a single round. A pile of loose rounds has no body, so the whole stack weighs `WeightPerAmmo * MaxAmmo`. |
| `Weight` | Body weight, keep it at `0` - only the rounds count. |
| `ItemVolume` | Inventory volume of the stack. |
| `Name` / `Description` | Localisation keys in `Language/`. |
| `m_sAmmoCaliber` | Vanilla caliber key used by the repacking system. |
| `MagazineWell` | Keep `LooseAmmoMagazineWell`; changing it to a vanilla well would allow weapons to load the stack. |
| `AmmoConfig` | The stack's `MagazineConfig` resource. |

Arsenal cost and rank are configured in the faction catalogue overrides:

```
Configs/EntityCatalog/US/InventoryItems_EntityCatalog_US.conf
Configs/EntityCatalog/USSR/InventoryItems_EntityCatalog_USSR.conf
Configs/EntityCatalog/FIA/InventoryItems_EntityCatalog_FIA.conf
```

Each entry uses `SCR_EntityCatalogInventoryItem` + `SCR_ArsenalItem` with
`m_eItemMode AMMUNITION`.

### Adding another caliber

1. Copy one of the configs in `Configs/Weapons/Ammo/LooseAmmo/` and list the
   projectile prefabs for the new caliber.
2. Copy one of the prefabs in `Prefabs/Weapons/Magazines/LooseAmmo/`, point
   `AmmoConfig` at the new config, set `MaxAmmo`, `AmmoMapping`, weight and
   model.
3. Add the prefab to the relevant faction catalogue under the `Ammunition`
   multi-list.
4. Add name/description strings to `Language/LooseAmmo_localization.st` and
   `Language/LooseAmmo_localization.en_us.conf`.

## Localisation

English strings live in:

- `Language/LooseAmmo_localization.st` (source string table)
- `Language/LooseAmmo_localization.en_us.conf` (runtime table)

Add translations by creating `LooseAmmo_localization.<locale>.conf` with a
`StringTableRuntime` block and the same `Ids` order.

## Building

From the addon directory:

```
mod build addonName=LooseAmmo
```

or use the EnfusionMCP `mod` tool with `action: "build"`. The script compiles
and the addon packs to
`C:\Users\mww\Documents\My Games\ArmaReforgerWorkbench\packed\LooseAmmo`.

## Notes

- The stack model is a single real cartridge model per caliber. The inventory
  preview shows one round even though the item represents a full stack.
- Repacking time is the stack's extraction time plus the target magazine's
  loading time, so filling a magazine is noticeably faster than repacking two
  magazines.
- Merging two stacks is the same repack, one round at a time: the character has
  to stand still for the whole transfer, so combining two large stacks takes a
  while by design.
- If a server uses the game mode repacking-rule override, that override takes
  priority over each magazine's own rule. This is vanilla behaviour.
