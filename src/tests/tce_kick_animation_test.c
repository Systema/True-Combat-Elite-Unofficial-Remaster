#include "../cgame/cg_players.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "kick animation test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static bg_character_t character;
static animModelInfo_t model;
static animation_t animations[3];
static animScriptData_t scriptData;
static qboolean noRun;

bg_character_t *CG_CharacterForClientinfo(clientInfo_t *ci, centity_t *cent)
{
	(void)ci;
	(void)cent;
	return &character;
}

int BG_GetAnimScriptAnimation(int client, animModelInfo_t *info, aistateEnum_t state, scriptAnimMoveTypes_t move)
{
	(void)client;
	(void)info;
	(void)state;
	if (noRun && (move == ANIM_MT_RUN || move == ANIM_MT_WALKCR))
	{
		return -1;
	}
	return (move == ANIM_MT_RUN || move == ANIM_MT_WALKCR) ? 2 : 1;
}

static void setup(centity_t *cent)
{
	char script[] = "events\nKICK\n{\ndefault\n{\nlegs kick\n}\n}\n";
	int i;
	memset(cent, 0, sizeof(*cent));
	memset(&model, 0, sizeof(model));
	memset(animations, 0, sizeof(animations));
	character.animModelInfo = &model;
	model.numAnimations = 3;
	for (i = 0; i < 3; ++i)
	{
		model.animations[i] = &animations[i];
		animations[i].firstFrame = i * 10;
		animations[i].numFrames = 4;
		animations[i].frameLerp = 100;
	}
	strcpy(animations[0].name, "kick");
	animations[0].nameHash = BG_StringHashValue(animations[0].name);
	BG_AnimParseAnimScript(&model, &scriptData, "kick-test", script);
	animations[0].loopFrames = 4;
	cent->pe.animSpeed = 1;
	cent->pe.legs.animation = &animations[0];
	cent->pe.legs.animationNumber = ANIM_TOGGLEBIT;
	cent->pe.legs.oldAnimationNumber = ANIM_TOGGLEBIT;
	cent->currentState.legsAnim = ANIM_TOGGLEBIT;
	cent->currentState.clientNum = 1;
	cg.predictedPlayerState.clientNum = 0;
	cent->pe.torso.animation = &animations[1];
	cent->pe.torso.animationNumber = 1;
	cent->pe.torso.oldAnimationNumber = 1;
	cent->currentState.torsoAnim = 1;
	cent->pe.torso.frame = animations[1].firstFrame;
	noRun = qfalse;
	cg_animSpeed.integer = 1;
	cg.time = 0;
}

int main(void)
{
	centity_t cent;
	refEntity_t body;
	int i;

	setup(&cent);
	CHECK(animations[0].flags & ANIMFL_TCE_KICK);
	for (i = 0; i < 6; ++i)
	{
		cg.time = i * 100;
		CG_PlayerAnimation(&cent, &body);
	}
	CHECK(cent.pe.legs.tceKickDone);
	CHECK(cent.pe.legs.animationNumber == 1);

	setup(&cent);
	cent.pe.legs.frame = 2;
	cent.pe.legs.frameTime = 100;
	CG_TCEKickContactAnimation(&cent);
	CHECK(cent.pe.legs.tceKickReversing);
	cg.time = 100;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.frame == 1);
	CHECK(cent.pe.legs.frameTime == 160);
	cg.time = 200;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.tceKickDone && cent.pe.legs.frame == 0);
	cent.currentState.pos.trDelta[0] = 100;
	cg.time = 300;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.animationNumber == 2);

	/* A fresh toggle is a new kick, not the previously completed one. */
	cent.currentState.legsAnim = 0;
	cg.time = 400;
	CG_PlayerAnimation(&cent, &body);
	CHECK(!cent.pe.legs.tceKickDone && cent.pe.legs.animationNumber == 0);

	setup(&cent);
	cent.pe.legs.frame = 2;
	CG_TCEKickContactAnimation(&cent);
	cent.currentState.legsAnim = 1;
	cg.time = 100;
	CG_PlayerAnimation(&cent, &body);
	CHECK(!cent.pe.legs.tceKickReversing && cent.pe.legs.animationNumber == 1);

	setup(&cent);
	cent.pe.legs.tceKickDone = qtrue;
	cent.pe.legs.tceKickAnim = ANIM_TOGGLEBIT;
	cent.currentState.pos.trDelta[0] = 100;
	noRun = qtrue;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.animationNumber == 1);

	setup(&cent);
	cent.pe.legs.frame = 2;
	CG_TCEKickContactAnimation(&cent);
	cent.currentState.eFlags = EF_DEAD;
	cent.currentState.legsAnim = 1;
	cg.time = 100;
	CG_PlayerAnimation(&cent, &body);
	CHECK(!cent.pe.legs.tceKickReversing && cent.pe.legs.animationNumber == 1);

	setup(&cent);
	animations[0].flags |= ANIMFL_REVERSED;
	cent.pe.legs.frame = 2;
	CG_TCEKickContactAnimation(&cent);
	cg.time = 100;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.frame == 1);
	cg.time = 200;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.tceKickDone && cent.pe.legs.frame == 0);

	setup(&cent);
	cent.pe.legs.animation = &animations[1];
	CG_TCEKickContactAnimation(&cent);
	CHECK(!cent.pe.legs.tceKickReversing);

	setup(&cent);
	cent.currentState.clientNum = cg.predictedPlayerState.clientNum;
	cg.predictedPlayerState.persistant[PERS_WOLFKICK] = 100;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.animationNumber == ANIM_TOGGLEBIT);
	cg.predictedPlayerState.persistant[PERS_WOLFKICK] = 0;
	CG_PlayerAnimation(&cent, &body);
	CHECK(cent.pe.legs.animationNumber == 1);
	puts("kick animation contract passed");
	return 0;
}
