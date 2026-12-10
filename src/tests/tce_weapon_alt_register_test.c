#include "../cgame/tce_weapon_register.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "alternate registration failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int mediaCalls, altSpecsCalls, failCustom, failDefault;
static char mediaNames[4][MAX_QPATH * 3];

const char *CG_ConfigString(int index) { (void)index; return ""; }
void QDECL CG_Printf(const char *format, ...) { (void)format; }

int TCE_CG_RegisterWeaponFromWeaponFile(const char *filename, tce_weaponInfo_t *info)
{
	if (mediaCalls < 4)
		Q_strncpyz(mediaNames[mediaCalls], filename, sizeof(mediaNames[0]));
	++mediaCalls;
	if (strstr(filename, "alternate.weap"))
	{
		if ((strstr(filename, "custom/fixture/") && failCustom) ||
		    (strstr(filename, "custom/default/") && failDefault))
			return 0;
		info->handsModel = 77;
	}
	return 1;
}

int BG_ParseWeaponDef(const char *filename, tce_weaponDef_t *def)
{
	(void)filename;
	def->parsed = 1;
	return 1;
}
int BG_InitializeWeaponDef(tce_weaponDef_t *def) { (void)def; return 1; }
int BG_LoadAlternateWeaponDef(int weapon)
{
	++altSpecsCalls;
	altWeaponDef[weapon].parsed = 1;
	return 1;
}

int main(void)
{
	const int weapon = TCE_WP_TH1;
	weaponInfo_t projection;
	tce_weaponInfo_t source = { 0 };
	source.weaponModel[W_TP_MODEL].model = 123;
	source.weaponModel[W_TP_MODEL].skin[2] = 45;
	source.partModels[W_TP_MODEL][3].model = 678;
	strcpy(source.partModels[W_TP_MODEL][3].tagName, "tag_scope");
	source.animations[0].firstFrame = 11;
	TCE_CG_ProjectWeaponMedia(&projection, &source);
	CHECK(projection.weaponModel[W_TP_MODEL].model == 123);
	CHECK(projection.weaponModel[W_TP_MODEL].skin[2] == 45);
	CHECK(projection.partModels[W_TP_MODEL][3].model == 678);
	CHECK(!strcmp(projection.partModels[W_TP_MODEL][3].tagName, "tag_scope"));
	CHECK(projection.weapAnimations[0].firstFrame == 11);
	memset(&gearDef, 0, sizeof(gearDef));
	strcpy(gearDef.customWeaponGroup, "fixture");
	strcpy(gearDef.weaponFile[weapon], "primary");
	strcpy(gearDef.weaponSwitchFile[weapon], "alternate");
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(mediaCalls == 2 && altSpecsCalls == 1);
	CHECK(!strcmp(mediaNames[0], "custom/fixture/weapons/alternate.weap"));
	CHECK(tce_cg_altWeapons[weapon].registered && tce_cg_altWeapons[weapon].handsModel == 77);
	CHECK(tce_cg_altWeapons[weapon].standCollisionScale == 1.f);
	mediaCalls = altSpecsCalls = 0;
	failCustom = 1;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(mediaCalls == 3 && altSpecsCalls == 1);
	CHECK(!strcmp(mediaNames[1], "custom/default/weapons/alternate.weap"));
	CHECK(tce_cg_altWeapons[weapon].registered);
	mediaCalls = altSpecsCalls = 0;
	failDefault = 1;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(mediaCalls == 3 && altSpecsCalls == 1 && !tce_cg_altWeapons[weapon].registered);
	gearDef.weaponFile[weapon][0] = '\0';
	failCustom = failDefault = mediaCalls = altSpecsCalls = 0;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(mediaCalls == 1 && altSpecsCalls == 1 && tce_cg_altWeapons[weapon].registered);
	strcpy(gearDef.weaponFile[weapon], "primary");
	strcpy(gearDef.weaponSwitchID[weapon], "TH2");
	mediaCalls = altSpecsCalls = 0;
	TCE_CG_RegisterWeapon(weapon, 1);
	CHECK(mediaCalls == 1 && altSpecsCalls == 0 && !altWeaponDef[weapon].parsed);
	puts("alternate weapon registration passed");
	return 0;
}
