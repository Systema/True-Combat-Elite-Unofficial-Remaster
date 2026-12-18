#include "../cgame/tce_weapon_file.c"
#include "../cgame/cg_event.c"
#define TCE_CG_RW_ParseError TCE_CG_RW_ParseErrorMedia
#include "../cgame/tce_weapon_media.c"
#undef TCE_CG_RW_ParseError
#include <ctype.h>
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "weapon sound client test failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static const char *input;
static int registrations, warnings, errors, calls, played, channel, volume, positional;
static float lastRange;

int trap_PC_ReadToken(int handle, pc_token_t *token)
{
	size_t n = 0;
	(void)handle;
	while (isspace((unsigned char)*input)) ++input;
	if (!*input) return 0;
	memset(token, 0, sizeof(*token));
	if (*input == '{' || *input == '}') token->string[n++] = *input++;
	else while (*input && !isspace((unsigned char)*input) && *input != '{' && *input != '}' &&
	            n < sizeof(token->string) - 1) token->string[n++] = *input++;
	if (isdigit((unsigned char)token->string[0]))
	{
		token->type = TT_NUMBER;
		token->floatvalue = (float)atof(token->string);
		token->intvalue = atoi(token->string);
	}
	return 1;
}

qboolean PC_String_ParseNoAlloc(int handle, char *out, size_t size)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token) || token.string[0] == '}') return qfalse;
	Q_strncpyz(out, token.string, size);
	return qtrue;
}

qboolean PC_Float_Parse(int handle, float *value)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token) || token.type != TT_NUMBER) return qfalse;
	*value = token.floatvalue;
	return qtrue;
}

qboolean PC_Int_Parse(int handle, int *value)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token) || token.type != TT_NUMBER) return qfalse;
	*value = token.intvalue;
	return qtrue;
}

qboolean PC_Vec_Parse(int handle, vec3_t *value)
{
	return PC_Float_Parse(handle, &(*value)[0]) &&
	       PC_Float_Parse(handle, &(*value)[1]) &&
	       PC_Float_Parse(handle, &(*value)[2]);
}

sfxHandle_t trap_S_RegisterSound(const char *name, qboolean compressed)
{
	(void)name; (void)compressed;
	return ++registrations;
}

qhandle_t trap_R_RegisterModel(const char *name)
{
	if (!strcmp(name, "alternate_model")) return 21;
	if (!strcmp(name, "alternate_part")) return 22;
	if (!strcmp(name, "alternate_flash")) return 23;
	return 0;
}

qhandle_t trap_R_RegisterSkin(const char *name)
{
	if (!strcmp(name, "alternate_skin")) return 31;
	if (!strcmp(name, "alternate_part_skin")) return 32;
	return 0;
}

void QDECL CG_Printf(const char *format, ...)
{
	(void)format;
	++warnings;
}

int TCE_CG_RW_ParseError(int handle, const char *format, ...)
{
	(void)handle; (void)format;
	++errors;
	return 0;
}

void TCE_CG_RegisterWeapon(int weapon, int force) { (void)weapon; (void)force; }
bg_playerclass_t *CG_PlayerClassForClientinfo(clientInfo_t *ci, centity_t *cent)
{
	(void)ci; (void)cent; return NULL;
}
bg_character_t *CG_CharacterForClientinfo(clientInfo_t *ci, centity_t *cent)
{
	(void)ci; (void)cent; return NULL;
}
int CG_SoundVolume(vec3_t origin, float amount, float range, int linear)
{
	(void)origin; (void)linear;
	lastRange = range;
	return (int)amount;
}
void trap_S_StartSoundVControl(vec3_t origin, int entity, int chan, sfxHandle_t sound, int gain)
{
	(void)entity;
	++calls; played = sound; channel = chan; volume = gain; positional = origin != NULL;
}

int main(void)
{
	tce_weaponInfo_t media = { 0 };
	static centity_t cent;
	static snapshot_t snap;
	int *sound;
	int i;
	const char *keys[] = { "TriggerPressSound", "TriggerDepressSound", "EquipSound", "UnEquipSound", "DropSound", "weaponswitchsound" };
	char fixture[256];

	input = "{ triggerpresssound p1 TriggerPressSound p2 TriggerPressSound p3 "
	        "TriggerPressSound p4 TriggerPressSound overflow TriggerDepressSound r "
	        "EquipSound e UnEquipSound u DropSound d }";
	CHECK(TCE_CG_RW_ParseClient(1, &media));
	CHECK(registrations == 8 && warnings == 1);
	CHECK(media.triggerPressSound[0] == 1 && media.triggerPressSound[3] == 4);
	CHECK(media.triggerDepressSound[0] == 5 && media.equipSound[0] == 6);
	CHECK(media.unEquipSound[0] == 7 && media.dropSound[0] == 8);
	for (i = 0; i < 6; ++i)
	{
		tce_weaponInfo_t variants = { 0 };
		int *arrays[] = { variants.triggerPressSound, variants.triggerDepressSound,
		                  variants.equipSound, variants.unEquipSound, variants.dropSound,
		                  variants.weaponSwitchSound };
		int before = registrations, previousWarnings = warnings;
		snprintf(fixture, sizeof(fixture), "{ %s a %s b %s c %s d %s e }",
		         keys[i], keys[i], keys[i], keys[i], keys[i]);
		input = fixture;
		CHECK(TCE_CG_RW_ParseClient(1, &variants));
		CHECK(registrations == before + 4 && warnings == previousWarnings + 1);
		CHECK(arrays[i][0] == before + 1 && arrays[i][3] == before + 4);
	}
	input = "{ DropSound";
	CHECK(!TCE_CG_RW_ParseClient(1, &media) && errors == 1);
	input = "{ gunViewOffsetDuck 1 2 3 standDuckCollisionPose 4 5 6 7 8 9 1 }";
	CHECK(TCE_CG_RW_ParseClient(1, &tce_cg_altWeapons[TCE_WP_TH1]));
	CHECK(tce_cg_hasAltGunViewOffsetDuck[TCE_WP_TH1]);
	CHECK(tce_cg_altGunViewOffsetDuck[TCE_WP_TH1][1] == 2);
	CHECK(tce_cg_altStandDuckCollisionPose[TCE_WP_TH1].hasCollisionScale);
	CHECK(tce_cg_altStandDuckCollisionPose[TCE_WP_TH1].rotationCollisionOffset[0] == 4);
	CHECK(!tce_cg_standDuckCollisionPose[TCE_WP_TH1].hasCollisionScale);
	input = "{ gunViewOffset 9 8 7 }";
	CHECK(TCE_CG_RW_ParseClient(1, &tce_cg_altWeapons[TCE_WP_TH1]));
	CHECK(!tce_cg_hasAltGunViewOffsetDuck[TCE_WP_TH1]);
	CHECK(tce_cg_altGunViewOffsetDuck[TCE_WP_TH1][0] == 9);
	CHECK(!tce_cg_altStandDuckCollisionPose[TCE_WP_TH1].hasCollisionScale);
	input = "{ deployMenuShortName AltShort deployMenuName AltFull }";
	CHECK(TCE_CG_RW_ParseClient(1, &tce_cg_altWeapons[TCE_WP_TH1]));
	CHECK(!strcmp(tce_cg_altWeapons[TCE_WP_TH1].deployMenuShortName, "AltShort"));
	CHECK(!strcmp(tce_cg_altWeapons[TCE_WP_TH1].deployMenuName, "AltFull"));
	input = "{ thirdPerson { model alternate_model axisSkin alternate_skin "
	        "flashModel alternate_flash weaponLink { part 0 { tag tag_barrel "
	        "model alternate_part axisSkin alternate_part_skin } } } }";
	CHECK(TCE_CG_RW_ParseClient(1, &tce_cg_altWeapons[TCE_WP_TH1]));
	CHECK(tce_cg_altWeapons[TCE_WP_TH1].weaponModel[W_TP_MODEL].model == 21);
	CHECK(tce_cg_altWeapons[TCE_WP_TH1].weaponModel[W_TP_MODEL].skin[TEAM_AXIS] == 31);
	CHECK(tce_cg_altWeapons[TCE_WP_TH1].flashModel[W_TP_MODEL] == 23);
	CHECK(tce_cg_altWeapons[TCE_WP_TH1].partModels[W_TP_MODEL][0].model == 22);
	CHECK(tce_cg_altWeapons[TCE_WP_TH1].partModels[W_TP_MODEL][0].skin[TEAM_AXIS] == 32);
	CHECK(!strcmp(tce_cg_altWeapons[TCE_WP_TH1].partModels[W_TP_MODEL][0].tagName, "tag_barrel"));

	cg.snap = &snap;
	cgs.media.selectSound = 99;
	tce_cg_weapons[TCE_WP_TH1] = media;
	cent.currentState.number = 1;
	cent.currentState.weapon = TCE_WP_SH1;
	cent.currentState.eventParm = TCE_WP_TH1;
	cent.currentState.event = EV_TCE_TRIGGER_PRESS;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 1 && played >= 1 && played <= 4 && channel == CHAN_AUTO);
	CHECK(volume == 127 && lastRange == 350.f && !positional);
	cent.currentState.event = EV_TCE_TRIGGER_DEPRESS;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 2 && played == 5 && lastRange == 350.f);
	cent.currentState.event = EV_CHANGE_WEAPON;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 3 && played == 7 && lastRange == 1200.f);
	sound = tce_cg_weapons[TCE_WP_TH1].unEquipSound;
	sound[0] = 0;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 4 && played == 99);
	cent.currentState.event = EV_TCE_WEAPON_EQUIP;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 5 && played == 6);
	tce_cg_weapons[TCE_WP_TH1].equipSound[0] = 0;
	tce_cg_weapons[TCE_WP_TH1].equipSound[3] = 42;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 6 && played == 42);
	cent.currentState.event = EV_TCE_WEAPON_DROP;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 7 && played == 8 && positional && channel == CHAN_AUTO);
	cent.currentState.eventParm = TCE_WEAPON_CAPACITY;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 7);
	cg.tcePortalScopeRendering = qtrue;
	cent.currentState.eventParm = TCE_WP_TH1;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 7);
	cg.tcePortalScopeRendering = qfalse;
	cent.currentState.event = EV_TCE_WEAPON_SWITCH;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 7);
	tce_cg_weapons[TCE_WP_TH1].weaponSwitchSound[1] = 43;
	tce_cg_weapons[TCE_WP_TH1].weaponSwitchSound[3] = 44;
	for (i = 0; i < 32; ++i)
	{
		CG_EntityEvent(&cent, cent.lerpOrigin);
		CHECK(calls == 8 + i && (played == 43 || played == 44));
		CHECK(!positional && channel == CHAN_AUTO && volume == 127);
	}
	cent.currentState.eventParm = TCE_WEAPON_CAPACITY;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 39);
	cg.tcePortalScopeRendering = qtrue;
	cent.currentState.eventParm = TCE_WP_TH1;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == 39);
	cg.tceWeaponTransitionValid = qtrue;
	cg.tceWeaponTransitionWeapon = TCE_WP_TH1;
	cg.predictedPlayerState.weapon = TCE_WP_TH1;
	weaponDef[TCE_WP_TH1].weaponSwitchTransition = 1000;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(!cg.weaponSwitchTransActive);
	cg.predictedPlayerEntity.currentState.event = EV_TCE_WEAPON_SWITCH;
	cg.predictedPlayerEntity.currentState.eventParm = TCE_WP_TH1;
	CG_EntityEvent(&cg.predictedPlayerEntity, cg.predictedPlayerEntity.lerpOrigin);
	CHECK(cg.weaponSwitchTransActive);
	cg.weaponSwitchTransActive = qfalse;
	snap.ps.pm_flags = PMF_FOLLOW;
	CG_EntityEvent(&cg.predictedPlayerEntity, cg.predictedPlayerEntity.lerpOrigin);
	CHECK(!cg.weaponSwitchTransActive);
	snap.ps.pm_flags = 0;
	cg.tcePortalScopeRendering = qfalse;
	cg.time = 1234;
	for (i = TCE_SLAM_MAT_DEFAULT; i <= TCE_SLAM_MAT_GLASS; ++i)
		cgs.media.tceWallSlamSounds[i] = 46 + i;
	cgs.media.tceCoverBumpSounds[0] = cgs.media.tceCoverBumpSounds[1] = 52;
	cent.currentState.event = EV_TCE_WALL_SLAM;
	for (i = TCE_SLAM_MAT_DEFAULT; i <= TCE_SLAM_MAT_GLASS; ++i)
	{
		cent.currentState.eventParm = i;
		CG_EntityEvent(&cent, cent.lerpOrigin);
		CHECK(played == 46 + i && lastRange == 2000.f && !cg.tceWallSlamTime);
	}
	for (i = 0; i < 2; ++i)
	{
		cgs.media.tceCoverBumpSounds[0] = cgs.media.tceCoverBumpSounds[1] = 52 + i;
		cent.currentState.eventParm = TCE_SLAM_WAIST;
		CG_EntityEvent(&cent, cent.lerpOrigin);
		CHECK(played == 52 + i && lastRange == 2000.f);
	}
	cgs.media.tceCoverBumpSounds[0] = cgs.media.tceCoverBumpSounds[1] = 52;
	cent.currentState.eventParm = TCE_SLAM_MAT_GLASS;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(played == 51 && lastRange == 2000.f && !cg.tceWallSlamTime);
	cg.predictedPlayerEntity.currentState.event = EV_TCE_WALL_SLAM;
	cg.predictedPlayerEntity.currentState.eventParm = TCE_SLAM_MAT_GLASS;
	CG_EntityEvent(&cg.predictedPlayerEntity, cg.predictedPlayerEntity.lerpOrigin);
	CHECK(cg.tceWallSlamTime == 1234 && !cg.tceWallSlamWaist);
	CHECK(cg.tceWallSlamCollisionLock && cg.pmext.tceWeaponWallAmount == 1.f);
	CHECK(cg.kickAVel[PITCH] == -320.f && cg.kickAVel[ROLL] == 160.f);
	cg.predictedPlayerEntity.currentState.eventParm = TCE_SLAM_MAT_WOOD | TCE_SLAM_WAIST;
	CG_EntityEvent(&cg.predictedPlayerEntity, cg.predictedPlayerEntity.lerpOrigin);
	CHECK(played == 52 && cg.tceWallSlamWaist && cg.kickAVel[PITCH] == 260.f);
	cgs.media.tceWallSlamSounds[TCE_SLAM_MAT_GLASS] = 0;
	i = calls;
	cent.currentState.eventParm = TCE_SLAM_MAT_GLASS;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i);
	cg.refdef_current = &cg.refdef;
	cgs.media.landSound[1] = 71;
	for (i = 0; i < 4; ++i)
		cgs.media.tceDiveLandSounds[i] = 72;
	cent.currentState.event = EV_TCE_DIVE_LAND;
	cent.currentState.eventParm = 1;
	i = calls;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i + 2 && played == 72 && volume == 127);
	cent.currentState.eventParm = 23;
	i = calls;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i + 1 && played == 72);
	cg.tcePortalScopeRendering = qtrue;
	i = calls;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i);
	cg.tcePortalScopeRendering = qfalse;
	tceFlash.deafness = 1.f;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i);
	tceFlash.deafness = 0.f;
	for (i = 0; i < 4; ++i)
		cgs.media.tceDiveLandSounds[i] = 0;
	i = calls;
	CG_EntityEvent(&cent, cent.lerpOrigin);
	CHECK(calls == i);
	cg.predictedPlayerEntity.currentState.event = EV_TCE_DIVE_LAND;
	cg.predictedPlayerEntity.currentState.eventParm = 23;
	cg.kickAVel[PITCH] = 0.f;
	CG_EntityEvent(&cg.predictedPlayerEntity, cg.predictedPlayerEntity.lerpOrigin);
	CHECK(cg.kickAVel[PITCH] == 260.f);
	puts("weapon sound client contract passed");
	return 0;
}
