#include "../cgame/cg_draw.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "ammo HUD test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
	static snapshot_t snap;
	int ammo, reserve, akimbo;
	int weapon = TCE_WP_TH1;

	cg.snap = &snap;
	cg.clientNum = snap.ps.clientNum = 0;
	cg.predictedPlayerEntity.currentState.weapon = weapon;
	weaponDef[weapon].maxclip = 200;
	snap.ps.ammoclip[BG_FindClipForWeapon(weapon)] = 200;
	snap.ps.ammo[BG_FindAmmoForWeapon(weapon)] = 240;
	CHECK(CG_PlayerAmmoValue(&ammo, &reserve, &akimbo) == weapon);
	CHECK(ammo == 200 && reserve == 1 && akimbo == -1);
	weaponDef[weapon].singleReload = 1;
	CHECK(CG_PlayerAmmoValue(&ammo, &reserve, &akimbo) == weapon);
	CHECK(ammo == 200 && reserve == 240);
	weaponDef[weapon].maxclip = 0;
	weaponDef[weapon].singleReload = 0;
	CHECK(CG_PlayerAmmoValue(&ammo, &reserve, &akimbo) == weapon);
	CHECK(ammo == 200 && reserve == 240);
	puts("ammo HUD capacity contract passed");
	return 0;
}
