#include "../game/g_mover.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "kick mover test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

void G_AddEvent(gentity_t *ent, int event, int eventParm)
{
	(void)ent; (void)event; (void)eventParm;
}

void G_UseTargets(gentity_t *ent, gentity_t *activator)
{
	(void)ent; (void)activator;
}

int main(void)
{
	gentity_t door;
	trajectory_t trajectory;
	int durations[] = { 1000, 250, 125, 1, 0 };
	int expected[] = { 250, 250, 125, 1, 1 };
	int i;

	for (i = 0; i < 5; ++i)
	{
		memset(&door, 0, sizeof(door));
		memset(&trajectory, 0, sizeof(trajectory));
		door.classname = "func_door";
		door.gDuration = durations[i];
		door.flags = FL_KICKACTIVATE;
		door.rotate[2] = 1;
		door.angle = 90;
		door.pos2[0] = 100;
		G_TCERotationTrajectory(&door, MOVER_1TO2ROTATE, &trajectory);
		CHECK(trajectory.trDuration == expected[i]);
		CHECK(fabs(trajectory.trDelta[2] * expected[i] / 1000.0f - 90) < 0.01f);
		door.r.svFlags = SVF_NOCLIENT;
		SetMoverState(&door, MOVER_1TO2, 0);
		CHECK(door.s.pos.trDuration == expected[i]);
		CHECK(fabs(door.s.pos.trDelta[0] * expected[i] / 1000.0f - 100) < 0.01f);
	}
	door.gDuration = 1000;
	door.flags = 0;
	G_TCERotationTrajectory(&door, MOVER_1TO2ROTATE, &trajectory);
	CHECK(trajectory.trDuration == 1000);
	SetMoverState(&door, MOVER_1TO2, 0);
	CHECK(door.s.pos.trDuration == 1000);
	door.flags = FL_KICKACTIVATE;
	G_TCERotationTrajectory(&door, MOVER_2TO1ROTATE, &trajectory);
	CHECK(trajectory.trDuration == 1000);
	SetMoverState(&door, MOVER_2TO1, 0);
	CHECK(door.s.pos.trDuration == 1000);
	door.moverState = MOVER_1TO2;
	door.s.pos.trDuration = 250;
	door.s.pos.trTime = 0;
	CHECK(G_TCEReverseKickedSlideTime(&door, 125) == -375);
	door.moverState = MOVER_2TO1;
	door.s.pos.trDuration = 1000;
	door.s.pos.trTime = 0;
	CHECK(G_TCEReverseKickedSlideTime(&door, 500) == 375);
	door.flags = FL_KICKACTIVATE | FL_TOGGLE;
	door.moverState = MOVER_1TO2;
	Reached_BinaryMover(&door);
	CHECK(!(door.flags & FL_KICKACTIVATE));
	door.flags = FL_KICKACTIVATE | FL_TOGGLE;
	door.moverState = MOVER_1TO2ROTATE;
	Reached_BinaryMover(&door);
	CHECK(!(door.flags & FL_KICKACTIVATE));
	puts("kick mover contract passed");
	return 0;
}
