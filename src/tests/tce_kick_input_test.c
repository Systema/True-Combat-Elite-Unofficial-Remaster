#include "../cgame/cg_consolecmds.c"
#include "../cgame/cg_predict.c"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "kick input test failed line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int currentCommand, sent;

int trap_GetCurrentCmdNumber(void)
{
	return currentCommand;
}

void trap_SendClientCommand(const char *command)
{
	if (strcmp(command, "tce_kick\n"))
		abort();
	++sent;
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
	puts("kick input contract passed");
	return 0;
}
