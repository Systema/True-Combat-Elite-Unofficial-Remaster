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
	static int alternateClip[TCE_WEAPON_CAPACITY], alternateAmmo[TCE_WEAPON_CAPACITY];
	uint64_t switchMask = 0;
	tce_weaponDef_t rule = { 0 };
	int fromClip, toClip, fromAmmo, toAmmo;
	int sequence;

	CHECK(offsetof(pmove_t, tceManualBolt) > offsetof(pmove_t, pointcontents));
#if defined(__i386__) || defined(_M_IX86)
	CHECK(offsetof(pmove_t, mins) == 0xf4 && offsetof(pmove_t, maxs) == 0x100);
	CHECK(offsetof(pmove_t, trace) == 0x124);
#endif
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

	fromClip = TCE_BG_FindClipForWeapon(TCE_WP_TH1);
	toClip = TCE_BG_FindClipForWeapon(TCE_WP_SH1);
	fromAmmo = TCE_BG_FindAmmoForWeapon(TCE_WP_TH1);
	toAmmo = TCE_BG_FindAmmoForWeapon(TCE_WP_SH1);
	CHECK(fromClip != toClip && fromAmmo != toAmmo);
	ps.ammoclip[fromClip] = 15;
	ps.ammo[fromAmmo] = 30;
	weaponDef[TCE_WP_SH1].maxclip = 10;
	rule.weaponSwitchAmmoPool = 1;
	PM_TCEWeaponSwitchAmmo(&rule, TCE_WP_TH1, TCE_WP_SH1, qfalse);
	CHECK(ps.ammoclip[fromClip] == 0 && ps.ammo[fromAmmo] == 0);
	CHECK(ps.ammoclip[toClip] == 10 && ps.ammo[toAmmo] == 35);

	rule.weaponSwitchAmmoPool = 0;
	move.tceAltAmmoClip = alternateClip;
	move.tceAltAmmo = alternateAmmo;
	alternateClip[TCE_WP_TH1] = 7;
	alternateAmmo[TCE_WP_TH1] = 14;
	ps.ammoclip[fromClip] = 3;
	ps.ammo[fromAmmo] = 9;
	PM_TCEWeaponSwitchAmmo(&rule, TCE_WP_TH1, TCE_WP_TH1, qtrue);
	CHECK(ps.ammoclip[fromClip] == 7 && ps.ammo[fromAmmo] == 14);
	CHECK(alternateClip[TCE_WP_TH1] == 3 && alternateAmmo[TCE_WP_TH1] == 9);
	PM_TCEWeaponSwitchAmmo(&rule, TCE_WP_TH1, TCE_WP_TH1, qtrue);
	CHECK(ps.ammoclip[fromClip] == 3 && ps.ammo[fromAmmo] == 9);
	CHECK(alternateClip[TCE_WP_TH1] == 7 && alternateAmmo[TCE_WP_TH1] == 14);

	ps.weapon = TCE_WP_TH1;
	ps.stats[STAT_TCE_WEAPON_FLAGS] = 0;
	weaponDef[TCE_WP_TH1].scoped = 2;
	rule.weaponSwitchEnableScope = 1;
	PM_TCEWeaponSwitchScope(&rule);
	CHECK(ps.stats[STAT_TCE_WEAPON_FLAGS] & tceAimRequested);
	rule.weaponSwitchEnableScope = 0;
	rule.weaponSwitchDisableScope = 1;
	ps.stats[STAT_TCE_WEAPON_FLAGS] |= tceAimActive;
	PM_TCEWeaponSwitchScope(&rule);
	CHECK(!(ps.stats[STAT_TCE_WEAPON_FLAGS] & (tceAimActive | tceAimRequested)));
	rule.weaponSwitchDisableScope = 0;
	rule.weaponSwitchToggleScope = 1;
	weaponDef[TCE_WP_TH1].scoped = 0;
	PM_TCEWeaponSwitchScope(&rule);
	CHECK(!(ps.stats[STAT_TCE_WEAPON_FLAGS] & (tceAimActive | tceAimRequested)));
	weaponDef[TCE_WP_TH1].scoped = 2;
	PM_TCEWeaponSwitchScope(&rule);
	CHECK(ps.stats[STAT_TCE_WEAPON_FLAGS] & tceAimRequested);
	PM_TCEWeaponSwitchScope(&rule);
	CHECK(!(ps.stats[STAT_TCE_WEAPON_FLAGS] & (tceAimActive | tceAimRequested)));

	memset(&ps, 0, sizeof(ps));
	memset(&ext, 0, sizeof(ext));
	memset(&gearDef, 0, sizeof(gearDef));
	memset(weaponDef, 0, sizeof(tce_weaponDef_t) * TCE_WEAPON_CAPACITY);
	memset(altWeaponDef, 0, sizeof(tce_weaponDef_t) * TCE_WEAPON_CAPACITY);
	BG_TCEWeaponDefViewReset();
	move.tceWeaponSwitchMask = &switchMask;
	tce_bgSwitchMask = &switchMask;
	ps.weapon = TCE_WP_TH1;
	ps.weaponstate = WEAPON_READY;
	ps.stats[STAT_HEALTH] = 100;
	COM_BitSet(ps.weapons, TCE_WP_TH1);
	COM_BitSet(ps.weapons, TCE_WP_TH2);
	move.cmd.weapon = TCE_WP_TH1;
	move.cmd.serverTime = 1000;
	strcpy(gearDef.weaponSwitchFile[TCE_WP_TH1], "alternate");
	weaponDef[TCE_WP_TH1].hasWeaponSwitch = 1;
	weaponDef[TCE_WP_TH1].weaponSwitchInstant = 1;
	weaponDef[TCE_WP_TH1].weaponSwitchEnableScope = 1;
	altWeaponDef[TCE_WP_TH1].parsed = 1;
	altWeaponDef[TCE_WP_TH1].scoped = 4;
	ps.ammoclip[fromClip] = 4;
	ps.ammo[fromAmmo] = 8;
	alternateClip[TCE_WP_TH1] = 6;
	alternateAmmo[TCE_WP_TH1] = 12;
	ps.stats[STAT_TCE_FLAGS] = TCE_STAT_WARMUP_LOCK;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(!move.tceWeaponSwitchImpulse && !switchMask && ps.ammoclip[fromClip] == 4);
	ps.stats[STAT_TCE_FLAGS] = 0;
	ps.stats[STAT_HEALTH] = 0;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(!switchMask);
	ps.stats[STAT_HEALTH] = 100;
	ps.persistant[PERS_TEAM] = TEAM_SPECTATOR;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(!switchMask);
	ps.persistant[PERS_TEAM] = TEAM_AXIS;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(switchMask == ((uint64_t)1 << TCE_WP_TH1));
	CHECK(PM_BASE_DEF(TCE_WP_TH1).hasWeaponSwitch);
	CHECK(altWeaponDef[TCE_WP_TH1].parsed);
	CHECK(gearDef.weaponSwitchFile[TCE_WP_TH1][0]);
	CHECK(!gearDef.weaponSwitchID[TCE_WP_TH1][0]);
	CHECK(BG_TCEWeaponAlternate(switchMask, TCE_WP_TH1));
	CHECK(ps.ammoclip[fromClip] == 6 && ps.ammo[fromAmmo] == 12);
	CHECK(ps.stats[STAT_TCE_WEAPON_FLAGS] & tceAimRequested);
	CHECK(weaponDef[TCE_WP_TH1].scoped == 4);
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(!switchMask && ps.ammoclip[fromClip] == 4 && ps.ammo[fromAmmo] == 8);

	weaponDef[TCE_WP_TH1].weaponSwitchInstant = 0;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(ext.tceWeaponSwitchPending == 1 && ps.weaponstate == WEAPON_DROPPING && !switchMask);
	ps.stats[STAT_TCE_FLAGS] = TCE_STAT_WARMUP_LOCK;
	move.cmd.serverTime = ps.commandTime;
	Pmove(&move);
	CHECK(!ext.tceWeaponSwitchPending && ps.weaponstate == WEAPON_READY && !switchMask);
	CHECK(ps.ammoclip[fromClip] == 4 && alternateClip[TCE_WP_TH1] == 6);
	ps.stats[STAT_TCE_FLAGS] = 0;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(ext.tceWeaponSwitchPending == 1 && ps.weaponstate == WEAPON_DROPPING);
	PM_FinishWeaponChange();
	CHECK(BG_TCEWeaponAlternate(switchMask, TCE_WP_TH1) && !ext.tceWeaponSwitchPending);
	CHECK(ps.ammoclip[fromClip] == 6 && ps.ammo[fromAmmo] == 12);

	switchMask = 0;
	BG_TCEWeaponDefViewReset();
	strcpy(gearDef.weaponSwitchID[TCE_WP_TH1], "TH2");
	weaponDef[TCE_WP_TH1].weaponSwitchInstant = 1;
	ps.weapon = TCE_WP_TH1;
	ps.weaponstate = WEAPON_READY;
	ps.weaponTime = 0;
	move.cmd.weapon = TCE_WP_TH1;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(ps.weapon == TCE_WP_TH2 && ps.nextWeapon == TCE_WP_TH2);
	CHECK(move.cmd.weapon == TCE_WP_TH2 && ext.tceWeaponSwitchFrom == TCE_WP_TH1);
	move.cmd.serverTime = ps.commandTime;
	move.cmd.weapon = TCE_WP_TH1;
	Pmove(&move);
	CHECK(move.cmd.weapon == TCE_WP_TH2 && ext.tceWeaponSwitchGuardEnd);
	move.cmd.weapon = TCE_WP_TH2;
	Pmove(&move);
	CHECK(!ext.tceWeaponSwitchGuardEnd);

	weaponDef[TCE_WP_TH1].weaponSwitchInstant = 0;
	ps.weapon = TCE_WP_TH1;
	ps.weaponstate = WEAPON_READY;
	ps.weaponTime = 0;
	move.cmd.weapon = TCE_WP_TH1;
	move.tceWeaponSwitchImpulse = 1;
	PM_TCEUpdateWeaponSwitch();
	CHECK(ext.tceWeaponSwitchPending == 2 && ps.nextWeapon == TCE_WP_TH2);
	PM_FinishWeaponChange();
	CHECK(ps.weapon == TCE_WP_TH2 && !ext.tceWeaponSwitchPending);
	BG_TCEWeaponDefsRaw()[32].hasWeaponSwitch = 1;
	BG_TCEWeaponDefsRaw()[63].hasWeaponSwitch = 1;
	strcpy(gearDef.weaponSwitchFile[32], "alternate32");
	strcpy(gearDef.weaponSwitchFile[63], "alternate63");
	altWeaponDef[32].parsed = altWeaponDef[63].parsed = 1;
	altWeaponDef[32].maxclip = 32;
	altWeaponDef[63].maxclip = 63;
	switchMask = ((uint64_t)1 << 32) | ((uint64_t)1 << 63);
	CHECK(BG_TCEWeaponAlternate(switchMask, 32) && BG_TCEWeaponAlternate(switchMask, 63));
	CHECK(weaponDef[32].maxclip == 32 && weaponDef[63].maxclip == 63);
	tce_bgSwitchMask = NULL;
	puts("weapon sound movement contract passed");
	return 0;
}
