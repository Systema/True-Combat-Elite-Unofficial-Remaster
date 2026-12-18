#include "../cgame/cg_view.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "slam view failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

void trap_Cvar_VariableStringBuffer(const char *name, char *buffer, int size)
{
	(void)name;
	Q_strncpyz(buffer, "0", size);
}
void trap_Cvar_Set(const char *name, const char *value) { (void)name; (void)value; }

static void ViewAt(int time, int slamTime, qboolean waist, vec3_t out)
{
	VectorClear(cg.refdef.vieworg);
	VectorClear(cg.refdefViewAngles);
	cg.time = time;
	cg.tceWallSlamTime = slamTime;
	cg.tceWallSlamWaist = waist;
	CG_OffsetFirstPersonView();
	VectorCopy(cg.refdef.vieworg, out);
}

int main(void)
{
	static snapshot_t snap;
	vec3_t baseline, view;
	cg.snap = &snap;
	cg.refdef_current = &cg.refdef;
	snap.ps.stats[STAT_HEALTH] = 100;
	cg.predictedPlayerState.stats[STAT_HEALTH] = 100;
	ViewAt(10000, 0, qfalse, baseline);
	ViewAt(10000, 10000, qfalse, view);
	CHECK(fabsf(view[0] - baseline[0] + 6.5f) < .001f);
	CHECK(fabsf(view[2] - baseline[2]) < .001f);
	ViewAt(10150, 10000, qfalse, view);
	CHECK(fabsf(view[0] - baseline[0] + 3.25f) < .001f);
	ViewAt(10300, 10000, qfalse, view);
	CHECK(fabsf(view[0] - baseline[0]) < .001f);
	ViewAt(10000, 10000, qtrue, view);
	CHECK(fabsf(view[0] - baseline[0] - 8.f) < .001f);
	CHECK(fabsf(view[2] - baseline[2] + 6.f) < .001f);
	puts("slam view displacement passed");
	return 0;
}
