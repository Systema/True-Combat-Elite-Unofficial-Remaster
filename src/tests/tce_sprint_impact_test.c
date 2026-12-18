#include "../game/bg_pmove.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "sprint impact failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int traceMode, traceCount, traceFlags, traceEntity;
static int lastAnim, animCalls;
static float chestFraction, waistFraction, traceNormalX, traceNormalY, traceNormalZ;

int BG_AnimScriptEvent(playerState_t *ps, animModelInfo_t *model, scriptAnimEventTypes_t event,
                       qboolean isContinue, qboolean force)
{
	(void)ps; (void)model; (void)isContinue; (void)force;
	lastAnim = event;
	++animCalls;
	return 0;
}

void BG_UpdateConditionValue(int client, int condition, int value, qboolean convert)
{
	(void)client; (void)condition; (void)value; (void)convert;
}

void BG_AnimUpdatePlayerStateConditions(pmove_t *move) { (void)move; }
int BG_AnimScriptAnimation(playerState_t *ps, animModelInfo_t *model,
                           scriptAnimMoveTypes_t type, qboolean isContinue)
{
	(void)ps; (void)model; (void)type; (void)isContinue;
	return 0;
}
void trap_SnapVector(float *velocity) { (void)velocity; }
static int TestContents(const vec3_t point, int pass) { (void)point; (void)pass; return 0; }

static void TestTrace(trace_t *result, const vec3_t start, const vec3_t mins,
                      const vec3_t maxs, const vec3_t end, int pass, int mask)
{
	(void)mins; (void)maxs; (void)pass;
	memset(result, 0, sizeof(*result));
	VectorCopy(end, result->endpos);
	result->entityNum = traceEntity;
	if (traceMode == 0)
	{
		result->fraction = traceCount++ == 1 ? 1.f : .5f;
		result->plane.normal[2] = 1.f;
	}
	else if (traceMode == 1)
	{
		if (mask & (CONTENTS_TRIGGER | CONTENTS_BODY))
			result->entityNum = 0;
		result->fraction = start[2] > 30.f ? chestFraction : waistFraction;
		result->plane.normal[0] = traceNormalX;
		result->plane.normal[1] = traceNormalY;
		result->plane.normal[2] = traceNormalZ;
		result->surfaceFlags = traceFlags;
		++traceCount;
	}
	else if (traceMode == 2 || mins != NULL)
	{
		result->fraction = 1.f;
		if ((start[2] > 20.f && end[2] < start[2] - 40.f) ||
		    (start[2] <= 0.f && end[2] < start[2] && end[2] > start[2] - 1.f))
		{
			result->fraction = .5f;
			result->plane.normal[2] = 1.f;
			result->surfaceFlags = traceFlags;
		}
	}
	else
	{
		result->fraction = start[2] > 30.f ? chestFraction : waistFraction;
		result->plane.normal[0] = traceNormalX;
		result->plane.normal[1] = traceNormalY;
		result->plane.normal[2] = traceNormalZ;
		result->surfaceFlags = traceFlags;
	}
}

int main(void)
{
	static playerState_t ps;
	static pmove_t move;
	static pmoveExt_t ext;
	static bg_character_t initialCharacter;
	static animModelInfo_t initialModel;
	int event;
	pm = &move;
	move.ps = &ps;
	move.pmext = &ext;
	move.character = &initialCharacter;
	initialCharacter.animModelInfo = &initialModel;
	move.trace = TestTrace;
	move.tracemask = MASK_PLAYERSOLID | CONTENTS_TRIGGER;
	ps.weapon = TCE_WP_TH1;
	ps.stats[STAT_HEALTH] = 100;
	ps.groundEntityNum = ENTITYNUM_WORLD;
	ps.mins[2] = -24.f;
	ps.maxs[2] = 48.f;
	ps.standViewHeight = 40;
	ps.crouchMaxZ = 24.f;
	ps.velocity[0] = 230.f;
	move.xyspeed = 230.f;
	move.cmd.serverTime = 2000;
	move.cmd.buttons = BUTTON_SPRINT | BUTTON_ATTACK;
	move.cmd.wbuttons = WBUTTON_PRONE;
	move.cmd.forwardmove = 127;
	ext.sprintTime = 2500;
	traceEntity = ENTITYNUM_WORLD;
	pml.forward[0] = 1.f;
	CHECK(PM_CheckProne());
	CHECK((ps.eFlags & (EF_PRONE | EF_PRONE_MOVING)) == (EF_PRONE | EF_PRONE_MOVING));
	CHECK(ext.sprintTime == 0 && ext.tceProneDiveUntil == 2750);
	CHECK(ext.tceDiveAirborne && lastAnim == ANIM_ET_DIVE && animCalls == 1);
	CHECK(ps.velocity[0] == 550.f && ps.velocity[2] == 115.f);
	PM_TCEProneDiveLock();
	CHECK(!move.cmd.forwardmove && !(move.cmd.buttons & BUTTON_ATTACK));
	ps.groundEntityNum = ENTITYNUM_NONE;
	move.cmd.serverTime = 2400;
	CHECK(PM_CheckProne() && PM_TCEProneDiveActive());
	move.cmd.serverTime = 2750;
	CHECK(!PM_TCEProneDiveActive());

	memset(&ps, 0, sizeof(ps));
	memset(&ext, 0, sizeof(ext));
	memset(&pml, 0, sizeof(pml));
	ps.weapon = TCE_WP_TH1;
	ps.stats[STAT_HEALTH] = 100;
	ps.groundEntityNum = ENTITYNUM_WORLD;
	ps.velocity[0] = 230.f;
	move.xyspeed = 230.f;
	move.cmd.serverTime = 4000;
	move.cmd.buttons = BUTTON_SPRINT;
	move.cmd.wbuttons = WBUTTON_PRONE;
	ext.sprintTime = 2499;
	traceCount = 0;
	pml.forward[0] = 1.f;
	CHECK(PM_CheckProne());
	CHECK((ps.eFlags & EF_PRONE) && !ext.tceProneDiveUntil);
	CHECK(!ext.tceDiveAirborne && lastAnim == ANIM_ET_CROUCH_TO_PRONE && animCalls == 2);
	CHECK(ps.velocity[0] == 230.f && ps.velocity[2] == 0.f && ext.sprintTime == 2499);
	move.cmd.serverTime = 5000;
	move.cmd.wbuttons = 0;
	move.cmd.upmove = 127;
	CHECK(!PM_CheckProne());
	CHECK(lastAnim == ANIM_ET_PRONE_TO_CROUCH && animCalls == 3 && !ext.tceDiveAirborne);

	memset(&ps, 0, sizeof(ps));
	memset(&ext, 0, sizeof(ext));
	memset(&pml, 0, sizeof(pml));
	ps.stats[STAT_HEALTH] = 100;
	ps.gravity = 800;
	ps.eFlags = EF_PRONE;
	ps.groundEntityNum = ENTITYNUM_NONE;
	ext.tceDiveAirborne = qtrue;
	traceMode = 2;
	traceFlags = SURF_METAL;
	PM_GroundTrace();
	CHECK(!ext.tceDiveAirborne && ps.eventSequence == 1);
	CHECK(ps.events[0] == EV_TCE_DIVE_LAND && ps.eventParms[0] == BG_FootstepForSurface(SURF_METAL));
	PM_GroundTrace();
	CHECK(ps.eventSequence == 1);
	ps.groundEntityNum = ENTITYNUM_NONE;
	ext.tceDiveAirborne = qtrue;
	traceFlags = 0x2000;
	PM_GroundTrace();
	CHECK(ps.eventSequence == 2 && ps.eventParms[1] == 23);
	ps.groundEntityNum = ENTITYNUM_NONE;
	ext.tceDiveAirborne = qtrue;
	move.waterlevel = 2;
	PM_GroundTrace();
	CHECK(!ext.tceDiveAirborne && ps.eventSequence == 2);
	move.waterlevel = 0;
	ps.groundEntityNum = ENTITYNUM_NONE;
	ps.stats[STAT_HEALTH] = 0;
	ext.tceDiveAirborne = qtrue;
	PM_GroundTrace();
	CHECK(!ext.tceDiveAirborne && ps.eventSequence == 2);

	memset(&ps, 0, sizeof(ps));
	memset(&ext, 0, sizeof(ext));
	memset(&pml, 0, sizeof(pml));
	traceMode = 1;
	traceCount = 0;
	traceFlags = SURF_METAL;
	traceNormalX = -1.f;
	traceNormalZ = 0.f;
	chestFraction = .5f;
	waistFraction = .5f;
	move.cmd.serverTime = 5000;
	move.cmd.buttons = BUTTON_SPRINT;
	move.xyspeed = 236.f;
	ps.pm_type = PM_NORMAL;
	pml.forward[0] = 1.f;
	pml.walking = qtrue;
	pml.previous_velocity[1] = 240.f;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 0 && ext.tceWallSlamCooldown == 0);
	pml.previous_velocity[0] = -240.f;
	pml.previous_velocity[1] = 0.f;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 0 && ext.tceWallSlamCooldown == 0);
	pml.previous_velocity[0] = 100.f;
	pml.previous_velocity[1] = 240.f;
	traceNormalX = -.8f;
	traceNormalY = .6f;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 0 && ext.tceWallSlamCooldown == 0);
	pml.previous_velocity[0] = 240.f;
	pml.previous_velocity[1] = 0.f;
	traceNormalX = -1.f;
	traceNormalY = 0.f;
	traceCount = 0;
	PM_TCECheckSprintWallSlam();
	CHECK(traceCount == 2 && ps.eventSequence == 1);
	event = ps.eventParms[0];
	CHECK(ps.events[0] == EV_TCE_WALL_SLAM && event == TCE_SLAM_MAT_METAL);
	CHECK(ps.velocity[0] == -85.f && ps.pm_time == 1200 && (ps.pm_flags & PMF_TIME_LOCKPLAYER));
	CHECK(ext.tceWallSlamCooldown == 7000);
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 1);

	move.cmd.serverTime = 7000;
	chestFraction = 1.f;
	traceFlags = SURF_WOOD;
	ps.velocity[0] = 240.f;
	ps.velocity[2] = 12.f;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 2 && ps.eventParms[1] == (TCE_SLAM_MAT_WOOD | TCE_SLAM_WAIST));
	CHECK(ps.velocity[0] == 0.f && ps.velocity[2] == 12.f && ps.pm_time == 750);
	move.cmd.serverTime = 9000;
	traceEntity = 3;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 2);
	traceEntity = ENTITYNUM_WORLD;
	traceNormalX = -.5f;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 2);
	traceNormalX = -1.f;
	chestFraction = .5f;
	traceFlags = SURF_NOIMPACT;
	PM_TCECheckSprintWallSlam();
	CHECK(ps.eventSequence == 2);
	CHECK(PM_TCESlamMaterial(0) == TCE_SLAM_MAT_STONE);
	CHECK(PM_TCESlamMaterial(SURF_GLASS) == TCE_SLAM_MAT_GLASS);
	CHECK(PM_TCESlamMaterial(0x14000000 | SURF_METAL) == TCE_SLAM_MAT_TIN);
	CHECK(PM_TCESlamMaterial(SURF_GRASS) == TCE_SLAM_MAT_DEFAULT);
	{
		static bg_character_t character;
		static animModelInfo_t animModel;
		static int skill[SK_NUM_SKILLS];
		memset(&ps, 0, sizeof(ps));
		memset(&ext, 0, sizeof(ext));
		memset(&move, 0, sizeof(move));
		move.ps = &ps;
		move.pmext = &ext;
		move.character = &character;
		move.skill = skill;
		character.animModelInfo = &animModel;
		move.trace = TestTrace;
		move.pointcontents = TestContents;
		move.tracemask = MASK_PLAYERSOLID;
		ps.weapon = TCE_WP_TH1;
		ps.nextWeapon = ps.weapon;
		ps.stats[STAT_HEALTH] = 100;
		ps.persistant[PERS_TEAM] = TEAM_AXIS;
		ps.groundEntityNum = ENTITYNUM_WORLD;
		ps.mins[0] = ps.mins[1] = -18.f;
		ps.mins[2] = -24.f;
		ps.maxs[0] = ps.maxs[1] = 18.f;
		ps.maxs[2] = 48.f;
		ps.standViewHeight = 40;
		ps.crouchMaxZ = 24.f;
		ps.gravity = 800;
		ps.speed = 320;
		ps.velocity[0] = 230.f;
		ps.commandTime = 2000;
		COM_BitSet(ps.weapons, ps.weapon);
		ext.sprintTime = 5000;
		move.cmd.serverTime = 2050;
		move.cmd.weapon = ps.weapon;
		move.cmd.buttons = BUTTON_SPRINT | BUTTON_ATTACK;
		move.cmd.wbuttons = WBUTTON_PRONE;
		move.cmd.forwardmove = 127;
		traceMode = 2;
		traceEntity = ENTITYNUM_WORLD;
		Pmove(&move);
		CHECK(ps.eFlags & EF_PRONE);
		CHECK(ext.tceProneDiveUntil == 2800 && ext.sprintTime < 2600);
		CHECK(ps.origin[0] > 20.f && ps.origin[2] > 0.f);
		CHECK(!(ps.eFlags & EF_FIRING) && ps.weaponstate != WEAPON_FIRING);
		move.cmd.serverTime = 2100;
		move.cmd.forwardmove = 127;
		move.cmd.buttons = BUTTON_SPRINT | BUTTON_ATTACK;
		Pmove(&move);
		CHECK((ps.eFlags & EF_PRONE) && !(ps.eFlags & EF_FIRING));
		CHECK(ext.tceProneDiveUntil == 2800 && !move.cmd.forwardmove);

		memset(&ps, 0, sizeof(ps));
		memset(&ext, 0, sizeof(ext));
		ps.weapon = ps.nextWeapon = TCE_WP_TH1;
		ps.stats[STAT_HEALTH] = 100;
		ps.persistant[PERS_TEAM] = TEAM_AXIS;
		ps.groundEntityNum = ENTITYNUM_WORLD;
		ps.mins[0] = ps.mins[1] = -18.f;
		ps.mins[2] = -24.f;
		ps.maxs[0] = ps.maxs[1] = 18.f;
		ps.maxs[2] = 48.f;
		ps.standViewHeight = 40;
		ps.crouchMaxZ = 24.f;
		ps.gravity = 800;
		ps.speed = 320;
		ps.velocity[0] = 260.f;
		ps.commandTime = 4000;
		COM_BitSet(ps.weapons, ps.weapon);
		ext.sprintTime = 5000;
		memset(&move.cmd, 0, sizeof(move.cmd));
		move.cmd.serverTime = 4050;
		move.cmd.weapon = ps.weapon;
		move.cmd.buttons = BUTTON_SPRINT;
		move.cmd.forwardmove = 127;
		traceMode = 3;
		chestFraction = .5f;
		waistFraction = .5f;
		traceNormalX = -1.f;
		traceNormalZ = 0.f;
		traceFlags = SURF_METAL;
		Pmove(&move);
		CHECK(ps.pm_flags & PMF_TIME_LOCKPLAYER);
		CHECK(ps.pm_time == 1200 && ps.velocity[0] == -85.f);
		CHECK(ps.events[0] == EV_TCE_WALL_SLAM && ps.eventParms[0] == TCE_SLAM_MAT_METAL);
		{
			int waist, sideways;
			for (waist = 0; waist < 2; ++waist)
			{
				for (sideways = 0; sideways < 2; ++sideways)
				{
					memset(&ps, 0, sizeof(ps));
					memset(&ext, 0, sizeof(ext));
					ps.weapon = ps.nextWeapon = TCE_WP_TH1;
					ps.stats[STAT_HEALTH] = 100;
					ps.persistant[PERS_TEAM] = TEAM_AXIS;
					ps.groundEntityNum = ENTITYNUM_WORLD;
					ps.mins[0] = ps.mins[1] = -18.f;
					ps.mins[2] = -24.f;
					ps.maxs[0] = ps.maxs[1] = 18.f;
					ps.maxs[2] = 48.f;
					ps.standViewHeight = 40;
					ps.crouchMaxZ = 24.f;
					ps.gravity = 800;
					ps.speed = 320;
					ps.velocity[0] = sideways ? 0.f : -260.f;
					ps.velocity[1] = sideways ? 260.f : 0.f;
					ps.commandTime = 5000;
					COM_BitSet(ps.weapons, ps.weapon);
					ext.sprintTime = 5000;
					memset(&move.cmd, 0, sizeof(move.cmd));
					move.cmd.serverTime = 5050;
					move.cmd.weapon = ps.weapon;
					move.cmd.buttons = BUTTON_SPRINT;
					move.cmd.forwardmove = sideways ? 0 : -127;
					move.cmd.rightmove = sideways ? 127 : 0;
					chestFraction = waist ? 1.f : .5f;
					Pmove(&move);
					CHECK(!(ps.pm_flags & PMF_TIME_LOCKPLAYER));
					CHECK(!ext.tceWallSlamCooldown);
					for (event = 0; event < ps.eventSequence; ++event)
						CHECK(ps.events[event & (MAX_EVENTS - 1)] != EV_TCE_WALL_SLAM);
				}
			}
		}
	}
	puts("sprint dive and impact passed");
	return 0;
}
