#include "cg_local.h"
#include "../game/tce_bg.h"
#include "tce_weapon_media.h"

tce_weaponInfo_t tce_cg_weapons[TCE_MAX_WEAPONS];
tce_weaponInfo_t tce_cg_altWeapons[TCE_MAX_WEAPONS];
qhandle_t tce_cg_customReticleShader[TCE_MAX_WEAPONS];
qhandle_t tce_cg_altCustomReticleShader[TCE_MAX_WEAPONS];

static void TCE_CG_LoadAlternateReticle(int weapon)
{
	if (BG_LoadAlternateWeaponDef(weapon) && tce_altCustomReticleShader[weapon][0])
	{
		tce_cg_altCustomReticleShader[weapon] =
			trap_R_RegisterShaderNoMip(tce_altCustomReticleShader[weapon]);
	}
}

static void TCE_CG_RegisterAlternateWeapon(int weapon)
{
	tce_weaponInfo_t *info = &tce_cg_altWeapons[weapon];
	char filename[MAX_QPATH * 3];

	tce_cg_altCustomReticleShader[weapon] = 0;
	memset(info, 0, sizeof(*info));
	if (!gearDef.weaponSwitchFile[weapon][0] || gearDef.weaponSwitchID[weapon][0])
	{
		memset(&altWeaponDef[weapon], 0, sizeof(altWeaponDef[weapon]));
		return;
	}
	info->foreshortenCollisionMax = 1.f;
	info->standCollisionScale = info->crouchCollisionScale = info->proneCollisionScale = 1.f;
	Com_sprintf(filename, sizeof(filename), "custom/%s/weapons/%s.weap",
	            gearDef.customWeaponGroup, gearDef.weaponSwitchFile[weapon]);
	if (!TCE_CG_RegisterWeaponFromWeaponFile(filename, info))
	{
		CG_Printf("^3WARNING: failed to load alternate media for weapon %d from %s; trying default\n",
		          weapon, filename);
		memset(info, 0, sizeof(*info));
		info->foreshortenCollisionMax = 1.f;
		info->standCollisionScale = info->crouchCollisionScale = info->proneCollisionScale = 1.f;
		Com_sprintf(filename, sizeof(filename), "custom/default/weapons/%s.weap",
		            gearDef.weaponSwitchFile[weapon]);
		if (!TCE_CG_RegisterWeaponFromWeaponFile(filename, info))
		{
			CG_Printf("^1WARNING: failed to load alternate media for weapon %d from %s\n",
			          weapon, filename);
			memset(info, 0, sizeof(*info));
			TCE_CG_LoadAlternateReticle(weapon);
			return;
		}
	}
	info->registered = 1;
	TCE_CG_LoadAlternateReticle(weapon);
}

void TCE_CG_RegisterWeapon(int weaponNum, int force)
{
	tce_weaponInfo_t *info;
	const char       *name;
	const char       *base, *filename;
	(void)CG_ConfigString(CS_MULTI_INFO);
	if (weaponNum <= 0 || weaponNum >= TCE_MAX_WEAPONS)
	{
		return;
	}
	info = &tce_cg_weapons[weaponNum];
	if (info->registered && !force)
	{
		return;
	}
	tce_cg_customReticleShader[weaponNum] = 0;
	memset(info, 0, sizeof(*info)); info->registered = 1;
	tce_cg_hasGunViewOffsetDuck[weaponNum] = qfalse;
	VectorClear(tce_cg_gunViewOffsetDuck[weaponNum]);
	info->foreshortenCollisionMax = 1.0f;
	info->standCollisionScale = info->crouchCollisionScale = info->proneCollisionScale = 1.f;
	tce_customWeaponIcons[weaponNum] = 0;
	name                                             = gearDef.weaponFile[weaponNum];
	TCE_CG_RegisterAlternateWeapon(weaponNum);
	if (!name[0])
	{
		return;
	}
	base     = va("custom/%s/weapons/%s", gearDef.customWeaponGroup, name);
	filename = va("%s.weap", base);
	if (!TCE_CG_RegisterWeaponFromWeaponFile(filename, info))
	{
		CG_Printf("^1WARNING: client failed to register media for weapon %i from %s.weap, trying default ...\n", weaponNum, base);
		base     = va("custom/default/weapons/%s", name);
		filename = va("%s.weap", base);
		/* Original retains any fields written before the custom parse failed. */
		if (!TCE_CG_RegisterWeaponFromWeaponFile(filename, info))
		{
			CG_Printf("^1WARNING: client failed to register media for weapon %i from %s.weap\n", weaponNum, base);
		}
	}
	filename = va("%s.specs", base);
	if (!BG_ParseWeaponDef(filename, &weaponDef[weaponNum]))
	{
		CG_Printf("^1WARNING: client failed to register specs for weapon %i from %s.specs\n", weaponNum, base);
	}
	else if (tce_customReticleShader[weaponNum][0])
	{
		tce_cg_customReticleShader[weaponNum] =
			trap_R_RegisterShaderNoMip(tce_customReticleShader[weaponNum]);
	}
	weaponDef[weaponNum].startClips = gearDef.startClips[weaponNum];
	BG_TCEWeaponDefViewReset();
	if (!BG_InitializeWeaponDef(&weaponDef[weaponNum]))
	{
		CG_Printf("^1WARNING: client failed to initialize weapon %i according to weapons/%s.specs\n", weaponNum, name);
	}
}
