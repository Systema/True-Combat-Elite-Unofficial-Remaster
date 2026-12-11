/* TC:E .weap parser. Semantic effect IDs preserve the original callback choices;
 * missile rendering and weapon registration dispatch them to their callbacks. */
#include "cg_local.h"
#include "tce_weapon_media.h"

/* Keep custom preview metadata outside the historical media ABI. Stock TC:E
 * .weap files retain unrelated ET icon placeholders; custom artwork takes
 * precedence over a model preview only when it replaces those placeholders. */
int tce_customWeaponIcons[64];
tce_weaponCollisionPose_t tce_cg_standDuckCollisionPose[64];
tce_weaponCollisionPose_t tce_cg_crouchDuckCollisionPose[64];
tce_weaponCollisionPose_t tce_cg_altStandDuckCollisionPose[64];
tce_weaponCollisionPose_t tce_cg_altCrouchDuckCollisionPose[64];

static tce_weaponCollisionPose_t *TCE_CG_DuckPose(int weapon, qboolean crouch)
{
	if (weapon < 0 || weapon >= 128)
		return NULL;
	if (weapon >= 64)
		return crouch ? &tce_cg_altCrouchDuckCollisionPose[weapon - 64] :
		                &tce_cg_altStandDuckCollisionPose[weapon - 64];
	return crouch ? &tce_cg_crouchDuckCollisionPose[weapon] :
	                &tce_cg_standDuckCollisionPose[weapon];
}
static void TCE_RecordCustomWeaponIcon(tce_weaponInfo_t *info, const char *name, int shader)
{
	static const char *stock[] = {
		"icons/iconw_luger_1", "icons/iconw_mp40_1", "icons/iconw_pineapple_1",
		"icons/iconw_colt_1", "icons/iconw_dynamite_1", "icons/iconw_knife_1",
		"icons/iconw_sten_1", "icons/iconw_thompson_1"
	};
	int i;
	for (i = 0; i < sizeof(stock) / sizeof(stock[0]); ++i)
		if (!Q_stricmp(name, stock[i])) { shader = 0; break; }
	for (i = 1; i < 64; ++i)
		if (info == &tce_cg_weapons[i]) { tce_customWeaponIcons[i] = shader; return; }
}

typedef enum { MODEL, SKIN, SHADER, SOUND, VECTOR, OPTIONAL_VECTOR, FLOAT_VALUE, INT_VALUE, TEXT } fieldKind_t;
typedef struct { const char *key; fieldKind_t kind; size_t offset, hasOffset; const char *error; } mediaField_t;
#define FIELD(key, kind, member, error) { key, kind, offsetof(tce_weaponInfo_t, member), 0, error }
#define OPTIONAL_FIELD(key, member, hasMember, error) \
	{ key, OPTIONAL_VECTOR, offsetof(tce_weaponInfo_t, member), offsetof(tce_weaponInfo_t, hasMember), error }
#define FILE_FIELD(key, kind, member) FIELD(key, kind, member, "expected " key " filename")
static const mediaField_t fields[] =
{
	FILE_FIELD("standModel",       MODEL,       standModel),
	{ "pickupModel",               MODEL,       offsetof(tce_weaponInfo_t,weaponModel) + 2 * sizeof(tce_weaponModel_t), 0, "expected pickupModel filename" },
	FILE_FIELD("handsModel",       MODEL,       handsModel),
	FIELD("flashDlightColor",      VECTOR,      flashDlightColor,         "expected flashDlightColor as r g b"),
	FILE_FIELD("readySound",       SOUND,       readySound),              FILE_FIELD("firingSound",                     SOUND, firingSound),
	FILE_FIELD("overheatSound",    SOUND,       overheatSound),           FILE_FIELD("reloadSound",                     SOUND, reloadSound),
	FILE_FIELD("reloadFastSound",  SOUND,       reloadFastSound),         FILE_FIELD("spinupSound",                     SOUND, spinupSound),
	FILE_FIELD("spindownSound",    SOUND,       spindownSound),           FILE_FIELD("switchSound",                     SOUND, switchSound),
	FILE_FIELD("weaponIcon",       SHADER,      weaponIcon),              FILE_FIELD("weaponSelectedIcon",              SHADER, weaponSelectedIcon),
	FILE_FIELD("missileModel",     MODEL,       missileModel),            FILE_FIELD("missileSound",                    SOUND, missileSound),
	FIELD("missileAlliedSkin",     SKIN,        missileAlliedSkin,        "expected skin filename"),
	FIELD("missileAxisSkin",       SKIN,        missileAxisSkin,          "expected skin filename"),
	FIELD("missileDlight",         FLOAT_VALUE, missileDlight,            "expected missileDlight value"),
	FIELD("missileDlightColor",    VECTOR,      missileDlightColor,       "expected missileDlightColor as r g b"),
	FIELD("gunViewOffset",         VECTOR,      gunViewOffset,            "expected gunViewOffset as x y z"),
	FIELD("gunViewAimOffset",      VECTOR,      gunViewAimOffset,         "expected gunViewAimOffset as x y z"),
	FIELD("gunViewAngles",         VECTOR,      gunViewAngles,            "expected gunViewAngles as PITCH YAW ROLL"),
	FIELD("foreShorten",           FLOAT_VALUE, foreShorten,              "expected foreShorten value"),
	FIELD("foreshortenCollisionMax", FLOAT_VALUE, foreshortenCollisionMax, "expected foreshortenCollisionMax value"),
	FIELD("StandCollisionScale",   FLOAT_VALUE, standCollisionScale,     "expected StandCollisionScale value"),
	FIELD("CrouchCollisionScale",  FLOAT_VALUE, crouchCollisionScale,    "expected CrouchCollisionScale value"),
	FIELD("ProneCollisionScale",   FLOAT_VALUE, proneCollisionScale,     "expected ProneCollisionScale value"),
	OPTIONAL_FIELD("StandRotationCollisionOffset", standRotationCollisionOffset, hasStandRotationCollisionOffset,
	               "expected StandRotationCollisionOffset as x y z"),
	OPTIONAL_FIELD("StandRotationCollisionOffsetAngle", standRotationCollisionOffsetAngle, hasStandRotationCollisionOffsetAngle,
	               "expected StandRotationCollisionOffsetAngle as pitch yaw roll"),
	OPTIONAL_FIELD("CrouchRotationCollisionOffset", crouchRotationCollisionOffset, hasCrouchRotationCollisionOffset,
	               "expected CrouchRotationCollisionOffset as x y z"),
	OPTIONAL_FIELD("CrouchRotationCollisionOffsetAngle", crouchRotationCollisionOffsetAngle, hasCrouchRotationCollisionOffsetAngle,
	               "expected CrouchRotationCollisionOffsetAngle as pitch yaw roll"),
	OPTIONAL_FIELD("ProneRotationCollisionOffset", proneRotationCollisionOffset, hasProneRotationCollisionOffset,
	               "expected ProneRotationCollisionOffset as x y z"),
	OPTIONAL_FIELD("ProneRotationCollisionOffsetAngle", proneRotationCollisionOffsetAngle, hasProneRotationCollisionOffsetAngle,
	               "expected ProneRotationCollisionOffsetAngle as pitch yaw roll"),
	OPTIONAL_FIELD("StandCollisionReloadOffset", standCollisionReloadOffset, hasStandCollisionReloadOffset,
	               "expected StandCollisionReloadOffset as x y z"),
	OPTIONAL_FIELD("StandCollisionReloadOffsetAngle", standCollisionReloadOffsetAngle, hasStandCollisionReloadOffsetAngle,
	               "expected StandCollisionReloadOffsetAngle as pitch yaw roll"),
	OPTIONAL_FIELD("CrouchCollisionReloadOffset", crouchCollisionReloadOffset, hasCrouchCollisionReloadOffset,
	               "expected CrouchCollisionReloadOffset as x y z"),
	OPTIONAL_FIELD("CrouchCollisionReloadOffsetAngle", crouchCollisionReloadOffsetAngle, hasCrouchCollisionReloadOffsetAngle,
	               "expected CrouchCollisionReloadOffsetAngle as pitch yaw roll"),
	OPTIONAL_FIELD("ProneCollisionReloadOffset", proneCollisionReloadOffset, hasProneCollisionReloadOffset,
	               "expected ProneCollisionReloadOffset as x y z"),
	OPTIONAL_FIELD("ProneCollisionReloadOffsetAngle", proneCollisionReloadOffsetAngle, hasProneCollisionReloadOffsetAngle,
	               "expected ProneCollisionReloadOffsetAngle as pitch yaw roll"),
	FIELD("tagsInMain",            INT_VALUE,   tagsInMain,               "expected tagInMain value"),
	FIELD("flashReverbVolume",     INT_VALUE,   flashReverbVolume,        "expected flashReverbVolume value"),
	FIELD("portalScopeWidth",      INT_VALUE,   portalScopeWidth,         "expected portalScopeWidth value"),
	FIELD("deployMenuShortName",   TEXT,        deployMenuShortName,      "deployMenuShortName"),
	FIELD("deployMenuName",        TEXT,        deployMenuName,           "deployMenuName"),
	FIELD("deployMenuDescription", TEXT,        deployMenuDescription,    "deployMenuDescription"),
	FIELD("deployMenuType",        TEXT,        deployMenuType,           "deployMenuType")
};

static int TCE_CG_RW_ParseCollisionPose(int handle, tce_weaponInfo_t *info,
                                        int weapon, const char *key)
{
	vec3_t *offset, *angle;
	qboolean *hasOffset, *hasAngle;
	float *scale = NULL;
	tce_weaponCollisionPose_t *stancePose = NULL;
	if (!Q_stricmp(key, "collisionPose"))
	{
		offset = &info->standRotationCollisionOffset;
		angle = &info->standRotationCollisionOffsetAngle;
		hasOffset = &info->hasStandRotationCollisionOffset;
		hasAngle = &info->hasStandRotationCollisionOffsetAngle;
		scale = &info->standCollisionScale;
	}
	else if (!Q_stricmp(key, "crouchCollisionPose"))
	{
		offset = &info->crouchRotationCollisionOffset;
		angle = &info->crouchRotationCollisionOffsetAngle;
		hasOffset = &info->hasCrouchRotationCollisionOffset;
		hasAngle = &info->hasCrouchRotationCollisionOffsetAngle;
		scale = &info->crouchCollisionScale;
	}
	else if (!Q_stricmp(key, "proneCollisionPose"))
	{
		offset = &info->proneRotationCollisionOffset;
		angle = &info->proneRotationCollisionOffsetAngle;
		hasOffset = &info->hasProneRotationCollisionOffset;
		hasAngle = &info->hasProneRotationCollisionOffsetAngle;
		scale = &info->proneCollisionScale;
	}
	else if (!Q_stricmp(key, "standDuckCollisionPose") ||
	         !Q_stricmp(key, "crouchDuckCollisionPose"))
	{
		stancePose = TCE_CG_DuckPose(weapon, Q_stricmp(key, "standDuckCollisionPose") != 0);
		if (!stancePose)
		{
			return TCE_CG_RW_ParseError(handle, "invalid weapon for %s", key);
		}
		offset = &stancePose->rotationCollisionOffset;
		angle = &stancePose->rotationCollisionOffsetAngle;
		hasOffset = &stancePose->hasRotationCollisionOffset;
		hasAngle = &stancePose->hasRotationCollisionOffsetAngle;
		scale = &stancePose->collisionScale;
	}
	else
	{
		return -1;
	}
	if (!PC_Vec_Parse(handle, offset) || !PC_Vec_Parse(handle, angle) ||
	    !PC_Float_Parse(handle, scale))
	{
		return TCE_CG_RW_ParseError(handle,
		                            "expected %s as X Y Z P Y R Scale", key);
	}
	*hasOffset = *hasAngle = qtrue;
	if (stancePose)
	{
		stancePose->hasCollisionScale = qtrue;
	}
	return 1;
}

static int TCE_CG_RW_ParseDuckCollisionOffset(int handle, int weapon,
                                               const char *key)
{
	tce_weaponCollisionPose_t *pose = NULL;
	vec3_t value;
	qboolean angle;
	if (!Q_stricmp(key, "StandDuckRotationCollisionOffset"))
	{
		pose = TCE_CG_DuckPose(weapon, qfalse);
		angle = qfalse;
	}
	else if (!Q_stricmp(key, "StandDuckRotationCollisionOffsetAngle"))
	{
		pose = TCE_CG_DuckPose(weapon, qfalse);
		angle = qtrue;
	}
	else if (!Q_stricmp(key, "CrouchDuckRotationCollisionOffset"))
	{
		pose = TCE_CG_DuckPose(weapon, qtrue);
		angle = qfalse;
	}
	else
	{
		pose = TCE_CG_DuckPose(weapon, qtrue);
		angle = qtrue;
	}
	if (!PC_Vec_Parse(handle, &value))
	{
		return TCE_CG_RW_ParseError(handle, angle ?
		                            "expected %s as pitch yaw roll" :
		                            "expected %s as x y z", key);
	}
	if (pose)
	{
		if (angle)
		{
			VectorCopy(value, pose->rotationCollisionOffsetAngle);
			pose->hasRotationCollisionOffsetAngle = qtrue;
		}
		else
		{
			VectorCopy(value, pose->rotationCollisionOffset);
			pose->hasRotationCollisionOffset = qtrue;
		}
	}
	return 1;
}

static int TCE_CG_RW_ParseCollisionReloadPose(int handle,
                                               tce_weaponInfo_t *info,
                                               const char *key)
{
	vec3_t *offset, *angle;
	qboolean *hasOffset, *hasAngle;
	if (!Q_stricmp(key, "collisionReloadPose"))
	{
		offset = &info->standCollisionReloadOffset;
		angle = &info->standCollisionReloadOffsetAngle;
		hasOffset = &info->hasStandCollisionReloadOffset;
		hasAngle = &info->hasStandCollisionReloadOffsetAngle;
	}
	else if (!Q_stricmp(key, "crouchCollisionReloadPose"))
	{
		offset = &info->crouchCollisionReloadOffset;
		angle = &info->crouchCollisionReloadOffsetAngle;
		hasOffset = &info->hasCrouchCollisionReloadOffset;
		hasAngle = &info->hasCrouchCollisionReloadOffsetAngle;
	}
	else if (!Q_stricmp(key, "proneCollisionReloadPose"))
	{
		offset = &info->proneCollisionReloadOffset;
		angle = &info->proneCollisionReloadOffsetAngle;
		hasOffset = &info->hasProneCollisionReloadOffset;
		hasAngle = &info->hasProneCollisionReloadOffsetAngle;
	}
	else
	{
		return -1;
	}
	if (!PC_Vec_Parse(handle, offset) || !PC_Vec_Parse(handle, angle))
	{
		return TCE_CG_RW_ParseError(handle,
		                            "expected %s as X Y Z P Y R", key);
	}
	*hasOffset = *hasAngle = qtrue;
	return 1;
}

int TCE_CG_RW_ParseClient(int handle, tce_weaponInfo_t *info)
{
	pc_token_t token;
	char       name[MAX_QPATH];
	size_t     i;
	int        weapon;
	for (weapon = 0; weapon < 64 && info != &tce_cg_weapons[weapon]; ++weapon)
	{
	}
	if (weapon == 64)
	{
		int alt;
		for (alt = 0; alt < 64 && info != &tce_cg_altWeapons[alt]; ++alt)
		{
		}
		weapon += alt;
	}
	if (weapon < 128)
	{
		tce_weaponCollisionPose_t *stand = TCE_CG_DuckPose(weapon, qfalse);
		tce_weaponCollisionPose_t *crouch = TCE_CG_DuckPose(weapon, qtrue);
		if (weapon < 64)
			tce_cg_hasGunViewOffsetDuck[weapon] = qfalse;
		else
			tce_cg_hasAltGunViewOffsetDuck[weapon - 64] = qfalse;
		memset(stand, 0, sizeof(*stand));
		memset(crouch, 0, sizeof(*crouch));
		stand->collisionScale = crouch->collisionScale = 1.f;
	}
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_CG_RW_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
			if (!Q_stricmp(token.string, fields[i].key))
			{
				break;
			}
		if (i < sizeof(fields) / sizeof(fields[0]))
		{
			const mediaField_t *field = &fields[i];
			void               *out   = (char *)info + field->offset;
			int                ok     = 1;
			switch (field->kind)
			{
			case VECTOR:
			case OPTIONAL_VECTOR:
				ok = PC_Vec_Parse(handle, (vec3_t *)out);
				if (ok && field->kind == OPTIONAL_VECTOR)
				{
					*(qboolean *)((char *)info + field->hasOffset) = qtrue;
				}
				break;
			case FLOAT_VALUE: ok = PC_Float_Parse(handle, (float *)out); break;
			case INT_VALUE: ok   = PC_Int_Parse(handle, (int *)out); break;
			default:
				ok = PC_String_ParseNoAlloc(handle, name, sizeof(name));
				if (ok)
				{
					switch (field->kind)
					{
					case MODEL: *(int *)out  = trap_R_RegisterModel(name); break;
					case SKIN: *(int *)out   = trap_R_RegisterSkin(name); break;
					case SHADER:
						*(int *)out = trap_R_RegisterShader(name);
						if (field->offset == offsetof(tce_weaponInfo_t, weaponIcon))
							TCE_RecordCustomWeaponIcon(info, name, *(int *)out);
						break;
					case SOUND: *(int *)out  = trap_S_RegisterSound(name, qfalse); break;
					case TEXT: Q_strncpyz(out, name, 64); break;
					default: break;
					}
				}
			}
			if (!ok)
			{
				return TCE_CG_RW_ParseError(handle, "%s", field->error);
			}
		}
		else if (!Q_stricmp(token.string, "gunViewOffsetDuck"))
		{
			vec3_t duckOffset;
			if (!PC_Vec_Parse(handle, &duckOffset))
			{
				return TCE_CG_RW_ParseError(handle, "expected gunViewOffsetDuck X Y Z");
			}
			if (weapon < 64)
			{
				VectorCopy(duckOffset, tce_cg_gunViewOffsetDuck[weapon]);
				tce_cg_hasGunViewOffsetDuck[weapon] = qtrue;
			}
			else if (weapon < 128)
			{
				VectorCopy(duckOffset, tce_cg_altGunViewOffsetDuck[weapon - 64]);
				tce_cg_hasAltGunViewOffsetDuck[weapon - 64] = qtrue;
			}
		}
		else if (!Q_stricmp(token.string, "StandDuckRotationCollisionOffset") ||
		         !Q_stricmp(token.string, "StandDuckRotationCollisionOffsetAngle") ||
		         !Q_stricmp(token.string, "CrouchDuckRotationCollisionOffset") ||
		         !Q_stricmp(token.string, "CrouchDuckRotationCollisionOffsetAngle"))
		{
			if (!TCE_CG_RW_ParseDuckCollisionOffset(handle, weapon, token.string))
			{
				return 0;
			}
		}
		else if (!Q_stricmp(token.string, "droppedAnglesHack"))
		{
			info->droppedAnglesHack = 1;
		}
		else if (!Q_stricmp(token.string, "collisionPose") ||
		         !Q_stricmp(token.string, "crouchCollisionPose") ||
		         !Q_stricmp(token.string, "proneCollisionPose") ||
		         !Q_stricmp(token.string, "standDuckCollisionPose") ||
		         !Q_stricmp(token.string, "crouchDuckCollisionPose"))
		{
			if (!TCE_CG_RW_ParseCollisionPose(handle, info, weapon, token.string))
			{
				return 0;
			}
		}
		else if (!Q_stricmp(token.string, "collisionReloadPose") ||
		         !Q_stricmp(token.string, "crouchCollisionReloadPose") ||
		         !Q_stricmp(token.string, "proneCollisionReloadPose"))
		{
			if (!TCE_CG_RW_ParseCollisionReloadPose(handle, info, token.string))
			{
				return 0;
			}
		}
		else if (!Q_stricmp(token.string, "pickupSound") || !Q_stricmp(token.string, "weaponConfig"))
		{
			int config = !Q_stricmp(token.string, "weaponConfig");
			if (!PC_String_ParseNoAlloc(handle, name, sizeof(name)))
			{
				return TCE_CG_RW_ParseError(handle, config?"expected weaponConfig filename":"expected pickupSound filename");
			}
			/* Original ignores pickupSound and the config parser's return value. */
			if (config)
			{
				TCE_CG_ParseWeaponConfig(name, info);
			}
		}
		else if (!Q_stricmp(token.string, "flashSound") || !Q_stricmp(token.string, "flashEchoSound") ||
		         !Q_stricmp(token.string, "lastShotSound") || !Q_stricmp(token.string, "TriggerPressSound") ||
		         !Q_stricmp(token.string, "TriggerDepressSound") || !Q_stricmp(token.string, "EquipSound") ||
		         !Q_stricmp(token.string, "UnEquipSound") || !Q_stricmp(token.string, "DropSound") ||
		         !Q_stricmp(token.string, "WeaponSwitchSound"))
		{
			int *sounds; int slot;
			if (!PC_String_ParseNoAlloc(handle, name, sizeof(name)))
			{
				return TCE_CG_RW_ParseError(handle, "expected %s filename", token.string);
			}
			if (!Q_stricmp(token.string, "flashSound"))
			{
				sounds = info->flashSound;
			}
			else if (!Q_stricmp(token.string, "flashEchoSound"))
			{
				sounds = info->flashEchoSound;
			}
			else if (!Q_stricmp(token.string, "lastShotSound"))
			{
				sounds = info->lastShotSound;
			}
			else if (!Q_stricmp(token.string, "TriggerPressSound")) sounds = info->triggerPressSound;
			else if (!Q_stricmp(token.string, "TriggerDepressSound")) sounds = info->triggerDepressSound;
			else if (!Q_stricmp(token.string, "EquipSound")) sounds = info->equipSound;
			else if (!Q_stricmp(token.string, "UnEquipSound")) sounds = info->unEquipSound;
			else if (!Q_stricmp(token.string, "DropSound")) sounds = info->dropSound;
			else sounds = info->weaponSwitchSound;
			for (slot = 0; slot < 4; ++slot)
				if (!sounds[slot])
				{
					sounds[slot] = trap_S_RegisterSound(name, qfalse); break;
				}
			if (slot == 4)
			{
				if (sounds == info->flashSound)
					CG_Printf("^3WARNING: only up to 4 flashSounds supported per weapon\n");
				else if (sounds == info->flashEchoSound)
					CG_Printf("^3WARNING: only up to 4 flashEchoSounds supported per weapon\n");
				else if (sounds == info->lastShotSound)
					CG_Printf("^3WARNING: only up to 4 lastShotSound supported per weapon\n");
				else
					CG_Printf("^3WARNING: only up to 4 %s entries supported per weapon\n", token.string);
			}
		}
		else if (!Q_stricmp(token.string, "missileTrailFunc") || !Q_stricmp(token.string, "ejectBrassFunc"))
		{
			int trail = !Q_stricmp(token.string, "missileTrailFunc");
			if (!PC_String_ParseNoAlloc(handle, name, sizeof(name)))
			{
				return TCE_CG_RW_ParseError(handle, trail?"expected missileTrailFunc":"expected ejectBrassFunc");
			}
			if (trail)
			{
				if (!Q_stricmp(name, "GrenadeTrail"))
				{
					info->missileTrail = TCE_TRAIL_GRENADE;
				}
				else if (!Q_stricmp(name, "RocketTrail"))
				{
					info->missileTrail = TCE_TRAIL_ROCKET;
				}
				else if (!Q_stricmp(name, "PyroSmokeTrail"))
				{
					info->missileTrail = TCE_TRAIL_PYROSMOKE;
				}
				else if (!Q_stricmp(name, "DynamiteTrail"))
				{
					info->missileTrail = TCE_TRAIL_DYNAMITE;
				}
			}
			else
			{
				if (!Q_stricmp(name, "MachineGunEjectBrass"))
				{
					info->ejectBrass = TCE_BRASS_MACHINEGUN;
				}
				else if (!Q_stricmp(name, "PanzerFaustEjectBrass"))
				{
					info->ejectBrass = TCE_BRASS_PANZERFAUST;
				}
			}
		}
		else if (!Q_stricmp(token.string, "modModel"))
		{
			if (!TCE_CG_RW_ParseModModel(handle, info))
			{
				return 0;
			}
		}
		else if (!Q_stricmp(token.string, "firstPerson") || !Q_stricmp(token.string, "thirdPerson"))
		{
			if (!TCE_CG_RW_ParseViewType(handle, info, !Q_stricmp(token.string, "firstPerson")))
			{
				return 0;
			}
		}
		else
		{
			return TCE_CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}
	if (weapon < 64 && !tce_cg_hasGunViewOffsetDuck[weapon])
	{
		VectorCopy(info->gunViewOffset, tce_cg_gunViewOffsetDuck[weapon]);
	}
	else if (weapon >= 64 && weapon < 128 && !tce_cg_hasAltGunViewOffsetDuck[weapon - 64])
	{
		VectorCopy(info->gunViewOffset, tce_cg_altGunViewOffsetDuck[weapon - 64]);
	}
	return 1;
}

int TCE_CG_RegisterWeaponFromWeaponFile(const char *filename, tce_weaponInfo_t *info)
{
	pc_token_t token;
	int        handle = trap_PC_LoadSource(filename);
	if (!handle)
	{
		return 0;
	}
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "weaponDef"))
	{
		return TCE_CG_RW_ParseError(handle, "expected 'weaponDef'");
	}
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_CG_RW_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		if (Q_stricmp(token.string, "client"))
		{
			return TCE_CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
		if (!TCE_CG_RW_ParseClient(handle, info))
		{
			return 0;
		}
	}
	trap_PC_FreeSource(handle);
	return 1;
}
