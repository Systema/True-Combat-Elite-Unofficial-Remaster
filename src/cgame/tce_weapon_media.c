/* Recovered client media parser subtree. Addresses and validation in ledger.
 * TCE_ names keep the different TC:E media ABI separate from the ET renderer.
 */
#include "cg_local.h"
#include "tce_weapon_media.h"

vec3_t tce_cg_gunViewOffsetDuck[64];
qboolean tce_cg_hasGunViewOffsetDuck[64];
vec3_t tce_cg_altGunViewOffsetDuck[64];
qboolean tce_cg_hasAltGunViewOffsetDuck[64];

void TCE_CG_ProjectWeaponMedia(weaponInfo_t *w, const tce_weaponInfo_t *t)
{
	int v, p;
	memset(w, 0, sizeof(*w)); w->registered = qtrue;
	memcpy(w->weapAnimations, t->animations, sizeof(t->animations));
	w->handsModel = t->handsModel; w->standModel = t->standModel; w->droppedAnglesHack = t->droppedAnglesHack;
	for (v = 0; v < 3; ++v)
	{
		w->weaponModel[v].model = t->weaponModel[v].model;
		memcpy(w->weaponModel[v].skin, t->weaponModel[v].skin, sizeof(w->weaponModel[v].skin));
		for (p = 0; p < 7; ++p)
		{
			Q_strncpyz(w->partModels[v][p].tagName, t->partModels[v][p].tagName, MAX_QPATH);
			w->partModels[v][p].model = t->partModels[v][p].model;
			memcpy(w->partModels[v][p].skin, t->partModels[v][p].skin, sizeof(w->partModels[v][p].skin));
		}
	}
	memcpy(w->flashModel, t->flashModel, sizeof(w->flashModel));
	memcpy(w->modModels, t->modModels, sizeof(w->modModels));
	VectorCopy(t->flashDlightColor, w->flashDlightColor);
	memcpy(w->flashSound, t->flashSound, sizeof(w->flashSound));
	memcpy(w->flashEchoSound, t->flashEchoSound, sizeof(w->flashEchoSound));
	memcpy(w->lastShotSound, t->lastShotSound, sizeof(w->lastShotSound));
	w->weaponIcon[0] = t->weaponIcon; w->weaponIcon[1] = t->weaponSelectedIcon;
	w->missileModel = t->missileModel; w->missileAlliedSkin = t->missileAlliedSkin; w->missileAxisSkin = t->missileAxisSkin;
	w->missileSound = t->missileSound; w->missileDlight = t->missileDlight; w->missileRenderfx = t->missileRenderfx;
	VectorCopy(t->missileDlightColor, w->missileDlightColor);
	w->ejectBrassFunc = t->ejectBrass == TCE_BRASS_MACHINEGUN ? CG_MachineGunEjectBrass :
	                    t->ejectBrass == TCE_BRASS_PANZERFAUST ? CG_PanzerFaustEjectBrass : NULL;
	w->readySound = t->readySound; w->firingSound = t->firingSound; w->overheatSound = t->overheatSound;
	w->reloadSound = t->reloadSound; w->reloadFastSound = t->reloadFastSound;
	w->spinupSound = t->spinupSound; w->spindownSound = t->spindownSound; w->switchSound = t->switchSound;
}

int TCE_CG_PickWeaponSound(const int sounds[4])
{
	int i, count = 0, choice;
	for (i = 0; i < 4; ++i)
		if (sounds[i]) ++count;
	if (!count) return 0;
	choice = rand() % count;
	for (i = 0; i < 4; ++i)
		if (sounds[i] && choice-- == 0) return sounds[i];
	return 0;
}

void TCE_CG_GetGunViewOffsetDuck(int weapon, const vec3_t fallback, vec3_t offset)
{
	if (weapon >= 0 && weapon < 64 && tce_cg_hasGunViewOffsetDuck[weapon])
	{
		VectorCopy(tce_cg_gunViewOffsetDuck[weapon], offset);
	}
	else
	{
		VectorCopy(fallback, offset);
	}
}

static void FormatDiagnostic(char *destination, const char *format, ...)
{
	va_list args;
	va_start(args, format); Q_vsnprintf(destination, 1024, format, args); va_end(args);
}

int TCE_CG_RW_ParseError(int handle, const char *format, ...)
{
	static char message[4096];
	char        filename[128], diagnostic[1024];
	int         line = 0;
	va_list     args;
	va_start(args, format); Q_vsnprintf(message, sizeof(message), format, args); va_end(args);
	filename[0] = 0;
	trap_PC_SourceFileAndLine(handle, filename, &line);
	/* The original Com_Printf intermediary has a 1024-byte buffer. */
	FormatDiagnostic(diagnostic, "^1ERROR: %s, line %d: %s\n", filename, line, message);
	CG_Printf("%s", diagnostic);
	trap_PC_FreeSource(handle);
	return 0;
}

int TCE_CG_RW_ParseWeaponLinkPart(int handle, tce_weaponInfo_t *info, int view)
{
	pc_token_t      token;
	char            filename[64];
	int             index;
	tce_partModel_t *part;
	if (!PC_Int_Parse(handle, &index))
	{
		return TCE_CG_RW_ParseError(handle, "expected part index");
	}
	if (index < 0 || index >= 7)
	{
		return TCE_CG_RW_ParseError(handle, "part index out of bounds");
	}
	part = &info->partModels[view][index];
	memset(part, 0, sizeof(*part));
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_CG_RW_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		if (!Q_stricmp(token.string, "tag"))
		{
			if (!PC_String_ParseNoAlloc(handle, part->tagName, sizeof(part->tagName)))
			{
				return TCE_CG_RW_ParseError(handle, "expected tag name");
			}
		}
		else if (!Q_stricmp(token.string, "model"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return TCE_CG_RW_ParseError(handle, "expected model filename");
			}
			part->model = trap_R_RegisterModel(filename);
		}
		else if (!Q_stricmp(token.string, "skin") || !Q_stricmp(token.string, "axisSkin") || !Q_stricmp(token.string, "alliedSkin"))
		{
			int skin = !Q_stricmp(token.string, "skin") ? 0 : !Q_stricmp(token.string, "axisSkin") ? 1 : 2;
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return TCE_CG_RW_ParseError(handle, "expected skin filename");
			}
			part->skin[skin] = trap_R_RegisterSkin(filename);
		}
		else if (!Q_stricmp(token.string, "RDF_PORTALSCOPE"))
		{
			part->portalScope = 1;
		}
		else if (!Q_stricmp(token.string, "RDF_NOPORTALSCOPE"))
		{
			part->noPortalScope = 1;
		}
		else if (!Q_stricmp(token.string, "RDF_TACVIEW"))
		{
			part->tacView = 1;
		}
		else if (!Q_stricmp(token.string, "RDF_NOTACVIEW"))
		{
			part->noTacView = 1;
		}
		else if (!Q_stricmp(token.string, "modFlags"))
		{
			if (!PC_Int_Parse(handle, &part->modFlags))
			{
				return TCE_CG_RW_ParseError(handle, "expected modFlags value");
			}
		}
		else
		{
			return TCE_CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}
	return 1;
}

int TCE_CG_RW_ParseWeaponLink(int handle, tce_weaponInfo_t *info, int view)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_CG_RW_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		if (Q_stricmp(token.string, "part"))
		{
			return TCE_CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
		if (!TCE_CG_RW_ParseWeaponLinkPart(handle, info, view))
		{
			return 0;
		}
	}
	return 1;
}

int TCE_CG_RW_ParseViewType(int handle, tce_weaponInfo_t *info, int view)
{
	pc_token_t token;
	char       filename[64];
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_CG_RW_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		if (!Q_stricmp(token.string, "weaponLink"))
		{
			if (!TCE_CG_RW_ParseWeaponLink(handle, info, view))
			{
				return 0;
			}
		}
		else if (!view && !Q_stricmp(token.string, "collisionModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return TCE_CG_RW_ParseError(handle, "expected collisionModel filename");
			}
			info->collisionModel = trap_R_RegisterModel(filename);
		}
		else if (!Q_stricmp(token.string, "model") || !Q_stricmp(token.string, "flashModel"))
		{
			int flash = !Q_stricmp(token.string, "flashModel");
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return TCE_CG_RW_ParseError(handle, flash ? "expected flashModel filename" : "expected model filename");
			}
			if (flash)
			{
				info->flashModel[view] = trap_R_RegisterModel(filename);
			}
			else
			{
				info->weaponModel[view].model = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "skin") || !Q_stricmp(token.string, "axisSkin") || !Q_stricmp(token.string, "alliedSkin"))
		{
			int skin = !Q_stricmp(token.string, "skin") ? 0 : !Q_stricmp(token.string, "axisSkin") ? 1 : 2;
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return TCE_CG_RW_ParseError(handle, "expected skin filename");
			}
			info->weaponModel[view].skin[skin] = trap_R_RegisterSkin(filename);
		}
		else
		{
			return TCE_CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}
	return 1;
}

int TCE_CG_RW_ParseModModel(int handle, tce_weaponInfo_t *info)
{
	int  index;
	char filename[64];
	if (!PC_Int_Parse(handle, &index))
	{
		return TCE_CG_RW_ParseError(handle, "expected mod index");
	}
	if (index < 0 || index >= 6)
	{
		return TCE_CG_RW_ParseError(handle, "mod index out of bounds");
	}
	if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
	{
		return TCE_CG_RW_ParseError(handle, "expected model filename");
	}
	info->modModels[index] = trap_R_RegisterModel(filename);
	if (!info->modModels[index])
	{
		info->modModels[index] = trap_R_RegisterShader(filename);
	}
	return 1;
}
