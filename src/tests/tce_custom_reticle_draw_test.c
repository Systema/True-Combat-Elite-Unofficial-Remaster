#include "../cgame/cg_draw.c"
#include <stdio.h>

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "custom reticle draw failed at %d: %s\n", __LINE__, #condition); \
		return 1; \
	} \
} while (0)

typedef struct
{
	int kind;
	int shader;
	float x, y, width, height;
} drawCall_t;

cg_t cg;
cgs_t cgs;
vmCvar_t cg_portalScopes;
qboolean tce_uiCoordinates;
tce_weaponDef_t altWeaponDef[TCE_MAX_WEAPONS];
tce_gearDef_t gearDef;
tce_weaponInfo_t tce_cg_weapons[TCE_MAX_WEAPONS];
tce_weaponInfo_t tce_cg_altWeapons[TCE_MAX_WEAPONS];
qhandle_t tce_cg_customReticleShader[TCE_MAX_WEAPONS];
qhandle_t tce_cg_altCustomReticleShader[TCE_MAX_WEAPONS];

static drawCall_t calls[32];
static int callCount, marginMask;
static snapshot_t snapshot;
static tce_lightGrid_t lightGrid;
static tce_weaponDef_t testWeaponDefs[TCE_MAX_WEAPONS];

tce_weaponDef_t *BG_TCEWeaponDefs(void) { return testWeaponDefs; }

void CG_FillRect(float x, float y, float width, float height, const float *color)
{
	(void)color;
	calls[callCount++] = (drawCall_t){ 1, 0, x, y, width, height };
}

void CG_DrawPic(float x, float y, float width, float height, qhandle_t shader)
{
	calls[callCount++] = (drawCall_t){ 2, shader, x, y, width, height };
}

void CG_HudViewportMaskMargins(int tceCanvas) { marginMask = tceCanvas; }
int CG_WideScreenEnabled(void) { return 0; }
void trap_R_SetColor(const float *color) { (void)color; }
const tce_lightGrid_t *TCE_CG_MapLightGrid(void) { return &lightGrid; }
void TCE_CG_LightForParticleSimple(const tce_lightGrid_t *grid, const vec3_t point, vec3_t color)
{
	(void)grid;
	(void)point;
	VectorSet(color, 0.25f, 0.5f, 0.75f);
}

void AngleVectors(const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up)
{
	(void)angles;
	if (forward) VectorSet(forward, 1, 0, 0);
	if (right) VectorSet(right, 0, 1, 0);
	if (up) VectorSet(up, 0, 0, 1);
}

int BG_TCEWeaponAlternate(uint64_t mask, int weapon)
{
	return (unsigned)weapon < TCE_MAX_WEAPONS && (mask >> weapon & 1) &&
	       testWeaponDefs[weapon].hasWeaponSwitch && gearDef.weaponSwitchFile[weapon][0] &&
	       !gearDef.weaponSwitchID[weapon][0] && altWeaponDef[weapon].parsed;
}

static void resetCalls(void)
{
	callCount = 0;
	marginMask = -1;
}

int main(void)
{
	const int weapon = 7;

	cg.snap = &snapshot;
	cg.predictedPlayerState.weapon = weapon;
	cg.predictedPlayerState.viewangles[0] = 0;
	cg.predictedPlayerState.viewangles[1] = 0;
	cg.predictedPlayerState.viewangles[2] = 0;
	cg.refdef.fov_x = 90;
	snapshot.ps.weapon = weapon;
	testWeaponDefs[weapon].scopeReticleType = 1;
	tce_cg_customReticleShader[weapon] = 101;
	tce_cg_altCustomReticleShader[weapon] = 202;
	tce_cg_weapons[weapon].portalScopeWidth = 180;
	tce_cg_altWeapons[weapon].portalScopeWidth = 200;
	cgs.media.reticleShaderSimple = 31;
	cgs.media.tceM76ReticleShader = 32;
	cgs.media.tcePortalScopeShader = 33;

	cg_portalScopes.integer = 0;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(marginMask == qtrue);
	CHECK(callCount == 3);
	CHECK(calls[0].kind == 1 && calls[0].x == 0 && calls[0].width == 186);
	CHECK(calls[1].kind == 1 && calls[1].x == 666 && calls[1].width == 186);
	CHECK(calls[2].kind == 2 && calls[2].shader == 101 &&
	      calls[2].x == 186 && calls[2].y == 0 &&
	      calls[2].width == 480 && calls[2].height == 480);

	testWeaponDefs[weapon].hasWeaponSwitch = 1;
	altWeaponDef[weapon].parsed = 1;
	strcpy(gearDef.weaponSwitchFile[weapon], "alternate");
	cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(callCount == 3 && calls[2].shader == 202);

	snapshot.ps.pm_flags = PMF_FOLLOW;
	cg.tceSwitchPredictedMask = 0;
	cg.tceSwitchSnapshotMask = (uint64_t)1 << weapon;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(callCount == 3 && calls[2].shader == 202);
	snapshot.ps.pm_flags = 0;
	cg.tceSwitchSnapshotMask = 0;
	cg.tceSwitchPredictedMask = (uint64_t)1 << weapon;

	cg_portalScopes.integer = 1;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(callCount == 2);
	CHECK(calls[0].kind == 2 && calls[0].shader == 202);
	CHECK(calls[0].x == 326 && calls[0].y == 140 &&
	      calls[0].width == 200 && calls[0].height == 200);
	CHECK(calls[1].kind == 2 && calls[1].shader == 33);

	tce_cg_altWeapons[weapon].portalScopeWidth = 0;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(calls[0].x == 301 && calls[0].y == 115 &&
	      calls[0].width == 250 && calls[0].height == 250);

	tce_cg_altCustomReticleShader[weapon] = 0;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(callCount > 2 && calls[0].kind == 1);
	CHECK(calls[callCount - 1].kind == 2 && calls[callCount - 1].shader == 33);

	cg_portalScopes.integer = 0;
	cg.tceSwitchPredictedMask = 0;
	tce_cg_customReticleShader[weapon] = 0;
	testWeaponDefs[weapon].scopeReticleType = 0;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(marginMask == 0);
	CHECK(callCount > 0 && calls[callCount - 1].shader == 31);

	testWeaponDefs[weapon].scopeReticleType = 1;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(marginMask == 0);
	CHECK(callCount > 10 && calls[callCount - 1].shader == 31);

	testWeaponDefs[weapon].scopeReticleType = 2;
	resetCalls();
	CG_DrawWeapReticle();
	CHECK(marginMask == qtrue);
	CHECK(callCount >= 4 && calls[callCount - 1].shader == 31);
	CHECK(calls[0].kind == 2 && calls[0].shader == 32);
	puts("custom reticle drawing and legacy fallback passed");
	return 0;
}
