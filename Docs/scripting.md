# Lua and WolfAdmin

## Weapon client sounds

The `client` block of a weapon's `.weap` file accepts `TriggerPressSound`,
`TriggerDepressSound`, `EquipSound`, `UnEquipSound`, and `DropSound`. Repeat a
key up to four times with different sound paths to select a random variant:

```text
client {
    TriggerPressSound sound/weapons/example/trigger1.wav
    TriggerPressSound sound/weapons/example/trigger2.wav
    EquipSound sound/weapons/example/draw.wav
    UnEquipSound sound/weapons/example/holster.wav
    DropSound sound/weapons/example/drop.wav
}
```

Trigger clicks are audible nearby; equip and holster sounds accompany weapon
switching, while drop sounds accompany an actual weapon dropped into the world.
Absent holster sounds retain the normal selection sound; absent equip sounds
retain the existing alternate-switch sound. Existing weapon drops have no
generic toss sound. The new events require matching client and server modules.

## Server Lua

Lua is server-side and optional. It is independent of Omni-bot's GameMonkey
mission scripts. No Lua script runs merely because the runtime was compiled in.

Place your script under the installed mod directory and configure, for example:

```text
set lua_modules "lua/example.lua"
```

The runtime loads trusted administrator scripts through the engine filesystem.
Use `lua_status` to inspect loaded modules. From the server console or RCON,
`lua_restart` reloads configured scripts without reconnecting players; script
states and authentication sessions are recreated.

Callbacks cover initialization/shutdown/frames, player lifecycle, commands,
chat, damage and weapon fire. Entity access is bounded to documented fields.
It is an ET-style API subset, not complete compatibility with every ET mod's
Lua environment. Scripts using Lua 5.1-specific behavior may need migration.

## WolfAdmin

The optional WolfAdmin adaptation provides ACLs, player administration,
kick/ban/mute, team management, private messages, map controls and bot controls.
Enable its module explicitly:

```text
set lua_modules "lua/wolfadmin/main.lua"
```

Review the supplied default configuration, set private credentials as needed,
and run `lua_restart` or restart the map. Preserve the writable administration
database during upgrades. Server console and authenticated RCON provide
administrative access; players are not automatically made administrators.

`wolfadmin_password` supports session authentication through `/wolfauth`.
Persistent GUID-based client administration is opt-in through
`g_wolfadminTrustGuid`. A userinfo GUID alone is not cryptographic identity.
Never put the authentication password in chat or published configuration.

```{toctree}
:maxdepth: 1

lua-api
wolfadmin
```
