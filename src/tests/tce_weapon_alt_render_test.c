#include "../cgame/cg_weapons.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "alternate rendering failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static refEntity_t drawn[4];
static int drawnCount;
static int attachmentParent;
static char attachmentTag[MAX_QPATH];
static float wallTraceFraction = 1.f;

void CG_Trace(trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t maxs,
              const vec3_t end, int skip, int mask)
{
	(void)start; (void)mins; (void)maxs; (void)skip; (void)mask;
	memset(result, 0, sizeof(*result));
	result->fraction = wallTraceFraction;
	result->entityNum = ENTITYNUM_WORLD;
	result->plane.normal[0] = -1.f;
	VectorCopy(end, result->endpos);
}

void TCE_CG_RegisterWeapon(int weapon, int force) { (void)weapon; (void)force; }

void CG_PositionEntityOnTag(refEntity_t *entity, const refEntity_t *parent,
                            const char *tagName, int startIndex, vec3_t *offset)
{
	(void)startIndex; (void)offset;
	if (!strcmp(tagName, "tag_scope"))
	{
		attachmentParent = parent->hModel;
		Q_strncpyz(attachmentTag, tagName, sizeof(attachmentTag));
	}
	VectorCopy(parent->origin, entity->origin);
	memcpy(entity->axis, parent->axis, sizeof(entity->axis));
}

void CG_PositionRotatedEntityOnTag(refEntity_t *entity, const refEntity_t *parent,
                                   const char *tagName)
{
	CG_PositionEntityOnTag(entity, parent, tagName, 0, NULL);
}

void CG_AddWeaponWithPowerups(refEntity_t *entity, int powerups,
                              playerState_t *ps, centity_t *cent)
{
	(void)powerups; (void)ps; (void)cent;
	if (drawnCount < 4)
		drawn[drawnCount++] = *entity;
}

int main(void)
{
	static snapshot_t snap;
	static centity_t cent;
	refEntity_t parent = { 0 };
	tce_weaponInfo_t primary = { 0 }, alternate = { 0 };
	int weapon = TCE_WP_TH1;
	cg.snap = &snap;
	cg.time = 10000;
	cgs.clientinfo[1].team = TEAM_AXIS;
	cent.currentState.clientNum = 1;
	cent.currentState.number = 1;
	cent.currentState.weapon = weapon;
	AxisClear(parent.axis);
	primary.weaponModel[W_TP_MODEL].model = 10;
	primary.animations[0].firstFrame = 11;
	alternate.weaponModel[W_TP_MODEL].model = 20;
	alternate.animations[0].firstFrame = 22;
	alternate.handsModel = 23;
	alternate.gunViewAngles[0] = 9;
	alternate.weaponModel[W_TP_MODEL].skin[TEAM_AXIS] = 21;
	alternate.weaponModel[W_FP_MODEL].skin[TEAM_AXIS] = 22;
	alternate.partModels[W_TP_MODEL][0].model = 30;
	alternate.partModels[W_TP_MODEL][0].skin[TEAM_AXIS] = 31;
	strcpy(alternate.partModels[W_TP_MODEL][0].tagName, "tag_scope");
	strcpy(primary.deployMenuShortName, "base");
	strcpy(alternate.deployMenuShortName, "alternate");
	tce_cg_weapons[weapon] = primary;
	tce_cg_altWeapons[weapon] = alternate;
	tce_cg_altWeapons[weapon].registered = 1;
	CG_RegisterWeapon(weapon, qtrue);
	BG_TCEWeaponDefsRaw()[weapon].hasWeaponSwitch = 1;
	strcpy(gearDef.weaponSwitchFile[weapon], "alternate");
	altWeaponDef[weapon].parsed = 1;
	altWeaponDef[weapon].scoped = 4;
	cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
	tce_bgSwitchMask = &cg.tceSwitchPredictedMask;
	BG_TCEWeaponDefViewReset();
	CHECK(CG_TCEFirstPersonAlternate(weapon));
	CHECK(CG_TCEFirstPersonMedia(weapon) == &tce_cg_altWeapons[weapon]);
	CHECK(CG_TCEFirstPersonMedia(weapon)->gunViewAngles[0] == 9);
	CHECK(!strcmp(CG_TCEWeaponShortName(weapon), "alternate"));
	tce_cg_altWeapons[weapon].deployMenuShortName[0] = 0;
	CHECK(!strcmp(CG_TCEWeaponShortName(weapon), "base"));
	strcpy(tce_cg_altWeapons[weapon].deployMenuShortName, "alternate");
	cg.predictedPlayerEntity.currentState.weapon = weapon;
	cg.predictedPlayerEntity.currentState.clientNum = 1;
	CG_TCEPredictedWeaponForm(&cg.predictedPlayerEntity.currentState);
	CHECK(cg.predictedPlayerEntity.currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM);
	cg.snap->ps.pm_flags = PMF_FOLLOW;
	CHECK(!strcmp(CG_TCEWeaponShortName(weapon), "base"));
	cg_entities[1].currentValid = qtrue;
	cg_entities[1].currentState.weapon = weapon;
	cg_entities[1].currentState.effect1Time = TCE_ES_ALT_WEAPON_FORM;
	CG_TCEPredictedWeaponForm(&cg.predictedPlayerEntity.currentState);
	CHECK(cg.predictedPlayerEntity.currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM);
	cg_entities[1].currentState.effect1Time = 0;
	CG_TCEPredictedWeaponForm(&cg.predictedPlayerEntity.currentState);
	CHECK(!(cg.predictedPlayerEntity.currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM));
	cg.snap->ps.pm_flags = 0;
	CHECK(tce_cg_altWeaponProjection[weapon].handsModel == 23);
	CHECK(tce_cg_altWeaponProjection[weapon].weapAnimations[0].firstFrame == 22);
	CHECK(BG_TCEWeaponDefs()[weapon].scoped == 4);
	cg.tceSwitchPredictedMask = 0;
	CG_TCEPredictedWeaponForm(&cg.predictedPlayerEntity.currentState);
	CHECK(!(cg.predictedPlayerEntity.currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM));
	CHECK(!CG_TCEFirstPersonAlternate(weapon));
	CHECK(CG_TCEFirstPersonMedia(weapon) == &tce_cg_weapons[weapon]);
	tce_bgSwitchMask = NULL;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 1 && drawn[0].hModel == 10);
	drawnCount = 0;
	cent.currentState.effect1Time = TCE_ES_ALT_WEAPON_FORM;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 2 && drawn[0].hModel == 20 && drawn[0].customSkin == 21);
	CHECK(drawn[1].hModel == 30 && drawn[1].customSkin == 31);
	CHECK(attachmentParent == 20 && !strcmp(attachmentTag, "tag_scope"));
	cg.renderingThirdPerson = qtrue;
	drawnCount = 0;
	CG_AddPlayerWeapon(&parent, &cg.predictedPlayerState, &cent);
	CHECK(drawnCount == 2 && drawn[0].hModel == 20 && drawn[1].hModel == 30);
	cg.renderingThirdPerson = qfalse;
	gearDef.slot[weapon] = 1;
	tce_cg_altWeapons[weapon].partModels[W_TP_MODEL][0].modFlags = 1;
	drawnCount = 0;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 1 && drawn[0].hModel == 20);
	cent.currentState.effect3Time = 2;
	drawnCount = 0;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 2 && drawn[1].hModel == 30);
	tce_cg_altWeaponProjection[weapon].registered = qfalse;
	drawnCount = 0;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 1 && drawn[0].hModel == 10);
	{
		playerState_t *ps = &cg.predictedPlayerState;
		tce_cg_altWeaponProjection[weapon].registered = qtrue;
		tce_cg_weapons[weapon].gunViewOffset[0] = 0;
		tce_cg_weapons[weapon].gunViewAimOffset[0] = 0;
		tce_cg_altWeapons[weapon].gunViewOffset[0] = 10;
		tce_cg_altWeapons[weapon].gunViewAimOffset[0] = 20;
		BG_TCEWeaponDefsRaw()[weapon].weaponSwitchTransition = 1000;
		ps->weapon = weapon;
		ps->weaponstate = WEAPON_READY;
		ps->stats[STAT_HEALTH] = 100;
		cg.time = 20000;
		CG_TCEUpdateWeaponTransition();
		/* Prediction changes the form before delivering the queued event. */
		cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CHECK(cg.weaponSwitchTransActive);
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.weaponSwitchTransActive && cg.weaponSwitchTransDuration == 1000);
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 0 && cg.tceWeaponTransitionAimOffset[0] == 0);
		cg.time += 250;
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 1.5625f);
		CHECK(cg.tceWeaponTransitionAimOffset[0] == 3.125f);
		cg.tceSwitchPredictedMask = 0;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 1.5625f);
		cg.time += 500;
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == .78125f);
		CHECK(cg.tceWeaponTransitionAimOffset[0] == 1.5625f);
		cg.time += 500;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && cg.tceWeaponTransitionViewOffset[0] == 0);

		BG_TCEWeaponDefsRaw()[weapon].weaponSwitchTransition = 0;
		cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && cg.tceWeaponTransitionViewOffset[0] == 10);
		cg.tceSwitchPredictedMask = 0;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && cg.tceWeaponTransitionViewOffset[0] == 0);
		BG_TCEWeaponDefsRaw()[weapon].weaponSwitchTransition = 1000;
		cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && cg.tceWeaponTransitionViewOffset[0] == 10);
		cg.tceSwitchPredictedMask = 0;
		CG_TCEUpdateWeaponTransition();

		strcpy(gearDef.weaponSwitchID[weapon], "TH2");
		tce_cg_weapons[TCE_WP_TH2].gunViewOffset[0] = 40;
		BG_TCEWeaponDefsRaw()[TCE_WP_TH2].weaponSwitchTransition = 200;
		ps->weaponstate = WEAPON_DROPPING;
		ps->nextWeapon = TCE_WP_TH2;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionPendingSource == weapon && cg.weaponSwitchTransActive);
		ps->weapon = TCE_WP_TH2;
		ps->weaponstate = WEAPON_RAISING;
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.weaponSwitchTransActive && cg.weaponSwitchTransDuration == 200);
		cg.time += 100;
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 20);
		ps->weaponstate = WEAPON_DROPPING;
		ps->nextWeapon = TCE_WP_SH1;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive);
		ps->weapon = TCE_WP_SH1;
		ps->weaponstate = WEAPON_READY;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive);

		ps->weapon = weapon;
		CG_TCEUpdateWeaponTransition();
		gearDef.weaponSwitchID[weapon][0] = 0;
		altWeaponDef[weapon].weaponSwitchTransition = 400;
		cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CHECK(cg.weaponSwitchTransActive && cg.weaponSwitchTransDuration == 400);
		CG_TCEUpdateWeaponTransition();
		ps->stats[STAT_HEALTH] = 0;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && !cg.tceWeaponTransitionValid);

		ps->stats[STAT_HEALTH] = 100;
		cg.tceSwitchPredictedMask = 0;
		CG_TCEUpdateWeaponTransition();
		ps->weapon = TCE_WP_TH2;
		CG_TCEWeaponSwitchTransitionEvent(weapon);
		CHECK(cg.weaponSwitchTransActive && cg.weaponSwitchTransDuration == 200);
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 0);
		cg.time += 100;
		CG_TCEUpdateWeaponTransition();
		CHECK(cg.tceWeaponTransitionViewOffset[0] == 20);
		cg.snap->ps.pm_flags = PMF_FOLLOW;
		CG_TCEUpdateWeaponTransition();
		CHECK(!cg.weaponSwitchTransActive && !cg.tceWeaponTransitionValid);
	}
	{
		vec3_t origin = { 0, 0, 0 }, angles = { 0, 0, 0 };
		cgs.tceWeaponWallAvoidance = qtrue;
		cg.predictedPlayerState.weapon = weapon;
		cg.predictedPlayerState.weaponstate = WEAPON_RELOADING;
		cg.predictedPlayerState.eFlags = 0;
		cg.predictedPlayerState.pm_flags = 0;
		cg.tceWallSlamCollisionLock = qtrue;
		cg.pmext.tceWeaponWallAmount = .1f;
		tce_cg_crouchDuckCollisionPose[weapon].hasRotationCollisionOffset = qtrue;
		tce_cg_crouchDuckCollisionPose[weapon].rotationCollisionOffset[0] = 20.f;
		tce_cg_crouchDuckCollisionPose[weapon].hasCollisionScale = qtrue;
		tce_cg_crouchDuckCollisionPose[weapon].collisionScale = .5f;
		tce_cg_weapons[weapon].hasCrouchCollisionReloadOffset = qtrue;
		cg.tceWeaponReloadCollisionStateKnown = qtrue;
		cg.tceWeaponReloadCollisionBlend = .8f;
		cg.tceWeaponReloadCollisionLastTime = cg.time;
		wallTraceFraction = .1f;
		CG_WeaponWallAvoidance(origin, angles, weapon);
		CHECK(cg.tceWallSlamCollisionLock && cg.pmext.tceWeaponWallAmount == 1.f);
		CHECK(origin[0] == 20.f && CG_TCEWeaponWallViewScale(weapon) == .5f);
		wallTraceFraction = .9f;
		CG_WeaponWallAvoidance(origin, angles, weapon);
		CHECK(!cg.tceWallSlamCollisionLock);
	}
	puts("alternate third-person weapon rendering passed");
	return 0;
}
