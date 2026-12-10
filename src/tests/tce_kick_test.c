#include "../game/tce_kick.h"
#include "../game/bg_public.h"
#include "../game/tce_weapon_ids.h"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "kick test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
	/* Door hinged at the origin of a 8-unit-thick door lying along +X, rotating about Z. */
	vec3_t hinge = { 0, 0, 0 }, center = { 32, 0, 0 }, rotate = { 0, 0, 1 };
	vec3_t front = { 32, -64, 0 }, back = { 32, 64, 0 };
	vec3_t reverseFront = { 32, -64, 0 };
	int a, b, c, d;
	playerState_t ps = { 0 };

	/* Model MSG_WriteShort/MSG_ReadShort, including a set sign bit. */
	for (a = 0; a <= TCE_KICK_TIME_MASK; ++a)
	{
		for (b = 0; b < 8; ++b)
		{
			int wire = a | (b << 10);
			int sign;
			for (sign = 0; sign <= 0x8000; sign += 0x8000)
			{
				int bits = (wire | sign) & 0xffff;
				ps.persistant[PERS_WOLFKICK] = bits >= 0x8000 ? bits - 0x10000 : bits;
				ps.stats[STAT_TCE_FLAGS] = -32768;
				CHECK(TCE_KICK_TIME(&ps) == a);
				CHECK((ps.persistant[PERS_WOLFKICK] & 0x1fff) == wire);
			}
		}
	}

	/* Opposite sides of the door give opposite push/pull, and the hinge side swaps with the viewpoint. */
	a = TCE_KickDoorHintDirection(hinge, center, rotate, 90, front);
	b = TCE_KickDoorHintDirection(hinge, center, rotate, 90, back);
	c = TCE_KickDoorHintDirection(hinge, center, rotate, -90, front);
	d = TCE_KickDoorHintDirection(hinge, center, rotate, -90, back);
	CHECK(a >= 1 && a <= 4 && b >= 1 && b <= 4);
	CHECK((a <= 2) != (b <= 2));
	CHECK((a <= 2) != (c <= 2));
	CHECK((c <= 2) != (d <= 2));
	CHECK((a == 1 || a == 3) != (b == 1 || b == 3));
	/* Same-side players agree; REVERSE flips push/pull but not the left/right hinge side. */
	CHECK(TCE_KickDoorHintDirection(hinge, center, rotate, 90, reverseFront) == a);
	CHECK(((a == 1 || a == 3)) == ((c == 1 || c == 3)));
	CHECK(a != c);
	/* All four values are reachable. */
	{
		int seen[5] = { 0 };
		seen[a] = seen[b] = seen[c] = seen[d] = 1;
		CHECK(seen[1] + seen[2] + seen[3] + seen[4] == 4);
	}

	CHECK(TCE_KickStanceGate(STANCE_STAND, qfalse) == TCE_KICK_GATE_START);
	CHECK(TCE_KickStanceGate(STANCE_DUCK_STAND, qtrue) == TCE_KICK_GATE_STAND_FIRST);
	CHECK(TCE_KickStanceGate(STANCE_DUCK_STAND, qfalse) == TCE_KICK_GATE_IGNORE);
	CHECK(TCE_KickStanceGate(STANCE_CROUCH, qtrue) == TCE_KICK_GATE_IGNORE);
	CHECK(TCE_KickStanceGate(STANCE_DUCK_CROUCH, qtrue) == TCE_KICK_GATE_IGNORE);

	CHECK(TCE_KickIsObjectiveBomb(ET_BOMB, 0));
	CHECK(TCE_KickIsObjectiveBomb(ET_MISSILE, WP_DYNAMITE));
	CHECK(TCE_KickIsObjectiveBomb(ET_MISSILE, TCE_WP_DC1));
	CHECK(!TCE_KickIsObjectiveBomb(ET_MISSILE, TCE_WP_G1));
	CHECK(!TCE_KickIsObjectiveBomb(ET_ITEM, 0));
	puts("kick contract passed");
	return 0;
}
