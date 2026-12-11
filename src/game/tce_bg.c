/* Reconstructed shared TC:E functions; see reconstruction/STATUS.md. */
#include "q_shared.h"
#include "bg_public.h"
#include "tce_bg.h"
#include <stdlib.h>

#define MD3_IDENT  (('3' << 24) + ('P' << 16) + ('D' << 8) + 'I')
#define MD3_VERSION 15
#define TCE_MD3_HEADER_SIZE 108
#define TCE_MD3_FRAME_SIZE 56
#define TCE_WEAPON_CONFIG_MAX 65536
#define TCE_FS_READ 0

extern int trap_FS_FOpenFile(const char *qpath, fileHandle_t *file, int mode);
extern void trap_FS_Read(void *buffer, int length, fileHandle_t file);
extern void trap_FS_FCloseFile(fileHandle_t file);

typedef struct
{
	vec3_t mins, maxs;
	float reach, radius, adsCollisionScale;
	qboolean boundsValid;
} tce_weaponCollisionBounds_t;

typedef struct
{
	float reach, radius, adsCollisionScale, suppressorLength;
	qboolean hasReach, hasRadius, hasAdsCollisionScale, hasSuppressorLength;
} tce_weaponCollisionConfig_t;

static tce_weaponCollisionBounds_t tce_weaponCollisionBounds[TCE_MAX_WEAPONS];
static qboolean tce_weaponCollisionBoundsInitialized;

static int TCE_BG_NextCollisionToken(char **cursor, char *token, size_t tokenSize)
{
	char *p = *cursor;
	size_t length = 0;
	while (*p)
	{
		if (*p <= ' ')
		{
			++p;
			continue;
		}
		if (p[0] == '/' && p[1] == '/')
		{
			while (*p && *p != '\n')
			{
				++p;
			}
			continue;
		}
		if (p[0] == '/' && p[1] == '*')
		{
			p += 2;
			while (*p && !(p[0] == '*' && p[1] == '/'))
			{
				++p;
			}
			if (*p)
			{
				p += 2;
			}
			continue;
		}
		break;
	}
	if (!*p)
	{
		*cursor = p;
		return 0;
	}
	if (*p == '"' || *p == '{' || *p == '}')
	{
		char quote = *p++;
		if (quote == '{' || quote == '}')
		{
			token[length++] = quote;
		}
		else
		{
			while (*p && *p != quote)
			{
				if (length + 1 < tokenSize)
				{
					token[length++] = *p;
				}
				++p;
			}
			if (*p == quote)
			{
				++p;
			}
		}
	}
	else
	{
		while (*p && *p > ' ' && *p != '{' && *p != '}')
		{
			if (length + 1 < tokenSize)
			{
				token[length++] = *p;
			}
			++p;
		}
	}
	token[length] = '\0';
	*cursor = p;
	return 1;
}

static qboolean TCE_BG_ReadWeaponCollisionConfig(const char *filename,
                                                  char *modelName, size_t modelNameSize,
                                                  float *explicitReach,
                                                  qboolean *hasExplicitReach,
                                                  float *explicitRadius,
                                                  qboolean *hasExplicitRadius,
                                                  float *adsCollisionScale,
                                                  qboolean *hasAdsCollisionScale,
                                                  float *suppressorLength,
                                                  qboolean *hasSuppressorLength)
{
	enum { BLOCK_OTHER, BLOCK_CLIENT, BLOCK_THIRD_PERSON, MAX_BLOCK_DEPTH = 32 };
	fileHandle_t file = 0;
	int length, depth = 0, blockType[MAX_BLOCK_DEPTH + 1] = { 0 };
	char *text, *cursor, token[128], value[128];
	tce_weaponCollisionConfig_t clientConfig = { 0 }, thirdPersonConfig = { 0 };
	length = trap_FS_FOpenFile(filename, &file, TCE_FS_READ);
	if (length <= 0 || !file || length > TCE_WEAPON_CONFIG_MAX)
	{
		if (file)
		{
			trap_FS_FCloseFile(file);
		}
		return qfalse;
	}
	text = (char *)malloc((size_t)length + 1);
	if (!text)
	{
		trap_FS_FCloseFile(file);
		return qfalse;
	}
	trap_FS_Read(text, length, file);
	trap_FS_FCloseFile(file);
	text[length] = '\0';
	cursor = text;
	*hasExplicitReach = qfalse;
	*hasExplicitRadius = qfalse;
	*hasAdsCollisionScale = qfalse;
	*hasSuppressorLength = qfalse;
	while (TCE_BG_NextCollisionToken(&cursor, token, sizeof(token)))
	{
		if (!Q_stricmp(token, "client") || !Q_stricmp(token, "thirdPerson"))
		{
			int type = !Q_stricmp(token, "client") ? BLOCK_CLIENT : BLOCK_THIRD_PERSON;
			if (!TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)) ||
			    Q_stricmp(value, "{") || depth >= MAX_BLOCK_DEPTH)
			{
				continue;
			}
			blockType[++depth] = type;
			continue;
		}
		if (!Q_stricmp(token, "{"))
		{
			if (depth >= MAX_BLOCK_DEPTH)
			{
				free(text);
				return qfalse;
			}
			blockType[++depth] = BLOCK_OTHER;
			continue;
		}
		if (!Q_stricmp(token, "}"))
		{
			if (depth > 0)
			{
				--depth;
			}
			continue;
		}
		if (!depth || (blockType[depth] != BLOCK_CLIENT &&
		               blockType[depth] != BLOCK_THIRD_PERSON))
		{
			continue;
		}
		{
			tce_weaponCollisionConfig_t *config =
				blockType[depth] == BLOCK_CLIENT ? &clientConfig : &thirdPersonConfig;
			if (blockType[depth] == BLOCK_THIRD_PERSON &&
			    !Q_stricmp(token, "collisionModel"))
			{
				if (TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)))
				{
					Q_strncpyz(modelName, value, (int)modelNameSize);
				}
			}
			else if (!Q_stricmp(token, "collisionReach") ||
			         !Q_stricmp(token, "barrelLength"))
			{
				if (TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)))
				{
					config->reach = (float)atof(value);
					config->hasReach = qtrue;
				}
			}
			else if (!Q_stricmp(token, "collisionRadius"))
			{
				if (TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)))
				{
					float radius = (float)atof(value);
					if (radius > 0.f && radius <= 128.f)
					{
						config->radius = radius;
						config->hasRadius = qtrue;
					}
				}
			}
			else if (!Q_stricmp(token, "adsCollisionScale"))
			{
				if (TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)))
				{
					float scale = (float)atof(value);
					if (scale > 0.f && scale <= 2.f)
					{
						config->adsCollisionScale = scale;
						config->hasAdsCollisionScale = qtrue;
					}
				}
			}
			else if (!Q_stricmp(token, "suppressorLength"))
			{
				if (TCE_BG_NextCollisionToken(&cursor, value, sizeof(value)))
				{
					float length = (float)atof(value);
					if (length >= 0.f && length <= 128.f)
					{
						config->suppressorLength = length;
						config->hasSuppressorLength = qtrue;
					}
				}
			}
		}
	}
	free(text);
	if (clientConfig.hasReach || thirdPersonConfig.hasReach)
	{
		*explicitReach = clientConfig.hasReach ? clientConfig.reach : thirdPersonConfig.reach;
		*hasExplicitReach = qtrue;
	}
	if (clientConfig.hasRadius || thirdPersonConfig.hasRadius)
	{
		*explicitRadius = clientConfig.hasRadius ? clientConfig.radius : thirdPersonConfig.radius;
		*hasExplicitRadius = qtrue;
	}
	if (clientConfig.hasAdsCollisionScale || thirdPersonConfig.hasAdsCollisionScale)
	{
		*adsCollisionScale = clientConfig.hasAdsCollisionScale ?
		                    clientConfig.adsCollisionScale : thirdPersonConfig.adsCollisionScale;
		*hasAdsCollisionScale = qtrue;
	}
	if (clientConfig.hasSuppressorLength || thirdPersonConfig.hasSuppressorLength)
	{
		*suppressorLength = clientConfig.hasSuppressorLength ?
		                    clientConfig.suppressorLength : thirdPersonConfig.suppressorLength;
		*hasSuppressorLength = qtrue;
	}
	return qtrue;
}

static qboolean TCE_BG_ReadMD3Bounds(const char *filename, vec3_t mins, vec3_t maxs)
{
	fileHandle_t file = 0;
	unsigned char header[TCE_MD3_HEADER_SIZE], frame[TCE_MD3_FRAME_SIZE], discard[512];
	int length, ident, version, numFrames, frameOffset, remaining, i;
	float frameMins[3], frameMaxs[3];
	length = trap_FS_FOpenFile(filename, &file, TCE_FS_READ);
	if (length < TCE_MD3_HEADER_SIZE + TCE_MD3_FRAME_SIZE || !file)
	{
		if (file)
		{
			trap_FS_FCloseFile(file);
		}
		return qfalse;
	}
	trap_FS_Read(header, sizeof(header), file);
	memcpy(&ident, header, sizeof(ident));
	memcpy(&version, header + 4, sizeof(version));
	memcpy(&numFrames, header + 76, sizeof(numFrames));
	memcpy(&frameOffset, header + 92, sizeof(frameOffset));
	if (ident != MD3_IDENT || version != MD3_VERSION || numFrames < 1 ||
	    frameOffset < TCE_MD3_HEADER_SIZE ||
	    frameOffset > length - TCE_MD3_FRAME_SIZE)
	{
		trap_FS_FCloseFile(file);
		return qfalse;
	}
	remaining = frameOffset - TCE_MD3_HEADER_SIZE;
	while (remaining > 0)
	{
		int chunk = remaining > (int)sizeof(discard) ? (int)sizeof(discard) : remaining;
		trap_FS_Read(discard, chunk, file);
		remaining -= chunk;
	}
	trap_FS_Read(frame, sizeof(frame), file);
	trap_FS_FCloseFile(file);
	for (i = 0; i < 3; ++i)
	{
		memcpy(&frameMins[i], frame + i * sizeof(float), sizeof(float));
		memcpy(&frameMaxs[i], frame + (i + 3) * sizeof(float), sizeof(float));
		if (!(frameMins[i] == frameMins[i]) || !(frameMaxs[i] == frameMaxs[i]) ||
		    frameMins[i] > frameMaxs[i])
		{
			return qfalse;
		}
	}
	VectorCopy(frameMins, mins);
	VectorCopy(frameMaxs, maxs);
	return qtrue;
}

void BG_InitializeWeaponCollisionBounds(void)
{
	int weapon;
	for (weapon = 0; weapon < TCE_MAX_WEAPONS; ++weapon)
	{
		tce_weaponCollisionBounds_t *cache = &tce_weaponCollisionBounds[weapon];
		char config[MAX_QPATH], model[MAX_QPATH];
		float explicitReach = 48.f;
		float explicitRadius = 1.5f, adsCollisionScale = .85f;
		float suppressorLength = 0.f;
		qboolean hasExplicitReach = qfalse, hasExplicitRadius = qfalse;
		qboolean hasAdsCollisionScale = qfalse;
		qboolean hasSuppressorLength = qfalse;
		qboolean configLoaded;
		const char *group;
		memset(cache, 0, sizeof(*cache));
		cache->reach = 48.f;
		cache->radius = 1.5f;
		cache->adsCollisionScale = .85f;
		if (weapon == 0 || !gearDef.weaponFile[weapon][0])
		{
			continue;
		}
		group = gearDef.customWeaponGroup[0] ? gearDef.customWeaponGroup : "default";
		Com_sprintf(config, sizeof(config), "custom/%s/weapons/%s.weap",
		            group, gearDef.weaponFile[weapon]);
		model[0] = '\0';
		configLoaded = TCE_BG_ReadWeaponCollisionConfig(config, model, sizeof(model),
		                                                &explicitReach, &hasExplicitReach,
		                                                &explicitRadius, &hasExplicitRadius,
		                                                &adsCollisionScale, &hasAdsCollisionScale,
		                                                &suppressorLength, &hasSuppressorLength);
		if ((!configLoaded || !model[0]) && Q_stricmp(group, "default"))
		{
			char fallbackModel[MAX_QPATH] = "";
			float fallbackReach = 48.f;
			float fallbackRadius = 1.5f, fallbackAdsCollisionScale = .85f;
			float fallbackSuppressorLength = 0.f;
			qboolean fallbackHasReach = qfalse, fallbackHasRadius = qfalse;
			qboolean fallbackHasAdsCollisionScale = qfalse;
			qboolean fallbackHasSuppressorLength = qfalse;
			Com_sprintf(config, sizeof(config), "custom/default/weapons/%s.weap",
			            gearDef.weaponFile[weapon]);
			(void)TCE_BG_ReadWeaponCollisionConfig(config, fallbackModel, sizeof(fallbackModel),
			                                       &fallbackReach, &fallbackHasReach,
			                                       &fallbackRadius, &fallbackHasRadius,
			                                       &fallbackAdsCollisionScale,
			                                       &fallbackHasAdsCollisionScale,
			                                       &fallbackSuppressorLength,
			                                       &fallbackHasSuppressorLength);
			if (!model[0] && fallbackModel[0])
			{
				Q_strncpyz(model, fallbackModel, sizeof(model));
			}
			if (!hasExplicitReach && fallbackHasReach)
			{
				explicitReach = fallbackReach;
				hasExplicitReach = qtrue;
			}
			if (!hasExplicitRadius && fallbackHasRadius)
			{
				explicitRadius = fallbackRadius;
				hasExplicitRadius = qtrue;
			}
			if (!hasAdsCollisionScale && fallbackHasAdsCollisionScale)
			{
				adsCollisionScale = fallbackAdsCollisionScale;
				hasAdsCollisionScale = qtrue;
			}
			if (!hasSuppressorLength && fallbackHasSuppressorLength)
			{
				suppressorLength = fallbackSuppressorLength;
				hasSuppressorLength = qtrue;
			}
		}
		if (model[0] && TCE_BG_ReadMD3Bounds(model, cache->mins, cache->maxs))
		{
			cache->boundsValid = qtrue;
			if (!hasExplicitRadius)
			{
				float side = fabsf(cache->mins[1]);
				float extent = fabsf(cache->maxs[1]);
				if (extent > side) side = extent;
				extent = fabsf(cache->mins[2]);
				if (extent > side) side = extent;
				extent = fabsf(cache->maxs[2]);
				if (extent > side) side = extent;
				cache->radius = side > 0.f ? side : 1.5f;
			}
		}
		if (hasExplicitRadius)
		{
			cache->radius = explicitRadius;
		}
		if (hasAdsCollisionScale)
		{
			cache->adsCollisionScale = adsCollisionScale;
		}
		if (hasExplicitReach)
		{
			cache->reach = explicitReach;
		}
		else if (cache->boundsValid)
		{
			cache->reach = cache->maxs[0] + 18.f;
		}
		if (weaponDef[weapon].suppressed && hasSuppressorLength)
		{
			cache->reach += suppressorLength;
		}
	}
	tce_weaponCollisionBoundsInitialized = qtrue;
}

int BG_GetMD3CollisionBounds(int weapon, float *mins, float *maxs)
{
	const tce_weaponCollisionBounds_t *cache;
	if (weapon < 0 || weapon >= TCE_MAX_WEAPONS)
	{
		return 0;
	}
	cache = &tce_weaponCollisionBounds[weapon];
	if (!cache->boundsValid)
	{
		return 0;
	}
	VectorCopy(cache->mins, mins);
	VectorCopy(cache->maxs, maxs);
	return 1;
}

float BG_GetMD3CollisionReach(int weapon)
{
	return tce_weaponCollisionBoundsInitialized &&
	       weapon >= 0 && weapon < TCE_MAX_WEAPONS ?
	       tce_weaponCollisionBounds[weapon].reach : 48.f;
}

float BG_GetMD3CollisionRadius(int weapon)
{
	return tce_weaponCollisionBoundsInitialized &&
	       weapon >= 0 && weapon < TCE_MAX_WEAPONS ?
	       tce_weaponCollisionBounds[weapon].radius : 1.5f;
}

float BG_GetMD3AdsCollisionScale(int weapon)
{
	return tce_weaponCollisionBoundsInitialized &&
	       weapon >= 0 && weapon < TCE_MAX_WEAPONS ?
	       tce_weaponCollisionBounds[weapon].adsCollisionScale : .85f;
}

int TCE_BG_AnimWeaponType(int weapon)
{
	const char *type;
	if (weapon < 0 || weapon >= TCE_MAX_WEAPONS)
	{
		return -1;
	}
	if (weapon == 0)
	{
		return -1;
	}
	if (weapon == 37 || weapon == 38 || weapon == 53 || weapon == 54)
	{
		return ANIM_WEAPTYPE_AKIMBO;
	}
	if (!weaponDef[weapon].parsed)
	{
		return -1;
	}
	type = weaponDef[weapon].weapClass;
	if (!Q_stricmp(type, "P") || !Q_stricmp(type, "AP"))
	{
		return ANIM_WEAPTYPE_PISTOLS;
	}
	if (!Q_stricmp(type, "MP") || !Q_stricmp(type, "SMG"))
	{
		return ANIM_WEAPTYPE_MACHINEGUN;
	}
	if (!Q_stricmp(type, "CAR") || !Q_stricmp(type, "MBR") ||
	    !Q_stricmp(type, "SG") || !Q_stricmp(type, "SR"))
	{
		return ANIM_WEAPTYPE_TWO_HANDED_WEAPONS;
	}
	if (!Q_stricmp(type, "machinegun"))
	{
		return ANIM_WEAPTYPE_MACHINEGUN;
	}
	if (!Q_stricmp(type, "pistols"))
	{
		return ANIM_WEAPTYPE_PISTOLS;
	}
	if (!Q_stricmp(type, "two_handed_weapons"))
	{
		return ANIM_WEAPTYPE_TWO_HANDED_WEAPONS;
	}
	if (!Q_stricmp(type, "akimbo"))
	{
		return ANIM_WEAPTYPE_AKIMBO;
	}
	return -1;
}

tce_weaponDef_t   weaponDef[TCE_MAX_WEAPONS];
tce_weaponDef_t   altWeaponDef[TCE_MAX_WEAPONS];
tce_gearDef_t     gearDef;

/* Per-owner alternate-form selection. Pmove (server) or the cgame predicted
 * state point this at the owning player's form mask. */
const uint64_t *tce_bgSwitchMask;
static tce_weaponDef_t tce_defView[TCE_MAX_WEAPONS];
static uint64_t        tce_defViewMask;

int BG_TCEWeaponAlternate(uint64_t mask, int weapon)
{
	return (unsigned)weapon < TCE_MAX_WEAPONS && (mask >> weapon & 1) &&
	       weaponDef[weapon].hasWeaponSwitch && gearDef.weaponSwitchFile[weapon][0] &&
	       !gearDef.weaponSwitchID[weapon][0] && altWeaponDef[weapon].parsed;
}

qboolean BG_TCEWeaponSwitchAllowed(const playerState_t *ps)
{
	return ps->pm_type == PM_NORMAL && ps->stats[STAT_HEALTH] > 0 &&
	       ps->persistant[PERS_TEAM] != TEAM_SPECTATOR &&
	       !(ps->eFlags & EF_DEAD) &&
	       !(ps->pm_flags & (PMF_RESPAWNED | PMF_LIMBO | PMF_FOLLOW | PMF_TIME_LOCKPLAYER)) &&
	       !(ps->stats[STAT_TCE_FLAGS] & TCE_STAT_WARMUP_LOCK);
}

void BG_TCEWeaponDefViewReset(void)
{
	tce_defViewMask = 0;
}

tce_weaponDef_t *BG_TCEWeaponDefsRaw(void)
{
	return weaponDef;
}

tce_weaponDef_t *BG_TCEWeaponDefs(void)
{
	uint64_t mask = tce_bgSwitchMask ? *tce_bgSwitchMask : 0;
	int      i;

	if (!mask)
	{
		return weaponDef;
	}
	if (mask != tce_defViewMask)
	{
		memcpy(tce_defView, weaponDef, sizeof(tce_defView));
		for (i = 0; i < TCE_MAX_WEAPONS; ++i)
		{
			if (BG_TCEWeaponAlternate(mask, i))
			{
				tce_defView[i] = altWeaponDef[i];
			}
		}
		tce_defViewMask = mask;
	}
	return tce_defView;
}
tce_gametypeDef_t tce_gametypeDef[8];

/* qagame2002eca0: leave unrelated entries/fields untouched. */
int BG_InitializeGametypeDef(void)
{
	tce_gametypeDef[5].maxClients = 20;
	tce_gametypeDef[5].field04    = 16;
	tce_gametypeDef[5].field0c    = 1;
	tce_gametypeDef[7].maxClients = 36;
	tce_gametypeDef[7].field04    = 32;
	tce_gametypeDef[7].field0c    = 1;
	tce_gametypeDef[2].maxClients = 36;
	tce_gametypeDef[2].field04    = 32;
	tce_gametypeDef[2].field0c    = 1;
	return 1;
}

/* UI400016b0. This is the original official-map classification, not a
 * filesystem existence check: custom maps remain available in the list. */
int BG_MapIsOfficial(const char *mapname)
{
	return !Q_stricmp(mapname, "obj_stadtrand") || !Q_stricmp(mapname, "obj_delta") ||
	       !Q_stricmp(mapname, "obj_railhouse") || !Q_stricmp(mapname, "obj_northport") ||
	       !Q_stricmp(mapname, "obj_village") || !Q_stricmp(mapname, "obj_snow") ||
	       !Q_stricmp(mapname, "obj_hideout");
}

/* TC heavy-weapon table: qagame200b8590 and cgame3009a9b0. Legacy65/66
 * are compared as integers only, never used to index64-slot weapon arrays. */
int TCE_BG_IsHeavyWeapon(int weapon)
{
	switch (weapon)
	{
	case 66: case 31: case 62: case 65: case 35: case 60: return 1;
	default: return 0;
	}
}

int BG_WolfClassToTCE(int playerClass)
{
	switch (playerClass)
	{
	case 2: case 3: return 1;
	case 4: case 5: return 2;
	default: return 0;
	}
}

int BG_WeapIDToWeaponNum(const char *id)
{
	static const struct { const char *name; int weapon; } ids[] =
	{
// Lines 59–67 of src/game/tce_bg.c:
		{ "K1",   TCE_WP_K1   },   // Line 59
		{ "G1",   TCE_WP_G1   },   // Line 60
		{ "G2",   TCE_WP_G2   },   // Line 61
		{ "G3",   TCE_WP_G3   },   // Line 62
		{ "G4",   TCE_WP_G4   },   // Line 63 (NEW)
		{ "G5",   TCE_WP_G5   },   // Line 64 (NEW)
		{ "G6",   TCE_WP_G6   },   // Line 65 (NEW)
		{ "G7",   TCE_WP_G7   },   // Line 66 (NEW)
		{ "DC1",  TCE_WP_DC1  },   // Line 67 (was Line 63)
		{ "SH1",  TCE_WP_SH1  },
		{ "SH2",  TCE_WP_SH2  },
		{ "SHA1", TCE_WP_SHA1 },
		{ "SHA2", TCE_WP_SHA2 },
		{ "SH5",  TCE_WP_SH5  },
		{ "SH7",  TCE_WP_SH7  },
		{ "SH8",  TCE_WP_SH8  },
		{ "TH1",  TCE_WP_TH1  },
		{ "TH2",  TCE_WP_TH2  },
		{ "TH3",  TCE_WP_TH3  },
		{ "TH4",  TCE_WP_TH4  },
		{ "TH5",  TCE_WP_TH5  },
		{ "TH11", TCE_WP_TH11 },
		{ "TH12", TCE_WP_TH12 },
		{ "TH7",  TCE_WP_TH7  },
		{ "TH8",  TCE_WP_TH8  },
		{ "TH9",  TCE_WP_TH9  },
		{ "TH13", TCE_WP_TH13 },
		{ "TH14", TCE_WP_TH14 },
		{ "TH15", TCE_WP_TH15 },
		{ "SH3",  TCE_WP_SH3  },
		{ "SH4",  TCE_WP_SH4  },
		{ "SHA3", TCE_WP_SHA3 },
		{ "SHA4", TCE_WP_SHA4 },
		{ "SH6",  TCE_WP_SH6  },
		{ "TH6",  TCE_WP_TH6  },
		{ "TH10", TCE_WP_TH10 },
		{ "TH16", TCE_WP_TH16 },
		{ "TH17", TCE_WP_TH17 },
		{ "TH18", TCE_WP_TH18 },
		{ "TH19", TCE_WP_TH19 },
		{ "TH20", TCE_WP_TH20 },
	};
	unsigned int i;
	for (i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
		if (!Q_stricmp(id, ids[i].name))
		{
			return ids[i].weapon;
		}
	return 0;
}

int BG_CheckUTWeapon(int weapon)
{
	switch (weapon)
	{
	case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
	case 9: case 10: case 13: case 14: case 23: case 24: case 25:
	case 30: case 32: case 33: case 39: case 40: case 41: case 42:
	case 43: case 44: case 45: case 46: case 47: case 48: case 49:
	case 50: case 51: case 52: return 1;
	default: return 0;
	}
}

int TCE_BG_WeaponInWolfMP(int weapon)
{
	/* Windows 0x30003900. TC:E additionally accepts these non-UT weapons. */
	switch (weapon)
	{
	case 11: case 15: case 16: case 17: case 18: // Line 129
	case 37: case 38: case 53: case 54: return 1; // Line 130
	default: return BG_CheckUTWeapon(weapon);
	}
}

int BG_TCERequiredSkill(int weapon, int role, int team)
{
	if ((unsigned)weapon >= TCE_MAX_WEAPONS || (unsigned)role >= 3)
	{
		Com_Printf("^1ERROR: invalid weapon %d or role %d for required skill\n", weapon, role);
		return 0;
	}
	if (team == TEAM_ALLIES && gearDef.hasRequiredSkillSpecops[weapon])
		return gearDef.requiredSkillSpecops[weapon][role];
	if (team == TEAM_AXIS && gearDef.hasRequiredSkillTerror[weapon])
		return gearDef.requiredSkillTerror[weapon][role];
	return gearDef.requiredSkill[weapon][role];
}

int BG_WeaponIsAvailable(int weapon, int requiredSkill, int weaponTeam,
                         int playerSkill, int playerTeam)
{
	/* Windows 0x30006650. Keep short circuit order: invalid IDs must never
	 * index gearDef. Zero requiredSkill disables a weapon in the original;
	 * negative values are deliberately not treated as zero. */
	return TCE_BG_WeaponInWolfMP(weapon) &&
	       (weaponTeam > 1 || (unsigned int)weaponTeam == (unsigned int)playerTeam - 1u) &&
	       gearDef.weaponFile[weapon][0] != '\0' &&
	       requiredSkill != 0 && requiredSkill <= playerSkill;
}

int BG_FiremodeWeapon(int weapon)
{
	const tce_weaponDef_t *w = &weaponDef[weapon];
	return !w->bolt && ((w->semiauto && w->fullauto) ||
	                    (w->semiauto && w->burst > 1) || (w->semiauto && w->pump) ||
	                    (w->fullauto && w->burst > 1));
}

int BG_SidearmAvailableForPrimary(int sidearm, int primary)
{
	return weaponDef[sidearm].loadoutWeight < 1 || weaponDef[primary].loadoutWeight < 4;
}

int BG_GrenadeSelectionForPrimary(int primary)
{
	int weight = weaponDef[primary].loadoutWeight;
	return weight < 4 ? 21 : weight < 5 ? 20 : 19;
}

int BG_WeapToWeaponOnBack(int weapon)
{
	return weapon;
}
int BG_WeaponOnBackToWeap(int weapon)
{
	return weapon;
}

int TCE_BG_BBoxCollision(const float *minsA, const float *maxsA,
                         const float *minsB, const float *maxsB)
{
	int i;
	for (i = 0; i < 3; ++i)
		if (maxsB[i] < minsA[i] || maxsA[i] < minsB[i])
		{
			return 0;
		}
	return 1;
}

/* qagame2002b330; Linux00081f2c. Unknown top-byte IDs return0. */
unsigned int BG_SurfaceType2Flag(unsigned int material)
{
	static const unsigned char highByte[37] =
	{
		0,  0,  2,  3, 4, 5,  7,  8,  9,  10, 11, 12, 13, 15, 16, 0,  23, 18, 19,
		20, 21, 22, 1, 6, 14, 17, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34
	};
	return material < 37 ? (unsigned int)highByte[material] << 24 : 0;
}

int BG_SurfaceFlag2Type(unsigned int flags)
{
	static const unsigned char type[35] =
	{
		1,  22, 2,  3,  4,  5,  23, 6,  7,  8,  9,  10, 11, 12, 24, 13, 14, 25,
		17, 18, 19, 20, 21, 16, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36
	};
	unsigned int material = flags >> 24;
	if (!material && (flags & 0x14))
	{
		return 0;
	}
	return material < 35 ? type[material] : 0;
}

/* Original pierceTable200b66b0; descriptive field names from2009d500.
 * Data recovered, recursive wall penetration not yet integrated. */
const tce_pierceMaterial_t tcePierceTable[37] =
{
	{ 9999, 16 }, { 2000, 16 }, { 1000, 24 }, { 200,  32 }, { 200,  32 }, { 200,  32 },
	{ 9999, 32 }, { 9999, 32 }, { 200,  32 }, { 200,  32 }, { 50,   64 }, { 200,  32 },
	{ 200,  32 }, { 200,  32 }, { 200,  32 }, { 200,  32 }, { 200,  32 }, { 200,  32 },
	{ 200,  32 }, { 200,  32 }, { 200,  32 }, { 200,  32 }, { 1000, 24 }, { 200,  32 },
	{ 200,  32 }, { 200,  32 }, { 1000, 24 }, { 1000, 24 }, { 1000, 24 }, { 1000, 24 },
	{ 1000, 24 }, { 9999, 32 }, { 9999, 32 }, { 2000, 4  }, { 50,   64 }, { 50,   64 },{ 2000, 16 }
};

int TCE_BG_FootstepForSurface(unsigned int flags)
{
	if (flags & 0x2000)
	{
		return 23;
	}
	if (flags & 0x40)
	{
		return 5;
	}
	switch (BG_SurfaceFlag2Type(flags))
	{
	case 3: case 4: case 33: return 1;
	case 5: return 2;
	case 9: return 3;
	case 6: case 31: return 4;
	case 18: return 6;
	case 19: return 11;
	case 12: return 7;
	case 14: case 34: case 35: return 8;
	case 20: return 12;
	case 21: return 13;
	case 7: case 32: return 10;
	default: return 0;
	}
}

/* qagame 20030500; Linux 000881ce. Team 2 is Specops. */
int BG_DefaultWeaponForClass(int team, int playerClass)
{
	int tcClass = BG_WolfClassToTCE(playerClass);
	if (team == 2)
	{
		return tcClass == 1 ? TCE_WP_TH1 : tcClass == 2 ? TCE_WP_TH13 : TCE_WP_TH2;
	}
	return tcClass == 1 ? TCE_WP_SH7 : tcClass == 2 ? TCE_WP_TH14 : TCE_WP_TH4;
}

/* Original whitelist includes SH3 (52), replacing SDK WP_SILENCED_COLT (41). */
int TCE_BG_SupportsFastReload(int weapon)
{
	switch (weapon)
	{
	case 2: case 7: case 3: case 8: case 10: case 14: case 33: case 52: return 1;
	default: return 0;
	}
}

/* cgame 30008820/30008870. Skill is projected from pm->skill[4]. */
int TCE_PM_NonemptyReloadAnimForWeapon(int weapon, int lightWeaponSkill)
{
	if (weapon == TCE_WP_SH1 || weapon == TCE_WP_SH2 || weapon == TCE_WP_SH5)
	{
		return 9;
	}
	return lightWeaponSkill >= 2 && TCE_BG_SupportsFastReload(weapon) ? 8 : 7;
}

int TCE_PM_ReloadAnimForWeapon(int weapon, int lightWeaponSkill)
{
	if (weapon == 55 || weapon == 56)
	{
		return 8;
	}
	if (weapon == 62)
	{
		return 9;
	}
	return lightWeaponSkill >= 2 && TCE_BG_SupportsFastReload(weapon) ? 8 : 7;
}
