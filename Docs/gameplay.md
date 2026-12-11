# Game modes and controls

## Game modes

| `g_gametype` | TCE2 mode | Main behavior |
| --- | --- | --- |
| `2` | Reinforced Objective | Map-defined objectives with reinforcement/respawn behavior. |
| `5` | Objective | Round-based objective/bomb play, as defined by the map. |
| `7` | Bodycount | Bodycount play; optional map-authored deathmatch spawn positions. |

These numbers describe **TCE2**, not the similarly numbered modes of ordinary ET.
Not every map supplies every mode. Select the mode at process/map startup with
`+set g_gametype N`.

## Controls

Use **Options -> Controls** to inspect and change your actual bindings.
Profiles may override defaults. Named actions include Attack, Aim / Iron Sights,
Reload Weapon, Switch Firemode, Jump, Crouch, Prone, Use (Activate), Deploy Menu,
Scores, Weapon Stats, Objective, Drop Objective and Stance Up/Down.

The mouse wheel defaults to **Stance Up/Down**, cycling through Stand,
Duck Stand, Crouch and Duck Crouch without entering prone. Weapon Next/Previous
remain bindable separately.

Duck stances disable aiming down sights, halve hipfire spread and force CQB
freeaim. In other stances, `cg_cqbIdleFreeaim 1` enables freeaim while hipfiring;
the default is `0`. Weapon scripts may provide `gunViewOffsetDuck` to customize
the smoothly blended first-person weapon position in either duck stance.

The native **Use/Activate** action, conventionally bound to F, also drives
relevant bot object and switch interactions. A weapon change during reload
must not grant ammunition or carry another weapon's reload state.

**Scores** retains its hold-to-show behavior. The Ingame menu's **Scoreboard**
opens a persistent scoreboard; Escape closes it. Weapon Stats is independently
bindable and reports TCE weapon data.

## Teams and deployment

The Deployment menu selects team, role and available equipment. Choices depend
on the server/team. Weapon icons and names come from TCE definitions; selections
do not bypass server loadout restrictions.

Team labels are white; your own Fireteam uses light green. Labels sit above the
head and fade briefly on loss of visibility. Crosshair names and overhead team
names have separate HUD options.

Weapon `.specs` files can set `maxclip` from 0 to 200; an omitted value uses
the class default. For firearms, `.gear` `startClips` counts reserve magazines
(including for single-round reloads). Reserve ammo starts at `maxclip` times
`startClips`, capped at 240, and pickups cannot exceed that reserve limit.
Explicit negative capacities are treated as zero. Knife and grenade reserve
handling remains unchanged.

Within a `.gear` weapon block, `requiredSkillSpecops` and
`requiredSkillTerror` each accept three class-specific integers. If present,
they override `requiredSkill` for that team, including zero values (which
disable the weapon for that class). Omitted team overrides use `requiredSkill`.

Weapons configured for switching can change form or weapon with `weaponswitch`,
bound to `G` by default. Switch Firemode remains separately bindable in Controls.
Weapon switching is unavailable during the pre-round freeze and while dead or
spectating. Alternate forms use their own third-person appearance and, when
provided, their own short name in the weapon HUD.
An alternate `.specs` may specify `startClips`; if omitted, it uses the
weapon's `.gear` value.
`WeaponSwitchTransition` in a weapon `.specs` sets the first-person offset
transition time in milliseconds (default `0`). The target form's value takes
precedence; if it is zero, the outgoing form's value is used.

## Damage and spawning

Confirmed bullet contacts use regional head/body/leg damage without extra
weakening near the region's edge. Cover and hit-registration/antilag settings
still apply; not every visible shot necessarily intersects a target.

GT7 custom spawns, when enabled by the mapscript, favor the largest distance to
the nearest living opponent among suitable points. The server handles occupied
points and fallback spawns. GT7 spawn immunity does not apply the former extra
ROE punishment to an attacker shooting a protected enemy.
