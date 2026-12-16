/* Recovered from cgame_mp_x86.dll:30007390 and Linux BG_ParseWeaponDef.
 * Uses the SDK's engine parser, including its preprocessing and token rules.
 */
#include "q_shared.h"
#include "bg_public.h"
#include "tce_bg.h"

char tce_customReticleShader[TCE_MAX_WEAPONS][MAX_QPATH];
char tce_altCustomReticleShader[TCE_MAX_WEAPONS][MAX_QPATH];

int TCE_PWF_ParseError(int handle, const char *format, ...)
{
	static char message[4096];
	char        filename[128];
	int         line = 0;
	va_list     args;
	va_start(args, format);
	Q_vsnprintf(message, sizeof(message), format, args);
	va_end(args);
	filename[0] = 0;
	trap_PC_SourceFileAndLine(handle, filename, &line);
	Com_Printf("^1ERROR: %s, line %d: %s\n", filename, line, message);
	trap_PC_FreeSource(handle);
	return 0;
}

int BG_ParseWeaponDef(const char *filename, tce_weaponDef_t *definition)
{
	enum { FIELD_INT, FIELD_FLOAT, FIELD_STRING, FIELD_NONNEG_INT };
	static const struct
	{
		const char *name;
		size_t offset;
		int type;
		const char *error;
	} fields[] =
	{
#define FIELD(name, type, message) { #name, offsetof(tce_weaponDef_t, name), type, message \
}
		FIELD(weapClass, FIELD_STRING, "expected weapClass identifier"),
		FIELD(caliberClass, FIELD_STRING, "expected caliberClass identifier"),
		FIELD(maxclip, FIELD_INT, "expected maxclip value"),
		FIELD(startClips, FIELD_NONNEG_INT, "expected non-negative startClips value"),
		FIELD(semiauto, FIELD_INT, "expected semiauto value"),
		FIELD(fullauto, FIELD_INT, "expected fullauto value"),
		FIELD(burst, FIELD_INT, "expected burst value"),
		FIELD(pump, FIELD_INT, "expected pump value"),
		FIELD(bolt, FIELD_INT, "expected bolt value"),
		FIELD(singleReload, FIELD_INT, "expected singleReload value"),
		FIELD(scoped, FIELD_FLOAT, "expected scoped value"),
		FIELD(scopeReticleType, FIELD_INT, "expected scopeReticleType value"),
		FIELD(useScopeReticleShader, FIELD_INT, "expected useScopeReticleShader value"),
		FIELD(nightVision, FIELD_INT, "expected nightVision value"),
		FIELD(longWaveIR, FIELD_INT, "expected longWaveIR value"),
		FIELD(suppressed, FIELD_INT, "expected suppressed value"),
		FIELD(subsonic, FIELD_INT, "expected subsonic value"),
		FIELD(jamPercentage, FIELD_FLOAT, "expected jamPercentage value"),
		FIELD(grenadeTimer, FIELD_INT, "expected grenadeTimer value"),
		FIELD(RPMmodifierAuto, FIELD_NONNEG_INT, "expected non-negative RPMmodifierAuto value"),
		FIELD(RPMmodifierBurst, FIELD_NONNEG_INT, "expected non-negative RPMmodifierBurst value"),
		FIELD(noTacMode, FIELD_INT, "expected noTacMode value"),
		{ "HasTracerRed", offsetof(tce_weaponDef_t, hasTracerRed), FIELD_INT, "expected HasTracerRed value" },
		{ "HasTracerGreen", offsetof(tce_weaponDef_t, hasTracerGreen), FIELD_INT, "expected HasTracerGreen value" },
		FIELD(usesWolfAnim, FIELD_INT, "expected usesWolfAnimvalue"),
		FIELD(usesPistolAnimMod, FIELD_INT, "expected usesPistolAnimMod value"),
		FIELD(usesRecoilAnimMod, FIELD_INT, "expected usesRecoilAnimMod value"),
		{ "HasFlashlight", offsetof(tce_weaponDef_t, hasFlashlight), FIELD_INT, "expected HasFlashlight value" },
		FIELD(hasWeaponSwitch, FIELD_INT, "expected HasWeaponSwitch value"),
		FIELD(weaponSwitchInstant, FIELD_INT, "expected WeaponSwitchInstant value"),
		FIELD(weaponSwitchAmmoPool, FIELD_INT, "expected WeaponSwitchAmmoPool value"),
		FIELD(weaponSwitchToggleScope, FIELD_INT, "expected WeaponSwitchToggleScope value"),
		FIELD(weaponSwitchDisableScope, FIELD_INT, "expected WeaponSwitchDisableScope value"),
		FIELD(weaponSwitchEnableScope, FIELD_INT, "expected WeaponSwitchEnableScope value"),
		FIELD(weaponSwitchTransition, FIELD_INT, "expected WeaponSwitchTransition value")
#undef FIELD
	};
	pc_token_t   token;
	unsigned int i;
	int          ok, handle, hasCustomReticleShader = 0;
	char         ignoredReticleShader[MAX_QPATH];
	char         *customReticleShader = NULL;
	uintptr_t    definitionAddress = (uintptr_t)definition;
	uintptr_t    primaryAddress = (uintptr_t)&weaponDef[0];
	uintptr_t    alternateAddress = (uintptr_t)&altWeaponDef[0];
	size_t       definitionOffset;

	if (definitionAddress >= primaryAddress &&
	    definitionAddress - primaryAddress < sizeof(weaponDef))
	{
		definitionOffset = definitionAddress - primaryAddress;
		if (definitionOffset % sizeof(tce_weaponDef_t) == 0)
		{
			customReticleShader = tce_customReticleShader[
				definitionOffset / sizeof(tce_weaponDef_t)];
			customReticleShader[0] = '\0';
		}
	}
	else if (definitionAddress >= alternateAddress &&
	         definitionAddress - alternateAddress < sizeof(altWeaponDef))
	{
		definitionOffset = definitionAddress - alternateAddress;
		if (definitionOffset % sizeof(tce_weaponDef_t) == 0)
		{
			customReticleShader = tce_altCustomReticleShader[
				definitionOffset / sizeof(tce_weaponDef_t)];
			customReticleShader[0] = '\0';
		}
	}

	definition->RPMmodifierAuto = 0;
	definition->RPMmodifierBurst = 0;
	definition->maxclipSpecified = qfalse;
	definition->hasWeaponSwitch = 0;
	definition->weaponSwitchInstant = 0;
	definition->weaponSwitchAmmoPool = 0;
	definition->weaponSwitchToggleScope = 0;
	definition->weaponSwitchDisableScope = 0;
	definition->weaponSwitchEnableScope = 0;
	definition->weaponSwitchTransition = 0;
	handle = trap_PC_LoadSource(filename);
	if (!handle)
	{
		return 0;
	}
	definition->hasFlashlight = qfalse;
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "weaponDef"))
	{
		return TCE_PWF_ParseError(handle, "expected 'weaponDef'");
	}
	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return TCE_PWF_ParseError(handle, "expected '{'");
	}
	while (trap_PC_ReadToken(handle, &token) && token.string[0] != '}')
	{
		if (!Q_stricmp(token.string, "useCustomReticleShader"))
		{
			char *shaderPath = customReticleShader ? customReticleShader : ignoredReticleShader;
			ok = PC_String_ParseNoAlloc(handle, shaderPath, MAX_QPATH);
			if (!ok)
			{
				return TCE_PWF_ParseError(handle, "expected useCustomReticleShader path");
			}
			definition->useScopeReticleShader = 1;
			hasCustomReticleShader = 1;
			continue;
		}
		for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
			if (!Q_stricmp(token.string, fields[i].name))
			{
				break;
			}
		if (i == sizeof(fields) / sizeof(fields[0]))
		{
			return TCE_PWF_ParseError(handle, "unknown token '%s'", token.string);
		}
		if (fields[i].type == FIELD_STRING)
		{
			ok = PC_String_ParseNoAlloc(handle, (char *)definition + fields[i].offset, 64);
		}
		else if (fields[i].type == FIELD_FLOAT)
		{
			ok = PC_Float_Parse(handle, (float *)((char *)definition + fields[i].offset));
		}
		else
		{
			ok = PC_Int_Parse(handle, (int *)((char *)definition + fields[i].offset));
			if (ok && fields[i].type == FIELD_NONNEG_INT &&
			    *(int *)((char *)definition + fields[i].offset) < 0)
			{
				ok = 0;
			}
		}
		if (!ok)
		{
			return TCE_PWF_ParseError(handle, "%s", fields[i].error);
		}
		if (fields[i].offset == offsetof(tce_weaponDef_t, maxclip))
		{
			definition->maxclipSpecified = qtrue;
			if (definition->maxclip < 0)
				definition->maxclip = 0;
			else if (definition->maxclip > TCE_MAX_CLIP_AMMO)
				definition->maxclip = TCE_MAX_CLIP_AMMO;
		}
		else if (fields[i].offset == offsetof(tce_weaponDef_t, weaponSwitchTransition) &&
		         definition->weaponSwitchTransition < 0)
		{
			definition->weaponSwitchTransition = 0;
		}
	}
	if (hasCustomReticleShader)
	{
		definition->useScopeReticleShader = 1;
	}
	if (!!definition->weaponSwitchToggleScope + !!definition->weaponSwitchDisableScope +
	    !!definition->weaponSwitchEnableScope > 1)
	{
		definition->parsed = 0;
		return TCE_PWF_ParseError(handle, "conflicting WeaponSwitch scope flags");
	}
	/* Original accepts EOF after the opening brace; preserve that behavior. */
	definition->parsed = 1;
	trap_PC_FreeSource(handle);
	return 1;
}

int BG_LoadAlternateWeaponDef(int weapon)
{
	tce_weaponDef_t *definition;
	char filename[MAX_QPATH * 3];

	if (weapon <= 0 || weapon >= TCE_MAX_WEAPONS)
	{
		Com_Printf("^1ERROR: invalid alternate weapon %d\n", weapon);
		return 0;
	}
	definition = &altWeaponDef[weapon];
	BG_TCEWeaponDefViewReset();
	memset(definition, 0, sizeof(*definition));
	if (!gearDef.weaponSwitchFile[weapon][0] || gearDef.weaponSwitchID[weapon][0])
	{
		return 0;
	}
	definition->startClips = gearDef.startClips[weapon];
	Com_sprintf(filename, sizeof(filename), "custom/%s/weapons/%s.specs",
	            gearDef.customWeaponGroup, gearDef.weaponSwitchFile[weapon]);
	if (!BG_ParseWeaponDef(filename, definition))
	{
		Com_Printf("^3WARNING: failed to load alternate specs for weapon %d from %s; trying default\n",
		           weapon, filename);
		memset(definition, 0, sizeof(*definition));
		definition->startClips = gearDef.startClips[weapon];
		Com_sprintf(filename, sizeof(filename), "custom/default/weapons/%s.specs",
		            gearDef.weaponSwitchFile[weapon]);
		if (!BG_ParseWeaponDef(filename, definition))
		{
			Com_Printf("^1WARNING: failed to load alternate specs for weapon %d from %s\n",
			           weapon, filename);
			memset(definition, 0, sizeof(*definition));
			return 0;
		}
	}
	if (!BG_InitializeWeaponDef(definition))
	{
		Com_Printf("^1WARNING: failed to initialize alternate specs for weapon %d from %s\n",
		           weapon, filename);
		memset(definition, 0, sizeof(*definition));
		return 0;
	}
	return 1;
}
