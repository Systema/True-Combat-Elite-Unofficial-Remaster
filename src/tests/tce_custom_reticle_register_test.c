#include "../cgame/tce_weapon_register.c"
#include <stdio.h>

#undef vsnprintf

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "custom reticle registration failed at %d: %s\n", __LINE__, #condition); \
		return 1; \
	} \
} while (0)

tce_weaponDef_t weaponDef[TCE_MAX_WEAPONS];
tce_weaponDef_t altWeaponDef[TCE_MAX_WEAPONS];
tce_gearDef_t gearDef;
char tce_customReticleShader[TCE_MAX_WEAPONS][MAX_QPATH];
char tce_altCustomReticleShader[TCE_MAX_WEAPONS][MAX_QPATH];
int tce_customWeaponIcons[64];
vec3_t tce_cg_gunViewOffsetDuck[64];
qboolean tce_cg_hasGunViewOffsetDuck[64];
vec3_t tce_cg_altGunViewOffsetDuck[64];
qboolean tce_cg_hasAltGunViewOffsetDuck[64];

static int parsePrimaryPath, parseAlternatePath, failPrimaryParse;
static int shaderCalls;
static char registeredPaths[8][MAX_QPATH];
static char vaBuffer[4][MAX_QPATH * 3];
static int vaIndex;

const char *CG_ConfigString(int index)
{
	(void)index;
	return "";
}

void QDECL CG_Printf(const char *format, ...)
{
	(void)format;
}

void QDECL Com_sprintf(char *buffer, int size, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vsnprintf(buffer, (size_t)size, format, args);
	va_end(args);
}

char *va(const char *format, ...)
{
	char *buffer = vaBuffer[vaIndex++ & 3];
	va_list args;
	va_start(args, format);
	vsnprintf(buffer, sizeof(vaBuffer[0]), format, args);
	va_end(args);
	return buffer;
}

void Q_strncpyz(char *destination, const char *source, int size)
{
	if (size <= 0)
	{
		return;
	}
	strncpy(destination, source, (size_t)size - 1);
	destination[size - 1] = '\0';
}

int TCE_CG_RegisterWeaponFromWeaponFile(const char *filename, tce_weaponInfo_t *info)
{
	(void)filename;
	(void)info;
	return 1;
}

int BG_ParseWeaponDef(const char *filename, tce_weaponDef_t *definition)
{
	int weapon;
	(void)filename;
	for (weapon = 1; weapon < TCE_MAX_WEAPONS; ++weapon)
	{
		if (definition == &weaponDef[weapon])
		{
			tce_customReticleShader[weapon][0] = '\0';
			break;
		}
	}
	if (failPrimaryParse)
	{
		return 0;
	}
	for (weapon = 1; weapon < TCE_MAX_WEAPONS; ++weapon)
	{
		if (definition == &weaponDef[weapon])
		{
			if (parsePrimaryPath)
			{
				strcpy(tce_customReticleShader[weapon], "gfx/primary");
			}
			definition->useScopeReticleShader = parsePrimaryPath;
			definition->parsed = 1;
			return 1;
		}
	}
	return 0;
}

int BG_InitializeWeaponDef(tce_weaponDef_t *definition)
{
	(void)definition;
	return 1;
}

int BG_LoadAlternateWeaponDef(int weapon)
{
	altWeaponDef[weapon].parsed = 1;
	tce_altCustomReticleShader[weapon][0] = '\0';
	if (parseAlternatePath)
	{
		strcpy(tce_altCustomReticleShader[weapon], "gfx/alternate");
	}
	return 1;
}

void BG_TCEWeaponDefViewReset(void) {}

qhandle_t trap_R_RegisterShaderNoMip(const char *name)
{
	Q_strncpyz(registeredPaths[shaderCalls], name, sizeof(registeredPaths[0]));
	return 300 + ++shaderCalls;
}

int main(void)
{
	const int weapon = TCE_WP_TH1;

	strcpy(gearDef.customWeaponGroup, "fixture");
	strcpy(gearDef.weaponFile[weapon], "primary");
	strcpy(gearDef.weaponSwitchFile[weapon], "alternate");
	parsePrimaryPath = parseAlternatePath = 1;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(shaderCalls == 2);
	CHECK(!strcmp(registeredPaths[0], "gfx/alternate"));
	CHECK(!strcmp(registeredPaths[1], "gfx/primary"));
	CHECK(tce_cg_altCustomReticleShader[weapon] == 301);
	CHECK(tce_cg_customReticleShader[weapon] == 302);
	CHECK(weaponDef[weapon].useScopeReticleShader == 1);

	parsePrimaryPath = parseAlternatePath = 0;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(shaderCalls == 2);
	CHECK(tce_cg_customReticleShader[weapon] == 0);
	CHECK(tce_cg_altCustomReticleShader[weapon] == 0);

	parsePrimaryPath = 1;
	failPrimaryParse = 1;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(shaderCalls == 2);
	CHECK(tce_cg_customReticleShader[weapon] == 0);
	puts("primary and alternate custom reticle registration passed");
	return 0;
}
