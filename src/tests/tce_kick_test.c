#include "../game/tce_kick.h"
#include "../game/bg_public.h"
#include "../game/tce_weapon_ids.h"
#include <stdio.h>

#ifdef TCE_KICK_RUNTIME_TEST
#include "../game/bg_pmove.c"
#include "../game/tce_weapon_parse.c"
#include <ctype.h>

static const char *specCursor;
static int specErrors;

int trap_PC_LoadSource(const char *filename)
{
	(void)filename;
	return 1;
}

int trap_PC_FreeSource(int handle)
{
	(void)handle;
	return 1;
}

int trap_PC_SourceFileAndLine(int handle, char *filename, int *line)
{
	(void)handle;
	strcpy(filename, "fixture.specs");
	*line = 1;
	return 1;
}

int trap_PC_ReadToken(int handle, pc_token_t *token)
{
	size_t n = 0;
	(void)handle;
	while (isspace((unsigned char)*specCursor))
		++specCursor;
	if (!*specCursor)
		return 0;
	memset(token, 0, sizeof(*token));
	if (*specCursor == '{' || *specCursor == '}' || *specCursor == '-')
		token->string[n++] = *specCursor++;
	else
		while (*specCursor && !isspace((unsigned char)*specCursor) &&
		       *specCursor != '{' && *specCursor != '}' && n < sizeof(token->string) - 1)
			token->string[n++] = *specCursor++;
	if (isdigit((unsigned char)token->string[0]))
	{
		token->type = TT_NUMBER;
		token->intvalue = atoi(token->string);
	}
	return 1;
}

qboolean PC_Int_Parse(int handle, int *value)
{
	pc_token_t token;
	int negative = 0;
	if (!trap_PC_ReadToken(handle, &token))
		return qfalse;
	if (token.string[0] == '-')
	{
		negative = 1;
		if (!trap_PC_ReadToken(handle, &token))
			return qfalse;
	}
	if (token.type != TT_NUMBER)
		return qfalse;
	*value = negative ? -token.intvalue : token.intvalue;
	return qtrue;
}

void QDECL Com_Printf(const char *format, ...)
{
	(void)format;
	++specErrors;
}
#endif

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
#ifdef TCE_KICK_RUNTIME_TEST
	{
		pmove_t move = { 0 };
		tce_weaponDef_t *def = &weaponDef[TCE_WP_TH1];
		int spread, i;
		memset(&ps, 0, sizeof(ps));
		move.ps = &ps;
		pm = &move;
		pml.msec = 16;
		ps.stats[STAT_HEALTH] = 100;
		ps.pm_type = PM_NORMAL;
		move.cmd.flags = 0xff;
		for (i = 0; i < 10; ++i)
		{
			PM_TCEKickTick();
			PM_TCEKickUpdate();
			CHECK(TCE_KICK_TIME(&ps) == 0);
		}
		move.tceKickPressed = qtrue;
		PM_TCEKickTick();
		PM_TCEKickUpdate();
		CHECK(TCE_KICK_TIME(&ps) == TCE_KICK_DURATION);
		move.tceKickPressed = qfalse;
		PM_TCEKickTick();
		PM_TCEKickUpdate();
		move.tceKickPressed = qtrue;
		PM_TCEKickTick();
		PM_TCEKickUpdate();
		CHECK(!pm_tceKickEdge);
		ps.persistant[PERS_WOLFKICK] = 1;
		PM_TCEKickTick();
		PM_TCEKickUpdate();
		CHECK(TCE_KICK_TIME(&ps) == 0 && !pm_tceKickEdge);

		memset(def, 0, sizeof(*def));
		specCursor = "weaponDef { RPMmodifierAuto 73 RPMmodifierBurst 91 }";
		CHECK(BG_ParseWeaponDef("fixture", def));
		CHECK(def->RPMmodifierAuto == 73 && def->RPMmodifierBurst == 91);
		CHECK(BG_InitializeWeaponDef(def));
		CHECK(def->RPMmodifierAuto == 73 && def->RPMmodifierBurst == 91);
		def->fullauto = 1;
		def->burst = 3;
		def->nextShotTime = 150;
		ps.weapon = TCE_WP_TH1;
		ps.persistant[10] = 0;
		CHECK(PM_TCEShotCadence(qfalse, 0, &spread) == 73);
		ps.persistant[10] = 1;
		CHECK(PM_TCEShotCadence(qfalse, 0, &spread) == 91);
		ps.persistant[10] = 2;
		CHECK(PM_TCEShotCadence(qfalse, 0, &spread) == 150);
		def->RPMmodifierAuto = def->RPMmodifierBurst = 0;
		ps.persistant[10] = 0;
		CHECK(PM_TCEShotCadence(qfalse, 0, &spread) == 150);
		ps.persistant[10] = 1;
		CHECK(PM_TCEShotCadence(qfalse, 0, &spread) == 150);
		specCursor = "weaponDef { RPMmodifierAuto - 1 }";
		CHECK(!BG_ParseWeaponDef("fixture", def) && specErrors);
		specCursor = "weaponDef { }";
		CHECK(BG_ParseWeaponDef("fixture", def));
		CHECK(!def->RPMmodifierAuto && !def->RPMmodifierBurst);
	}
#endif
	puts("kick contract passed");
	return 0;
}
