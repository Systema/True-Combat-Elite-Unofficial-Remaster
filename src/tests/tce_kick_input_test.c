#include "../cgame/cg_consolecmds.c"
#include "../cgame/cg_predict.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "kick input test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int currentCommand, sent, switchSent;
static char switchCommand[128];

qboolean trap_GetUserCmd(int commandNumber, usercmd_t *command)
{
	(void)commandNumber;
	memset(command, 0, sizeof(*command));
	command->serverTime = 5000;
	return qtrue;
}

int trap_GetCurrentCmdNumber(void)
{
	return currentCommand;
}

void trap_SendClientCommand(const char *command)
{
	if (!strcmp(command, "tce_kick\n"))
		++sent;
	else
	{
		Q_strncpyz(switchCommand, command, sizeof(switchCommand));
		++switchSent;
	}
}

int main(void)
{
	memset(&cg, 0, sizeof(cg));
	currentCommand = 100;
	CG_KickDown_f();
	CG_KickDown_f();
	CHECK(sent == 1 && cg.tceKickButtonDown);
	CHECK(!CG_TCEKickPressedForCommand(100));
	CHECK(CG_TCEKickPressedForCommand(101));
	CHECK(CG_TCEKickPressedForCommand(101));
	CHECK(!CG_TCEKickPressedForCommand(102));
	CG_KickUp_f();
	CHECK(!cg.tceKickButtonDown && CG_TCEKickPressedForCommand(101));
	currentCommand = 102;
	CG_KickDown_f();
	CHECK(sent == 2 && CG_TCEKickPressedForCommand(103));
	currentCommand = 100 + CMD_BACKUP;
	CG_KickUp_f();
	CG_KickDown_f();
	CHECK(sent == 3 && !CG_TCEKickPressedForCommand(101));
	CHECK(CG_TCEKickPressedForCommand(101 + CMD_BACKUP));
	{
		static snapshot_t snapshot;
		int sequence;
		cg.snap = &snapshot;
		snapshot.ps.stats[STAT_HEALTH] = 100;
		cg.predictedPlayerState.stats[STAT_HEALTH] = 100;
		CG_WeaponSwitch_f();
		CHECK(!switchSent);
		cg.tceSwitchSynchronized = qtrue;
		snapshot.ps.stats[STAT_TCE_FLAGS] = TCE_STAT_WARMUP_LOCK;
		CG_WeaponSwitch_f();
		CHECK(!switchSent && !cg.tceSwitchSequence);
		snapshot.ps.stats[STAT_TCE_FLAGS] = 0;
		cg.predictedPlayerState.pm_type = PM_FREEZE;
		CG_WeaponSwitch_f();
		CHECK(!switchSent && !cg.tceSwitchSequence);
		cg.predictedPlayerState.pm_type = PM_NORMAL;
		snapshot.ps.pm_flags = PMF_FOLLOW;
		CG_WeaponSwitch_f();
		CHECK(!switchSent && !cg.tceSwitchSequence);
		snapshot.ps.pm_flags = 0;
		CG_WeaponSwitch_f();
		CG_WeaponSwitch_f();
		CHECK(switchSent == 2 && !strcmp(switchCommand, "weaponswitch 2 5001"));
		sequence = 0;
		CHECK(!CG_TCESwitchImpulseForTime(&sequence, 5000));
		CHECK(CG_TCESwitchImpulseForTime(&sequence, 5001) && sequence == 1);
		CHECK(CG_TCESwitchImpulseForTime(&sequence, 5010) && sequence == 2);
		CHECK(!CG_TCESwitchImpulseForTime(&sequence, 5020));
		sequence = 0;
		CHECK(CG_TCESwitchImpulseForTime(&sequence, 5001) && sequence == 1);
		sequence = 1;
		CHECK(CG_TCESwitchImpulseForTime(&sequence, 5010) && sequence == 2);
	}
	puts("kick input contract passed");
	return 0;
}
