#include "../cgame/cg_weapons.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "weapon sound switch test failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int calls, played;
void TCE_CG_RegisterWeapon(int weapon, int force) { (void)weapon; (void)force; }
void trap_S_StartSound(vec3_t origin, int entity, int channel, sfxHandle_t sound)
{
	(void)origin; (void)entity; (void)channel;
	++calls; played = sound;
}

int main(void)
{
	static snapshot_t snap;
	vec3_t origin = { 0, 0, 0 };
	cg.snap = &snap;
	cg.refdef.vieworg[2] = 26;
	CHECK(CG_SoundVolume(origin, 127.f, 350.f, 0) == 127);
	cg.refdef.vieworg[0] = 100;
	cg.refdef.vieworg[2] = 0;
	CHECK(CG_SoundVolume(origin, 127.f, 350.f, 0) > 0);
	cg.refdef.vieworg[0] = 350;
	CHECK(CG_SoundVolume(origin, 127.f, 350.f, 0) == 1);
	weapAlts[23] = 55;
	cg_weapons[55].switchSound = 12;
	CG_PlaySwitchSound(23, 55);
	CHECK(calls == 1 && played == 12);
	tce_cg_weapons[55].equipSound[3] = 34;
	CG_PlaySwitchSound(23, 55);
	CHECK(calls == 1);
	tce_cg_weapons[55].equipSound[3] = 0;
	CG_PlaySwitchSound(23, 55);
	CHECK(calls == 2 && played == 12);
	puts("weapon switch sound override contract passed");
	return 0;
}
