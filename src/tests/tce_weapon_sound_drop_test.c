#include "../game/g_items.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "weapon sound drop test failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

static gentity_t dropped, eventEntity;
static int eventCount, eventType;
static vec3_t eventOrigin;

gentity_t *G_Spawn(void) { return &dropped; }
gentity_t *G_TempEntity(vec3_t origin, int event)
{
	++eventCount; eventType = event; VectorCopy(origin, eventOrigin);
	return &eventEntity;
}
void G_SetOrigin(gentity_t *ent, vec3_t origin) { VectorCopy(origin, ent->s.pos.trBase); }
void G_SetAngle(gentity_t *ent, vec3_t angle) { VectorCopy(angle, ent->s.apos.trBase); }
void trap_LinkEntity(gentity_t *ent) { (void)ent; }
void trap_Trace(trace_t *trace, const vec3_t start, const vec3_t mins, const vec3_t maxs,
                const vec3_t end, int pass, int mask)
{
	(void)start; (void)mins; (void)maxs; (void)pass; (void)mask;
	memset(trace, 0, sizeof(*trace));
	VectorCopy(end, trace->endpos);
}
gitem_t *BG_FindItemForWeapon(weapon_t weapon) { (void)weapon; return &bg_itemlist[1]; }
weapon_t BG_FindAmmoForWeapon(weapon_t weapon) { return weapon; }
weapon_t BG_FindClipForWeapon(weapon_t weapon) { return weapon; }

int main(void)
{
	static gentity_t player;
	static gclient_t client;
	weapon_t weapon = (weapon_t)TCE_WP_TH1;
	player.client = &client;
	client.ps.clientNum = 0;
	client.ps.weapon = weapon;
	client.ps.viewheight = 40;
	client.ps.origin[0] = 100;
	client.ps.ammo[weapon] = 45;
	client.ps.ammoclip[weapon] = 17;
	COM_BitSet(client.ps.weapons, weapon);
	bg_itemlist[1].giType = IT_WEAPON;
	bg_itemlist[1].classname = "weapon_test";

	G_DropWeapon(&player, weapon);
	CHECK(eventCount == 1 && eventType == EV_TCE_WEAPON_DROP);
	CHECK(eventEntity.s.eventParm == weapon);
	CHECK(VectorCompare(eventOrigin, dropped.s.pos.trBase));
	CHECK(dropped.s.eType == ET_ITEM && dropped.item == &bg_itemlist[1]);
	CHECK(dropped.count == 45 && dropped.count2 == 17);
	CHECK(client.ps.weapon == 0 && !COM_BitCheck(client.ps.weapons, weapon));
	CHECK(!client.ps.ammo[weapon] && !client.ps.ammoclip[weapon]);
	puts("weapon sound drop contract passed");
	return 0;
}
