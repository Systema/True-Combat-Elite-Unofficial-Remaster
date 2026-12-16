#include "../game/tce_bg.h"
#include <stdio.h>
#include <strings.h>

#undef vsnprintf

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "custom reticle parser failed at %d: %s\n", __LINE__, #condition); \
		return 1; \
	} \
} while (0)

tce_weaponDef_t weaponDef[TCE_MAX_WEAPONS];
tce_weaponDef_t altWeaponDef[TCE_MAX_WEAPONS];
tce_gearDef_t gearDef;

static const char *sourceText;
static const char *cursor;
static int freedSources;

int trap_PC_LoadSource(const char *filename)
{
	(void)filename;
	cursor = sourceText;
	return 1;
}

int trap_PC_FreeSource(int handle)
{
	(void)handle;
	++freedSources;
	return 1;
}

int trap_PC_SourceFileAndLine(int handle, char *filename, int *line)
{
	(void)handle;
	strcpy(filename, "custom-reticle.specs");
	*line = 1;
	return 1;
}

int trap_PC_ReadToken(int handle, pc_token_t *token)
{
	size_t length = 0;
	(void)handle;
	memset(token, 0, sizeof(*token));
	while (*cursor && (unsigned char)*cursor <= ' ')
	{
		++cursor;
	}
	if (!*cursor)
	{
		return 0;
	}
	if (*cursor == '{' || *cursor == '}')
	{
		token->string[0] = *cursor++;
		token->string[1] = '\0';
		return 1;
	}
	while (*cursor && (unsigned char)*cursor > ' ' && *cursor != '{' && *cursor != '}')
	{
		if (length + 1 < sizeof(token->string))
		{
			token->string[length++] = *cursor;
		}
		++cursor;
	}
	token->string[length] = '\0';
	return 1;
}

int PC_String_ParseNoAlloc(int handle, char *value, size_t size)
{
	size_t length = 0;
	(void)handle;
	while (*cursor && (unsigned char)*cursor <= ' ')
	{
		++cursor;
	}
	if (*cursor == '"')
	{
		++cursor;
		while (*cursor && *cursor != '"')
		{
			if (length + 1 < size)
			{
				value[length++] = *cursor;
			}
			++cursor;
		}
		if (*cursor != '"')
		{
			return 0;
		}
		++cursor;
	}
	else
	{
		while (*cursor && (unsigned char)*cursor > ' ' && *cursor != '}' && *cursor != '{')
		{
			if (length + 1 < size)
			{
				value[length++] = *cursor;
			}
			++cursor;
		}
	}
	value[length] = '\0';
	return 1;
}

int PC_Int_Parse(int handle, int *value)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token))
	{
		return 0;
	}
	*value = atoi(token.string);
	return 1;
}

int PC_Float_Parse(int handle, float *value)
{
	pc_token_t token;
	if (!trap_PC_ReadToken(handle, &token))
	{
		return 0;
	}
	*value = (float)atof(token.string);
	return 1;
}

int Q_stricmp(const char *left, const char *right)
{
	return strcasecmp(left, right);
}

void QDECL Com_Printf(const char *format, ...)
{
	(void)format;
}

void QDECL Com_sprintf(char *buffer, int size, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vsnprintf(buffer, (size_t)size, format, args);
	va_end(args);
}

int Q_vsnprintf(char *buffer, int size, const char *format, va_list args)
{
	return vsnprintf(buffer, (size_t)size, format, args);
}

void BG_TCEWeaponDefViewReset(void) {}
int BG_InitializeWeaponDef(tce_weaponDef_t *definition) { (void)definition; return 1; }

int main(void)
{
	const int weapon = 4;

	sourceText = "weaponDef { ScopeReticleType 2 UseCustomReticleShader \"gfx/primary\" useScopeReticleShader 0 }";
	CHECK(BG_ParseWeaponDef("fixture", &weaponDef[weapon]));
	CHECK(!strcmp(tce_customReticleShader[weapon], "gfx/primary"));
	CHECK(weaponDef[weapon].scopeReticleType == 2);
	CHECK(weaponDef[weapon].useScopeReticleShader == 1);

	sourceText = "weaponDef { useCustomReticleShader \"gfx/alternate\" }";
	CHECK(BG_ParseWeaponDef("fixture", &altWeaponDef[weapon]));
	CHECK(!strcmp(tce_altCustomReticleShader[weapon], "gfx/alternate"));
	CHECK(altWeaponDef[weapon].useScopeReticleShader == 1);

	sourceText = "weaponDef { scopeReticleType 1 useScopeReticleShader 0 }";
	CHECK(BG_ParseWeaponDef("fixture", &weaponDef[weapon]));
	CHECK(tce_customReticleShader[weapon][0] == '\0');
	CHECK(weaponDef[weapon].scopeReticleType == 1);
	CHECK(weaponDef[weapon].useScopeReticleShader == 0);
	CHECK(freedSources == 3);
	puts("custom reticle parser and legacy integer behavior passed");
	return 0;
}
