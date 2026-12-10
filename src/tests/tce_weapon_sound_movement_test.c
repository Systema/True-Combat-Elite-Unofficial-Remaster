#include "../game/bg_pmove.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "weapon sound movement test failed at %d: %s\n", __LINE__, #c); return 1; } } while (0)

int BG_AnimScriptEvent(playerState_t *ps, animModelInfo_t *model, scriptAnimEventTypes_t event,
                       qboolean isContinue, qboolean force)
{
	(void)ps; (void)model; (void)event; (void)isContinue; (void)force;
	return 0;
}

void BG_UpdateConditionValue(int client, int condition, int value, qboolean convert)
{
	(void)client; (void)condition; (void)value; (void)convert;
}

int main(void)
{
	static playerState_t ps;
	static pmove_t move;
	static pmoveExt_t ext;
	static bg_character_t character;
	int sequence;

	pm = &move;
	move.ps = &ps;
	move.pmext = &ext;
	move.character = &character;
	ps.weapon = TCE_WP_TH1;
	ps.stats[STAT_HEALTH] = 100;
	move.tceTriggerFirstStep = qtrue;
	move.cmd.buttons = BUTTON_ATTACK;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == 1 && ps.events[0] == EV_TCE_TRIGGER_PRESS);
	CHECK(ps.eventParms[0] == TCE_WP_TH1);
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == 1);
	move.oldcmd.buttons = BUTTON_ATTACK;
	move.cmd.buttons = 0;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == 2 && ps.events[1] == EV_TCE_TRIGGER_DEPRESS);
	CHECK(ps.eventParms[1] == TCE_WP_TH1);

	sequence = ps.eventSequence;
	move.cmd.buttons = BUTTON_ATTACK;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	move.tceTriggerFirstStep = qtrue;
	move.cmd.buttons = BUTTON_TALK;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	move.cmd.buttons = 0;
	ps.pm_flags = PMF_LADDER;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.pm_flags = 0;
	ps.persistant[PERS_HWEAPON_USE] = 1;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.persistant[PERS_HWEAPON_USE] = 0;
	ps.eFlags = EF_MOUNTEDTANK;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.eFlags = 0;
	ps.pm_flags = PMF_RESPAWNED;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.pm_flags = 0;
	ps.pm_type = PM_DEAD;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.pm_type = PM_NORMAL;
	ps.stats[STAT_HEALTH] = 0;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.stats[STAT_HEALTH] = 100;
	ps.weapon = TCE_WP_G1;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.weapon = TCE_WEAPON_CAPACITY;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence);
	ps.weapon = 57;
	move.tceTriggerFirstStep = qtrue;
	PM_TCETriggerSoundEvent();
	CHECK(ps.eventSequence == sequence + 1 &&
	      ps.events[sequence & (MAX_EVENTS - 1)] == EV_TCE_TRIGGER_DEPRESS);
	++sequence;

	ps.weapon = TCE_WP_TH1;
	ps.weaponstate = WEAPON_READY;
	COM_BitSet(ps.weapons, TCE_WP_SH1);
	PM_BeginWeaponChange(TCE_WP_TH1, TCE_WP_SH1, qfalse);
	CHECK(ps.events[sequence & (MAX_EVENTS - 1)] == EV_CHANGE_WEAPON);
	CHECK(ps.eventParms[sequence & (MAX_EVENTS - 1)] == TCE_WP_TH1);
	++sequence;
	PM_FinishWeaponChange();
	CHECK(ps.events[sequence & (MAX_EVENTS - 1)] == EV_TCE_WEAPON_EQUIP);
	CHECK(ps.eventParms[sequence & (MAX_EVENTS - 1)] == TCE_WP_SH1);
	++sequence;
	ps.weapon = 55;
	ps.weaponstate = WEAPON_READY;
	ps.weaponTime = 0;
	weapAlts[55] = 23;
	COM_BitSet(ps.weapons, 23);
	PM_BeginWeaponChange(55, 23, qfalse);
	CHECK(ps.events[sequence & (MAX_EVENTS - 1)] == EV_TCE_WEAPON_HOLSTER);
	CHECK(ps.eventParms[sequence & (MAX_EVENTS - 1)] == 55);
	puts("weapon sound movement contract passed");
	return 0;
}
