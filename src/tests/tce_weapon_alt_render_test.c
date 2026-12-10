#include "../cgame/cg_weapons.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "alternate rendering failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static refEntity_t drawn[4];
static int drawnCount;
static int attachmentParent;
static char attachmentTag[MAX_QPATH];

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
	alternate.weaponModel[W_TP_MODEL].model = 20;
	alternate.weaponModel[W_TP_MODEL].skin[TEAM_AXIS] = 21;
	alternate.weaponModel[W_FP_MODEL].skin[TEAM_AXIS] = 22;
	alternate.partModels[W_TP_MODEL][0].model = 30;
	alternate.partModels[W_TP_MODEL][0].skin[TEAM_AXIS] = 31;
	strcpy(alternate.partModels[W_TP_MODEL][0].tagName, "tag_scope");
	tce_cg_weapons[weapon] = primary;
	tce_cg_altWeapons[weapon] = alternate;
	tce_cg_altWeapons[weapon].registered = 1;
	CG_RegisterWeapon(weapon, qtrue);
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 1 && drawn[0].hModel == 10);
	drawnCount = 0;
	cent.currentState.effect1Time = TCE_ES_ALT_WEAPON_FORM;
	CG_AddPlayerWeapon(&parent, NULL, &cent);
	CHECK(drawnCount == 2 && drawn[0].hModel == 20 && drawn[0].customSkin == 21);
	CHECK(drawn[1].hModel == 30 && drawn[1].customSkin == 31);
	CHECK(attachmentParent == 20 && !strcmp(attachmentTag, "tag_scope"));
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
	puts("alternate third-person weapon rendering passed");
	return 0;
}
