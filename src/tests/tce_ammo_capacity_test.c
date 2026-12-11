#include "../game/g_items.c"
#include "../game/tce_weapon_parse.c"
#include "../game/tce_gear_parse.c"
#include <ctype.h>
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "ammo capacity test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static const char *input;
static const char *loadFixture = "weaponDef { weapClass CAR maxclip 17 }";
static int recordLoads, failLoads, loadCount;
static char loadNames[3][MAX_QPATH * 3];

void QDECL Com_Printf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vfprintf(stderr, fmt, args);
	va_end(args);
}

int trap_PC_LoadSource(const char *filename)
{
	if (recordLoads)
	{
		if (loadCount < 3)
			Q_strncpyz(loadNames[loadCount], filename, sizeof(loadNames[0]));
		++loadCount;
		if (loadCount <= failLoads)
			return 0;
		input = loadFixture;
	}
	return 1;
}

int trap_PC_FreeSource(int handle)
{
	(void)handle;
	return 1;
}

int trap_PC_SourceFileAndLine(int handle, char *filename, int *line)
{
	(void)handle;
	strcpy(filename, "fixture");
	*line = 1;
	return 1;
}

int trap_PC_ReadToken(int handle, pc_token_t *token)
{
	size_t n = 0;
	(void)handle;
	while (isspace((unsigned char)*input))
		++input;
	if (!*input)
		return 0;
	memset(token, 0, sizeof(*token));
	if (*input == '{' || *input == '}' || *input == '-')
		token->string[n++] = *input++;
	else
		while (*input && !isspace((unsigned char)*input) &&
		       *input != '{' && *input != '}' && n < sizeof(token->string) - 1)
			token->string[n++] = *input++;
	if (isdigit((unsigned char)token->string[0]))
	{
		token->type = TT_NUMBER;
		token->intvalue = atoi(token->string);
		token->floatvalue = (float)token->intvalue;
	}
	return 1;
}

static int parseWeapon(tce_weaponDef_t *weapon, const char *text, int clips)
{
	memset(weapon, 0, sizeof(*weapon));
	input = text;
	if (!BG_ParseWeaponDef("fixture.specs", weapon))
		return 0;
	weapon->startClips = clips;
	return BG_InitializeWeaponDef(weapon);
}

int main(void)
{
	static gentity_t ent;
	static gclient_t client;
	tce_gearDef_t gear = { 0 };
	tce_weaponDef_t *weapon = &weaponDef[TCE_WP_TH1];
	const char *classes[] = { "P", "SMG", "CAR", "MBR", "SG", "SR", "K", "DC", "G" };
	const char *calibers[] = { "9x19", "556x45", "76", "338LAPUA" };
	char spec[128];
	int i, j;

	client.tceWeaponSwitchMask = (uint64_t)1 << TCE_WP_TH1;
	client.tceAltAmmoClip[TCE_WP_TH1] = 7;
	client.tceAltAmmo[TCE_WP_TH1] = 14;
	client.tceWeaponSwitchSequence = 5;
	client.tceWeaponSwitchAck = 3;
	client.tceWeaponSwitchQueued = 2;
	client.pmext.tceWeaponSwitchPending = 1;
	client.pmext.tceWeaponSwitchGuardEnd = 1;
	client.ps.weapon = TCE_WP_TH1;
	client.ps.weaponstate = WEAPON_DROPPING;
	client.ps.weaponTime = 100;
	G_TCEWeaponSwitchReset(&client);
	CHECK(!client.tceWeaponSwitchMask && !client.tceAltAmmoClip[TCE_WP_TH1] &&
	      !client.tceAltAmmo[TCE_WP_TH1] && !client.tceWeaponSwitchQueued);
	CHECK(client.tceWeaponSwitchAck == 5 && client.tceWeaponSwitchDirty);
	CHECK(!client.pmext.tceWeaponSwitchPending && !client.pmext.tceWeaponSwitchGuardEnd &&
	      client.ps.weaponstate == WEAPON_READY && !client.ps.weaponTime &&
	      client.ps.nextWeapon == TCE_WP_TH1);

	for (i = 0; i < (int)(sizeof(classes) / sizeof(classes[0])); ++i)
	{
		for (j = 0; j < (int)(sizeof(calibers) / sizeof(calibers[0])); ++j)
		{
			Com_sprintf(spec, sizeof(spec), "weaponDef { weapClass %s caliberClass %s maxclip 200 }",
			            classes[i], calibers[j]);
			CHECK(parseWeapon(weapon, spec, 1));
			CHECK(weapon->maxclip == 200 && weapon->startingClip == 200);
		}
	}
	CHECK(parseWeapon(weapon, "weaponDef { weapClass SG caliberClass 76 maxclip 201 }", 1));
	CHECK(weapon->maxclip == 200 && weapon->startingClip == 200);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR maxclip - 1 }", 5));
	CHECK(weapon->maxclip == 0 && weapon->startingClip == 0 && weapon->maxammo == 0);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR maxclip 0 }", 5));
	CHECK(weapon->maxclip == 0 && weapon->startingClip == 0 && weapon->maxammo == 0);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR }", -1));
	CHECK(weapon->maxclip == 30 && weapon->startingClip == 30 && weapon->startingAmmo == 90);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR hasweaponswitch 1 "
	                  "WeaponSwitchInstant 1 WeaponSwitchAmmoPool 1 WeaponSwitchEnableScope 1 "
	                  "WeaponSwitchTransition 750 }", 1));
	CHECK(weapon->hasWeaponSwitch == 1 && weapon->weaponSwitchInstant == 1);
	CHECK(weapon->weaponSwitchTransition == 750);
	CHECK(weapon->weaponSwitchAmmoPool == 1 && weapon->weaponSwitchEnableScope == 1);
	CHECK(!weapon->weaponSwitchDisableScope && !weapon->weaponSwitchToggleScope);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR }", 1));
	CHECK(!weapon->hasWeaponSwitch && !weapon->weaponSwitchInstant &&
	      !weapon->weaponSwitchAmmoPool && !weapon->weaponSwitchToggleScope &&
	      !weapon->weaponSwitchDisableScope && !weapon->weaponSwitchEnableScope &&
	      !weapon->weaponSwitchTransition);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR WeaponSwitchTransition - 20 }", 1));
	CHECK(weapon->weaponSwitchTransition == 0);
	CHECK(!parseWeapon(weapon, "weaponDef { WeaponSwitchToggleScope 1 WeaponSwitchDisableScope 1 }", 1));
	CHECK(!parseWeapon(weapon, "weaponDef { WeaponSwitchEnableScope 1 WeaponSwitchDisableScope 1 }", 1));

	strcpy(gearDef.customWeaponGroup, "fixture");
	strcpy(gearDef.weaponSwitchFile[TCE_WP_TH1], "alternate");
	gearDef.startClips[TCE_WP_TH1] = 3;
	recordLoads = 1;
	CHECK(BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(loadCount == 1 && !strcmp(loadNames[0], "custom/fixture/weapons/alternate.specs"));
	CHECK(altWeaponDef[TCE_WP_TH1].parsed && altWeaponDef[TCE_WP_TH1].maxclip == 17);
	CHECK(altWeaponDef[TCE_WP_TH1].startingAmmo == 51);
	loadCount = 0;
	loadFixture = "weaponDef { weapClass CAR maxclip 17 startClips 2 }";
	CHECK(BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(altWeaponDef[TCE_WP_TH1].startingClip == 17 &&
	      altWeaponDef[TCE_WP_TH1].startingAmmo == 34);
	loadCount = 0;
	loadFixture = "weaponDef { weapClass CAR maxclip 17 startClips 0 }";
	CHECK(BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(altWeaponDef[TCE_WP_TH1].startingAmmo == 0);
	loadFixture = "weaponDef { weapClass CAR maxclip 17 }";
	loadCount = 0;
	failLoads = 1;
	CHECK(BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(loadCount == 2 && !strcmp(loadNames[1], "custom/default/weapons/alternate.specs"));
	CHECK(altWeaponDef[TCE_WP_TH1].startingAmmo == 51);
	loadCount = 0;
	loadFixture = "weaponDef { weapClass CAR maxclip 17 startClips 2 }";
	CHECK(BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(loadCount == 2 && altWeaponDef[TCE_WP_TH1].startingAmmo == 34);
	loadCount = 0;
	failLoads = 0;
	loadFixture = "weaponDef { weapClass CAR maxclip 17 startClips - 1 }";
	CHECK(!BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(!altWeaponDef[TCE_WP_TH1].parsed);
	loadFixture = "weaponDef { weapClass CAR maxclip 17 }";
	loadCount = 0;
	failLoads = 2;
	CHECK(!BG_LoadAlternateWeaponDef(TCE_WP_TH1));
	CHECK(loadCount == 2 && !altWeaponDef[TCE_WP_TH1].parsed);
	strcpy(gearDef.weaponSwitchID[TCE_WP_TH1], "TH2");
	loadCount = 0;
	CHECK(!BG_LoadAlternateWeaponDef(TCE_WP_TH1) && loadCount == 0);
	recordLoads = failLoads = 0;
	memset(&gearDef, 0, sizeof(gearDef));

	input = "gear_manager { gm_weapon { weaponID TH1 startClips 5 "
	        "weaponswitchfile alternate WeaponSwitchID TH2 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gear));
	CHECK(gear.startClips[TCE_WP_TH1] == 5);
	CHECK(!strcmp(gear.weaponSwitchFile[TCE_WP_TH1], "alternate"));
	CHECK(!strcmp(gear.weaponSwitchID[TCE_WP_TH1], "TH2"));
	CHECK(parseWeapon(weapon, "weaponDef { weapClass CAR caliberClass 556x45 maxclip 20 }",
	                  gear.startClips[TCE_WP_TH1]));
	CHECK(weapon->startingClip == 20 && weapon->startingAmmo == 100 && weapon->maxammo == 100);
	ent.client = &client;
	client.ps.ammo[TCE_WP_TH1] = 60;
	CHECK(BG_MaxAmmoForWeapon(TCE_WP_TH1, client.sess.skill) == 100);
	CHECK(Add_Ammo(&ent, TCE_WP_TH1, 25, qfalse));
	CHECK(client.ps.ammo[TCE_WP_TH1] == 85);
	CHECK(Add_Ammo(&ent, TCE_WP_TH1, INT_MAX, qfalse));
	CHECK(client.ps.ammo[TCE_WP_TH1] == 100);
	{
		int alias = TCE_WP_SH4;
		int pool = BG_FindAmmoForWeapon(alias);
		CHECK(pool != alias);
		CHECK(parseWeapon(&weaponDef[alias], "weaponDef { weapClass P maxclip 20 }", 5));
		weaponDef[pool].maxammo = 10;
		client.ps.ammo[pool] = 90;
		CHECK(Add_Ammo(&ent, alias, 100, qfalse));
		CHECK(client.ps.ammo[pool] == 100);
	}
	CHECK(!Add_Ammo(&ent, TCE_WP_TH1, 1, qfalse));
	CHECK(client.ps.ammo[TCE_WP_TH1] == 100);
	{
		gentity_t dropped = { 0 };
		gitem_t item = { 0 };
		memset(&client, 0, sizeof(client));
		item.giTag = TCE_WP_TH1;
		dropped.item = &item;
		dropped.count = 9999;
		dropped.count2 = 200;
		g_gametype.integer = 7;
		level.time = 2000;
		CHECK(Pickup_Weapon(&dropped, &ent) == -1);
		CHECK(client.ps.ammo[TCE_WP_TH1] == 100);
		CHECK(client.ps.ammoclip[TCE_WP_TH1] == 20);
		client.ps.ammo[TCE_WP_TH1] = 50;
		CHECK(Pickup_Weapon(&dropped, &ent) == -1);
		CHECK(client.ps.ammo[TCE_WP_TH1] == 100);
	}

	input = "gear_manager { gm_weapon { weaponID TH1 startClips 4 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gear));
	CHECK(!gear.weaponSwitchFile[TCE_WP_TH1][0] && !gear.weaponSwitchID[TCE_WP_TH1][0]);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass SMG maxclip 100 }",
	                  gear.startClips[TCE_WP_TH1]));
	CHECK(weapon->startingClip == 100 && weapon->startingAmmo == 240 && weapon->maxammo == 240);
	CHECK(parseWeapon(weapon, "weaponDef { weapClass SG maxclip 200 singleReload 1 }", 2147483647));
	CHECK(weapon->startingClip == 200 && weapon->startingAmmo == 240 && weapon->maxammo == 240);
	input = "gear_manager { gm_weapon { weaponID TH1 startClips - 1 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gear));
	CHECK(gear.startClips[TCE_WP_TH1] == 0);

	input = "gear_manager { gm_weapon { weaponID TH1 weaponFile rifle team both "
	        "requiredSkill 1 2 3 ReQuIrEdSkIlLsPeCoPs 4 0 6 "
	        "requiredSkillTerror 7 8 9 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gearDef));
	CHECK(gearDef.hasRequiredSkillSpecops[TCE_WP_TH1]);
	CHECK(gearDef.hasRequiredSkillTerror[TCE_WP_TH1]);
	for (i = 0; i < 3; ++i)
	{
		CHECK(BG_TCERequiredSkill(TCE_WP_TH1, i, TEAM_ALLIES) == (i == 1 ? 0 : 4 + i));
		CHECK(BG_TCERequiredSkill(TCE_WP_TH1, i, TEAM_AXIS) == 7 + i);
		CHECK(BG_TCERequiredSkill(TCE_WP_TH1, i, TEAM_SPECTATOR) == 1 + i);
	}
	CHECK(!BG_WeaponIsAvailable(TCE_WP_TH1, BG_TCERequiredSkill(TCE_WP_TH1, 1, TEAM_ALLIES),
	                            gearDef.team[TCE_WP_TH1], 100, TEAM_ALLIES));
	CHECK(BG_WeaponIsAvailable(TCE_WP_TH1, BG_TCERequiredSkill(TCE_WP_TH1, 1, TEAM_AXIS),
	                           gearDef.team[TCE_WP_TH1], 8, TEAM_AXIS));
	CHECK(!BG_WeaponIsAvailable(TCE_WP_TH1, BG_TCERequiredSkill(TCE_WP_TH1, 1, TEAM_AXIS),
	                            gearDef.team[TCE_WP_TH1], 7, TEAM_AXIS));
	input = "gear_manager { gm_weapon { weaponID TH1 requiredSkill 1 2 3 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gearDef));
	CHECK(!gearDef.hasRequiredSkillSpecops[TCE_WP_TH1]);
	CHECK(!gearDef.hasRequiredSkillTerror[TCE_WP_TH1]);
	CHECK(BG_TCERequiredSkill(TCE_WP_TH1, 2, TEAM_ALLIES) == 3);
	CHECK(BG_TCERequiredSkill(TCE_WP_TH1, 1, TEAM_AXIS) == 2);
	input = "gear_manager { gm_weapon { weaponID TH1 requiredSkill 1 2 3 requiredSkillTerror 7 8 9 } }";
	CHECK(BG_ParseGearDef("fixture.gear", "fallback", &gearDef));
	CHECK(BG_TCERequiredSkill(TCE_WP_TH1, 2, TEAM_ALLIES) == 3);
	CHECK(BG_TCERequiredSkill(TCE_WP_TH1, 1, TEAM_AXIS) == 8);
	input = "gear_manager { gm_weapon { weaponID TH1 requiredSkillSpecops 1 2";
	CHECK(!BG_ParseGearDef("fixture.gear", "fallback", &gearDef));
	CHECK(!gearDef.hasRequiredSkillSpecops[TCE_WP_TH1]);
	puts("ammo capacity contract passed");
	return 0;
}
