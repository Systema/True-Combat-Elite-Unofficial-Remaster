/*
 * name:		cg_weapons.c
 *
 * desc:		events and effects dealing with weapons
 *
*/

#include "cg_local.h"
#include "../game/tce_weapon_wall.h"
#include "../../compat/compat_vector.h"
#include "tce_lightgrid.h"
#include "tce_weapon_frames.h"
#include "tce_weapon_media.h"
#include "tce_weapon_offset.h"
#include "tce_weapon_position.h"
#include "tce_weapon_flash_color.h"
#include "tce_flash.h"
#include "../game/tce_numeric.h"
#include "tce_fragment_sound.h"
#include "tce_smoke_grenade.h"
#include "../game/tce_bg.h"
#include "../game/tce_trajectory.h"
#include "tce_weapon_effects.h"
#include "tce_eject_brass.h"
#include "tce_eject_request.h"
#include "tce_weapon_recoil.h"
#include "tce_weapon_cycle.h"
#include "tce_impact_particles.h"
#include "tce_mortar_precision.h"
#include "../game/bg_classes.h" // Line 30
#include "../game/tce_weapon_ids.h"
#define TCE_IS_HAND_GRENADE(w) ((w) == TCE_WP_G1 || (w) == TCE_WP_G2 || (w) == TCE_WP_G3 || \
                                (w) == TCE_WP_G4 || (w) == TCE_WP_G5 || (w) == TCE_WP_G6 || (w) == TCE_WP_G7) // Line 33


vec3_t ejectBrassCasingOrigin;

//----(SA)
// forward decs
static int getAltWeapon(int weapnum);
int getEquivWeapon(int weapnum);
int CG_WeaponIndex(int weapnum, int *bank, int *cycle);
static qboolean CG_WeaponHasAmmo(int i);
char       cg_fxflags;
extern int weapBanksMultiPlayer[MAX_WEAP_BANKS_MP][MAX_WEAPS_IN_BANK_MP]; // JPW NERVE moved to bg_misc.c so I can get a droplist
// jpw

//----(SA)	end

/* Weapon animation transitions are verified in tce_weapon_frames.c. */

//----(SA)	added

/*
==============
CG_SpearTrail
	simple bubble trail behind a missile
==============
*/
/*void CG_SpearTrail(centity_t *ent, const weaponInfo_t *wi )
{
	int		contents, lastContents;
	vec3_t	origin, lastPos;
	entityState_t	*es;

	es = &ent->currentState;
	BG_EvaluateTrajectory( &es->pos, cg.time, origin );
	contents = CG_PointContents( origin, -1 );

	BG_EvaluateTrajectory( &es->pos, ent->trailTime, lastPos );
	lastContents = CG_PointContents( lastPos, -1 );

	ent->trailTime = cg.time;

	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		if ( contents & lastContents & CONTENTS_WATER ) {
			CG_BubbleTrail( lastPos, origin, 1, 8 );
		}
	}
}*/




// Ridah, new trail effects









/*
==========================
CG_NailgunEjectBrass
==========================
*/
/*
// TTimo: defined but not used
static void CG_NailgunEjectBrass( centity_t *cent ) {
	localEntity_t	*smoke;
	vec3_t			origin;
	vec3_t			v[3];
	vec3_t			offset;
	vec3_t			xoffset;
	vec3_t			up;

	AnglesToAxis( cent->lerpAngles, v );

	offset[0] = 0;
	offset[1] = -12;
	offset[2] = 24;

	xoffset[0] = offset[0] * v[0][0] + offset[1] * v[1][0] + offset[2] * v[2][0];
	xoffset[1] = offset[0] * v[0][1] + offset[1] * v[1][1] + offset[2] * v[2][1];
	xoffset[2] = offset[0] * v[0][2] + offset[1] * v[1][2] + offset[2] * v[2][2];
	VectorAdd( cent->lerpOrigin, xoffset, origin );

	VectorSet( up, 0, 0, 64 );

	smoke = CG_SmokePuff( origin, up, 32, 1, 1, 1, 0.33f, 700, cg.time, 0, 0, cgs.media.smokePuffShader );
	// use the optimized local entity add
	smoke->leType = LE_SCALE_FADE;
}
*/

/*
==========================
CG_RailTrail
	SA: re-inserted this as a debug mechanism for bullets
==========================
*/
void CG_RailTrail2(clientInfo_t *ci, vec3_t start, vec3_t end, int highlighted)
{
	localEntity_t *le;
	refEntity_t   *re;

	le = CG_AllocLocalEntity();
	re = &le->refEntity;

	le->leType    = LE_FADE_RGB;
	le->startTime = cg.time;
#if defined(__linux__)
	le->endTime = TCE_TruncateNativeInteger((long double)cg.time + cg_railTrailTime.value);
	le->lifeRate = (float)(1.0L / TCE_SubInt32(le->endTime, le->startTime));
	re->shaderTime = (float)((long double)cg.time * .001f);
#else
	le->endTime   = (int)((double)cg.time + cg_railTrailTime.value);
	le->lifeRate  = 1.0 / (le->endTime - le->startTime);

	re->shaderTime   = (float)((double)(float)cg.time * 0.001f);
#endif
	re->reType       = RT_RAIL_CORE;
	re->customShader = cgs.media.railCoreShader;

	VectorCopy(start, re->origin);
	VectorCopy(end, re->oldorigin);

	le->color[0] = highlighted ? 0.0f : 1.0f;
	le->color[1] = highlighted ? 1.0f : 0.0f;
	le->color[2] = 0.0f;
	le->color[3] = 1.0f;

	AxisClear(re->axis);
}

//void CG_RailTrailBox( clientInfo_t *ci, vec3_t start, vec3_t end) {
/*
==============
CG_RailTrail
	modified so we could draw boxes for debugging as well
==============
*/
void CG_RailTrail(clientInfo_t *ci, vec3_t start, vec3_t end, int type, int highlighted)    //----(SA)	added 'type'
{
	vec3_t diff, v1, v2, v3, v4, v5, v6;
#if defined(__linux__)
	long double heldDiff[3];
#endif

	if (!type)  // just a line
	{
		CG_RailTrail2(ci, start, end, highlighted);
		return;
	}

	// type '1' (box)

#if defined(__linux__)
	{
		int axis;
		for (axis = 0; axis < 3; ++axis)
		{
			heldDiff[axis] = (long double)start[axis] - end[axis];
			diff[axis] = (float)heldDiff[axis];
		}
	}
#else
	VectorSubtract(start, end, diff);
#endif

	VectorCopy(start, v1);
	VectorCopy(start, v2);
	VectorCopy(start, v3);
#if defined(__linux__)
	v1[0] = (float)((long double)v1[0] - heldDiff[0]);
	v2[1] = (float)((long double)v2[1] - heldDiff[1]);
	v3[2] = (float)((long double)v3[2] - heldDiff[2]);
#else
	v1[0] -= diff[0];
	v2[1] -= diff[1];
	v3[2] -= diff[2];
#endif
	CG_RailTrail2(ci, start, v1, highlighted);
	CG_RailTrail2(ci, start, v2, highlighted);
	CG_RailTrail2(ci, start, v3, highlighted);

	VectorCopy(end, v4);
	VectorCopy(end, v5);
	VectorCopy(end, v6);
	v4[0] += diff[0];
	v5[1] += diff[1];
	v6[2] += diff[2];
	CG_RailTrail2(ci, end, v4, highlighted);
	CG_RailTrail2(ci, end, v5, highlighted);
	CG_RailTrail2(ci, end, v6, highlighted);

	CG_RailTrail2(ci, v2, v6, highlighted);
	CG_RailTrail2(ci, v6, v1, highlighted);
	CG_RailTrail2(ci, v1, v5, highlighted);

	CG_RailTrail2(ci, v2, v4, highlighted);
	CG_RailTrail2(ci, v4, v3, highlighted);
	CG_RailTrail2(ci, v3, v5, highlighted);

}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

/*
======================
CG_ParseWeaponConfig
	read information for weapon animations (first/length/fps)
======================
*/
static qboolean CG_ParseWeaponConfig(const char *filename, weaponInfo_t *wi)
{
	char         *text_p, *prev;
	int          len;
	int          i;
	float        fps;
	char         *token;
	qboolean     newfmt = qfalse;   //----(SA)
	char         text[20000];
	fileHandle_t f;

	// load the file
	len = trap_FS_FOpenFile(filename, &f, FS_READ);
	if (len <= 0)
	{
		return qfalse;
	}

	if (len >= sizeof(text) - 1)
	{
		CG_Printf("File %s too long\n", filename);
		return qfalse;
	}

	trap_FS_Read(text, len, f);
	text[len] = 0;
	trap_FS_FCloseFile(f);

	// parse the text
	text_p = text;

	// read optional parameters
	while (1)
	{
		prev  = text_p; // so we can unget
		token = COM_Parse(&text_p);
		if (!token)                         // get the variable
		{
			break;
		}
/*		if ( !Q_stricmp( token, "whatever_variable" ) ) {
			token = COM_Parse( &text_p );	// get the value
			if ( !token ) {
				break;
			}
			continue;
		}*/

		if (!Q_stricmp(token, "newfmt"))
		{
			newfmt = qtrue;
			continue;
		}

		// if it is a number, start parsing animations
		if (token[0] >= '0' && token[0] <= '9')
		{
			text_p = prev;  // unget the token
			break;
		}
		Com_Printf("unknown token in weapon cfg '%s' is %s\n", token, filename);
	}


	for ( i = 0 ; i < MAX_WP_ANIMATIONS  ; i++ )
	{

		token = COM_Parse(&text_p);     // first frame
		if (!token)
		{
			break;
		}
		wi->weapAnimations[i].firstFrame = atoi(token);

		token = COM_Parse(&text_p);     // length
		if (!token)
		{
			break;
		}
		wi->weapAnimations[i].numFrames = atoi(token);

		token = COM_Parse(&text_p);     // fps
		if (!token)
		{
			break;
		}
		fps = atof(token);
		if (fps == 0)
		{
			fps = 1;
		}

		wi->weapAnimations[i].frameLerp   = 1000 / fps;
		wi->weapAnimations[i].initialLerp = 1000 / fps;

		token = COM_Parse(&text_p);     // looping frames
		if (!token)
		{
			break;
		}
		wi->weapAnimations[i].loopFrames = atoi(token);
		if (wi->weapAnimations[i].loopFrames > wi->weapAnimations[i].numFrames)
		{
			wi->weapAnimations[i].loopFrames = wi->weapAnimations[i].numFrames;
		}
		else if (wi->weapAnimations[i].loopFrames < 0)
		{
			wi->weapAnimations[i].loopFrames = 0;
		}


		// store animation/draw bits in '.moveSpeed'

		wi->weapAnimations[i].moveSpeed = 0;

		if (newfmt)
		{
			token = COM_Parse(&text_p);     // barrel anim bits
			if (!token)
			{
				break;
			}
			wi->weapAnimations[i].moveSpeed = atoi(token);

			token = COM_Parse(&text_p);     // animated weapon
			if (!token)
			{
				break;
			}
			if (atoi(token))
			{
				wi->weapAnimations[i].moveSpeed |= (1 << W_MAX_PARTS);    // set the bit one higher than can be set by the barrel bits

			}
			token = COM_Parse(&text_p);     // barrel hide bits (so objects can be flagged to not be drawn during all sequences (a reloading hand that comes in from off screen for that one animation for example)
			if (!token)
			{
				break;
			}
			wi->weapAnimations[i].moveSpeed |= ((atoi(token)) << 8); // use 2nd byte for draw bits
		}

	}

	if (i != MAX_WP_ANIMATIONS)
	{
		CG_Printf("Error parsing weapon animation file: %s", filename);
		return qfalse;
	}


	return qtrue;
}


static qboolean CG_RW_ParseError(int handle, char *format, ...)
{
	int         line;
	char        filename[128];
	va_list     argptr;
	static char string[4096];

	va_start(argptr, format);
	Q_vsnprintf(string, sizeof(string), format, argptr);
	va_end(argptr);

	filename[0] = '\0';
	line        = 0;
	trap_PC_SourceFileAndLine(handle, filename, &line);

	Com_Printf(S_COLOR_RED "ERROR: %s, line %d: %s\n", filename, line, string);

	trap_PC_FreeSource(handle);

	return qfalse;
}

static qboolean CG_RW_ParseWeaponLinkPart(int handle, weaponInfo_t *weaponInfo, modelViewType_t viewType)
{
	pc_token_t  token;
	char        filename[MAX_QPATH];
	int         part;
	partModel_t *partModel;

	if (!PC_Int_Parse(handle, &part))
	{
		return CG_RW_ParseError(handle, "expected part index");
	}

	if (part < 0 || part >= W_MAX_PARTS)
	{
		return CG_RW_ParseError(handle, "part index out of bounds");
	}

	partModel = &weaponInfo->partModels[viewType][part];

	memset(partModel, 0, sizeof(*partModel));

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return CG_RW_ParseError(handle, "expected '{'");
	}

	while (1)
	{
		if (!trap_PC_ReadToken(handle, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (!Q_stricmp(token.string, "tag"))
		{
			if (!PC_String_ParseNoAlloc(handle, partModel->tagName, sizeof(partModel->tagName)))
			{
				return CG_RW_ParseError(handle, "expected tag name");
			}
		}
		else if (!Q_stricmp(token.string, "model"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected model filename");
			}
			else
			{
				partModel->model = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "skin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				partModel->skin[0] = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "axisSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				partModel->skin[TEAM_AXIS] = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "alliedSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				partModel->skin[TEAM_ALLIES] = trap_R_RegisterSkin(filename);
			}
		}
		else
		{
			return CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}

	return qtrue;
}

static qboolean CG_RW_ParseWeaponLink(int handle, weaponInfo_t *weaponInfo, modelViewType_t viewType)
{
	pc_token_t token;

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return CG_RW_ParseError(handle, "expected '{'");
	}

	while (1)
	{
		if (!trap_PC_ReadToken(handle, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (!Q_stricmp(token.string, "part"))
		{
			if (!CG_RW_ParseWeaponLinkPart(handle, weaponInfo, viewType))
			{
				return qfalse;
			}
		}
		else
		{
			return CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}

	return qtrue;
}

static qboolean CG_RW_ParseViewType(int handle, weaponInfo_t *weaponInfo, modelViewType_t viewType)
{
	pc_token_t token;
	char       filename[MAX_QPATH];

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return CG_RW_ParseError(handle, "expected '{'");
	}

	while (1)
	{
		if (!trap_PC_ReadToken(handle, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (!Q_stricmp(token.string, "model"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected model filename");
			}
			else
			{
				weaponInfo->weaponModel[viewType].model = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "skin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				weaponInfo->weaponModel[viewType].skin[0] = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "axisSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				weaponInfo->weaponModel[viewType].skin[TEAM_AXIS] = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "alliedSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				weaponInfo->weaponModel[viewType].skin[TEAM_ALLIES] = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "flashModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected flashModel filename");
			}
			else
			{
				weaponInfo->flashModel[viewType] = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "weaponLink"))
		{
			if (!CG_RW_ParseWeaponLink(handle, weaponInfo, viewType))
			{
				return qfalse;
			}
		}
		else
		{
			return CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}

	return qtrue;
}

static qboolean CG_RW_ParseModModel(int handle, weaponInfo_t *weaponInfo)
{
	char filename[MAX_QPATH];
	int  mod;

	if (!PC_Int_Parse(handle, &mod))
	{
		return CG_RW_ParseError(handle, "expected mod index");
	}

	if (mod < 0 || mod >= 6)
	{
		return CG_RW_ParseError(handle, "mod index out of bounds");
	}

	if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
	{
		return CG_RW_ParseError(handle, "expected model filename");
	}
	else
	{
		weaponInfo->modModels[mod] = trap_R_RegisterModel(filename);
		if (!weaponInfo->modModels[mod])
		{
			// maybe it's a shader
			weaponInfo->modModels[mod] = trap_R_RegisterShader(filename);
		}
	}

	return qtrue;
}

static qboolean CG_RW_ParseClient(int handle, weaponInfo_t *weaponInfo)
{
	pc_token_t token;
	char       filename[MAX_QPATH];
	int        i;

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return CG_RW_ParseError(handle, "expected '{'");
	}

	while (1)
	{
		if (!trap_PC_ReadToken(handle, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (!Q_stricmp(token.string, "standModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected standModel filename");
			}
			else
			{
				weaponInfo->standModel = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "droppedAnglesHack"))
		{
			weaponInfo->droppedAnglesHack = qtrue;
		}
		else if (!Q_stricmp(token.string, "pickupModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected pickupModel filename");
			}
			else
			{
				weaponInfo->weaponModel[W_PU_MODEL].model = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "pickupSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected pickupSound filename");
			}
			else
			{
				//weaponInfo->pickupSound = trap_S_RegisterSound( filename, qfalse );
			}
		}
		else if (!Q_stricmp(token.string, "weaponConfig"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected weaponConfig filename");
			}
			else
			{
				if (!CG_ParseWeaponConfig(filename, weaponInfo))
				{
//					CG_Error( "Couldn't register weapon %i (failed to parse %s)", weaponNum, filename );
				}
			}
		}
		else if (!Q_stricmp(token.string, "handsModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected handsModel filename");
			}
			else
			{
				weaponInfo->handsModel = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "flashDlightColor"))
		{
			if (!PC_Vec_Parse(handle, &weaponInfo->flashDlightColor))
			{
				return CG_RW_ParseError(handle, "expected flashDlightColor as r g b");
			}
		}
		else if (!Q_stricmp(token.string, "flashSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected flashSound filename");
			}
			else
			{
				for ( i = 0; i < 4; i++ )
				{
					if (!weaponInfo->flashSound[i])
					{
						weaponInfo->flashSound[i] = trap_S_RegisterSound(filename, qfalse);
						break;
					}
				}
				if (i == 4)
				{
					CG_Printf(S_COLOR_YELLOW "WARNING: only up to 4 flashSounds supported per weapon\n");
				}
			}
		}
		else if (!Q_stricmp(token.string, "flashEchoSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected flashEchoSound filename");
			}
			else
			{
				for ( i = 0; i < 4; i++ )
				{
					if (!weaponInfo->flashEchoSound[i])
					{
						weaponInfo->flashEchoSound[i] = trap_S_RegisterSound(filename, qfalse);
						break;
					}
				}
				if (i == 4)
				{
					CG_Printf(S_COLOR_YELLOW "WARNING: only up to 4 flashEchoSounds supported per weapon\n");
				}
			}
		}
		else if (!Q_stricmp(token.string, "lastShotSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected lastShotSound filename");
			}
			else
			{
				for ( i = 0; i < 4; i++ )
				{
					if (!weaponInfo->lastShotSound[i])
					{
						weaponInfo->lastShotSound[i] = trap_S_RegisterSound(filename, qfalse);
						break;
					}
				}
				if (i == 4)
				{
					CG_Printf(S_COLOR_YELLOW "WARNING: only up to 4 lastShotSound supported per weapon\n");
				}
			}
		}
		else if (!Q_stricmp(token.string, "readySound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected readySound filename");
			}
			else
			{
				weaponInfo->readySound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "firingSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected firingSound filename");
			}
			else
			{
				weaponInfo->firingSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "overheatSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected overheatSound filename");
			}
			else
			{
				weaponInfo->overheatSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "reloadSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected reloadSound filename");
			}
			else
			{
				weaponInfo->reloadSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "reloadFastSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected reloadFastSound filename");
			}
			else
			{
				weaponInfo->reloadFastSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "spinupSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected spinupSound filename");
			}
			else
			{
				weaponInfo->spinupSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "spindownSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected spindownSound filename");
			}
			else
			{
				weaponInfo->spindownSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "switchSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected switchSound filename");
			}
			else
			{
				weaponInfo->switchSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "weaponIcon"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected weaponIcon filename");
			}
			else
			{
				weaponInfo->weaponIcon[0] = trap_R_RegisterShader(filename);
			}
		}
		else if (!Q_stricmp(token.string, "weaponSelectedIcon"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected weaponSelectedIcon filename");
			}
			else
			{
				weaponInfo->weaponIcon[1] = trap_R_RegisterShader(filename);
			}
			/*} else if( !Q_stricmp( token.string, "ammoIcon" ) ) {
			    if( !PC_String_ParseNoAlloc( handle, filename, sizeof(filename) ) ) {
					return CG_RW_ParseError( handle, "expected ammoIcon filename" );
			    } else {
					weaponInfo->ammoIcon = trap_R_RegisterShader( filename );
			    }*/
		}
		else if (!Q_stricmp(token.string, "missileModel"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected missileModel filename");
			}
			else
			{
				weaponInfo->missileModel = trap_R_RegisterModel(filename);
			}
		}
		else if (!Q_stricmp(token.string, "missileAlliedSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				weaponInfo->missileAlliedSkin = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "missileAxisSkin"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected skin filename");
			}
			else
			{
				weaponInfo->missileAxisSkin = trap_R_RegisterSkin(filename);
			}
		}
		else if (!Q_stricmp(token.string, "missileSound"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected missileSound filename");
			}
			else
			{
				weaponInfo->missileSound = trap_S_RegisterSound(filename, qfalse);
			}
		}
		else if (!Q_stricmp(token.string, "missileTrailFunc"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected missileTrailFunc");
			}
			else
			{
				if (!Q_stricmp(filename, "GrenadeTrail"))
				{
					weaponInfo->missileTrailFunc = TCE_CG_GrenadeTrail;
				}
				else if (!Q_stricmp(filename, "RocketTrail"))
				{
					weaponInfo->missileTrailFunc = CG_RocketTrail;
				}
				else if (!Q_stricmp(filename, "PyroSmokeTrail"))
				{
					weaponInfo->missileTrailFunc = CG_PyroSmokeTrail;
				}
				else if (!Q_stricmp(filename, "DynamiteTrail"))
				{
					weaponInfo->missileTrailFunc = TCE_CG_DynamiteTrail;
				}
			}
		}
		else if (!Q_stricmp(token.string, "missileDlight"))
		{
			if (!PC_Float_Parse(handle, &weaponInfo->missileDlight))
			{
				return CG_RW_ParseError(handle, "expected missileDlight value");
			}
		}
		else if (!Q_stricmp(token.string, "missileDlightColor"))
		{
			if (!PC_Vec_Parse(handle, &weaponInfo->missileDlightColor))
			{
				return CG_RW_ParseError(handle, "expected missileDlightColor as r g b");
			}
		}
		else if (!Q_stricmp(token.string, "ejectBrassFunc"))
		{
			if (!PC_String_ParseNoAlloc(handle, filename, sizeof(filename)))
			{
				return CG_RW_ParseError(handle, "expected ejectBrassFunc");
			}
			else
			{
				if (!Q_stricmp(filename, "MachineGunEjectBrass"))
				{
					weaponInfo->ejectBrassFunc = CG_MachineGunEjectBrass;
				}
				else if (!Q_stricmp(filename, "PanzerFaustEjectBrass"))
				{
					weaponInfo->ejectBrassFunc = CG_PanzerFaustEjectBrass;
				}
			}
		}
		else if (!Q_stricmp(token.string, "modModel"))
		{
			if (!CG_RW_ParseModModel(handle, weaponInfo))
			{
				return qfalse;
			}
		}
		else if (!Q_stricmp(token.string, "firstPerson"))
		{
			if (!CG_RW_ParseViewType(handle, weaponInfo, W_FP_MODEL))
			{
				return qfalse;
			}
		}
		else if (!Q_stricmp(token.string, "thirdPerson"))
		{
			if (!CG_RW_ParseViewType(handle, weaponInfo, W_TP_MODEL))
			{
				return qfalse;
			}
		}
		else
		{
			return CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}

	return qtrue;
}

static qboolean CG_RegisterWeaponFromWeaponFile(const char *filename, weaponInfo_t *weaponInfo)
{
	pc_token_t token;
	int        handle;

	handle = trap_PC_LoadSource(filename);

	if (!handle)
	{
		return qfalse;
	}

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "weaponDef"))
	{
		return CG_RW_ParseError(handle, "expected 'weaponDef'");
	}

	if (!trap_PC_ReadToken(handle, &token) || Q_stricmp(token.string, "{"))
	{
		return CG_RW_ParseError(handle, "expected '{'");
	}

	while (1)
	{
		if (!trap_PC_ReadToken(handle, &token))
		{
			break;
		}

		if (token.string[0] == '}')
		{
			break;
		}

		if (!Q_stricmp(token.string, "client"))
		{
			if (!CG_RW_ParseClient(handle, weaponInfo))
			{
				return qfalse;
			}
		}
		else
		{
			return CG_RW_ParseError(handle, "unknown token '%s'", token.string);
		}
	}

	trap_PC_FreeSource(handle);

	return qtrue;
}

/*
=================
CG_RegisterWeapon
=================
*/
/* SDK media projection: TC files are the single asset source. The original
 * renderer's portal scopes, tactical parts and sleeve override remain separate. */
static weaponInfo_t tce_cg_altWeaponProjection[TCE_MAX_WEAPONS];

static qboolean CG_TCEFirstPersonAlternate(int weapon)
{
	return (unsigned)weapon < TCE_MAX_WEAPONS &&
	       BG_TCEWeaponAlternate(cg.tceSwitchPredictedMask, weapon) &&
	       tce_cg_altWeapons[weapon].registered && tce_cg_altWeaponProjection[weapon].registered;
}

static tce_weaponInfo_t *CG_TCEFirstPersonMedia(int weapon)
{
	return CG_TCEFirstPersonAlternate(weapon) ? &tce_cg_altWeapons[weapon] : &tce_cg_weapons[weapon];
}

static void CG_TCEWeaponProfileOffsets(int weapon, qboolean alternate, vec3_t view, vec3_t aim)
{
	const tce_weaponInfo_t *media = alternate ? &tce_cg_altWeapons[weapon] : &tce_cg_weapons[weapon];
	vec3_t duckOffset;
	float blend = 0.f;
	int elapsed = TCE_SubInt32(cg.time, cg.tceDuckOffsetTime);
	int axis;
	if (elapsed < 0)
		elapsed = 0;
	if (cg.tceDuckOffsetTime == 0)
		blend = (cg.predictedPlayerState.eFlags & EF_DUCK_TIER) ? 1.f : 0.f;
	else if (elapsed >= 250)
		blend = cg.tceDuckOffsetTo;
	else if (elapsed > 0)
		blend = cg.tceDuckOffsetFrom + (cg.tceDuckOffsetTo - cg.tceDuckOffsetFrom) * (elapsed * .004f);
	if (alternate && tce_cg_hasAltGunViewOffsetDuck[weapon])
		VectorCopy(tce_cg_altGunViewOffsetDuck[weapon], duckOffset);
	else if (alternate)
		VectorCopy(media->gunViewOffset, duckOffset);
	else
		TCE_CG_GetGunViewOffsetDuck(weapon, media->gunViewOffset, duckOffset);
	for (axis = 0; axis < 3; ++axis)
		view[axis] = media->gunViewOffset[axis] + (duckOffset[axis] - media->gunViewOffset[axis]) * blend;
	if (cg.predictedPlayerState.eFlags & EF_DUCK_TIER)
		VectorClear(aim);
	else
		VectorCopy(media->gunViewAimOffset, aim);
}

static void CG_TCEBlendWeaponOffsets(vec3_t view, vec3_t aim)
{
	int elapsed, i;
	float fraction;
	if (!cg.weaponSwitchTransActive)
		return;
	elapsed = TCE_SubInt32(cg.time, cg.weaponSwitchTransStartTime);
	if (elapsed >= cg.weaponSwitchTransDuration)
	{
		cg.weaponSwitchTransActive = qfalse;
		return;
	}
	fraction = elapsed > 0 ? (float)elapsed / (float)cg.weaponSwitchTransDuration : 0.f;
	fraction = fraction * fraction * (3.f - 2.f * fraction);
	for (i = 0; i < 3; ++i)
	{
		view[i] = cg.weaponSwitchFromViewOffset[i] + fraction * (view[i] - cg.weaponSwitchFromViewOffset[i]);
		aim[i] = cg.weaponSwitchFromAimOffset[i] + fraction * (aim[i] - cg.weaponSwitchFromAimOffset[i]);
	}
}

void CG_TCEWeaponSwitchTransitionEvent(int weapon)
{
	playerState_t *ps = &cg.predictedPlayerState;
	int target = ps->weapon, source = cg.tceWeaponTransitionWeapon, duration;
	qboolean alternate;
	const tce_weaponDef_t *sourceDef, *targetDef;
	if (!cg.tceWeaponTransitionValid || weapon <= 0 || weapon >= TCE_MAX_WEAPONS ||
	    source <= 0 || source >= TCE_MAX_WEAPONS ||
	    target <= 0 || target >= TCE_MAX_WEAPONS)
		return;
	alternate = CG_TCEFirstPersonAlternate(target);
	sourceDef = cg.tceWeaponTransitionAlternate ? &altWeaponDef[source] : &weaponDef[source];
	targetDef = alternate ? &altWeaponDef[target] : &weaponDef[target];
	duration = targetDef->weaponSwitchTransition > 0 ? targetDef->weaponSwitchTransition :
	           sourceDef->weaponSwitchTransition;
	cg.weaponSwitchTransActive = duration > 0;
	if (cg.weaponSwitchTransActive)
	{
		VectorCopy(cg.tceWeaponTransitionViewOffset, cg.weaponSwitchFromViewOffset);
		VectorCopy(cg.tceWeaponTransitionAimOffset, cg.weaponSwitchFromAimOffset);
		cg.weaponSwitchTransStartTime = cg.time;
		cg.weaponSwitchTransDuration = duration;
		cg.weaponSwitchTransWeapon = target;
		cg.weaponSwitchTransAlternate = alternate;
	}
	cg.tceWeaponTransitionPendingSource = 0;
	cg.tceWeaponTransitionPendingTarget = 0;
	if ((ps->weaponstate == WEAPON_DROPPING || ps->weaponstate == WEAPON_DROPPING_TORELOAD) &&
	    target == source && alternate == cg.tceWeaponTransitionAlternate && weapon == source)
	{
		int pending = gearDef.weaponSwitchID[weapon][0] ?
		              BG_WeapIDToWeaponNum(gearDef.weaponSwitchID[weapon]) : weapon;
		if (pending > 0 && pending < TCE_MAX_WEAPONS && ps->nextWeapon == pending)
		{
			cg.tceWeaponTransitionPendingSource = source;
			cg.tceWeaponTransitionPendingTarget = pending;
		}
	}
}

void CG_TCEUpdateWeaponTransition(void)
{
	playerState_t *ps = &cg.predictedPlayerState;
	int weapon = ps->weapon;
	qboolean alternate, dropping;
	vec3_t view, aim;
	if (!cg.snap || (cg.snap->ps.pm_flags & PMF_FOLLOW) ||
	    ps->pm_type == PM_DEAD || ps->pm_type == PM_SPECTATOR ||
	    ps->pm_type == PM_INTERMISSION || ps->stats[STAT_HEALTH] <= 0 ||
	    ps->persistant[PERS_TEAM] == TEAM_SPECTATOR ||
	    weapon <= 0 || weapon >= TCE_MAX_WEAPONS)
	{
		cg.tceWeaponTransitionValid = qfalse;
		cg.tceWeaponTransitionPendingSource = 0;
		cg.tceWeaponTransitionPendingTarget = 0;
		cg.weaponSwitchTransActive = qfalse;
		return;
	}
	alternate = CG_TCEFirstPersonAlternate(weapon);
	dropping = ps->weaponstate == WEAPON_DROPPING || ps->weaponstate == WEAPON_DROPPING_TORELOAD;
	if (cg.tceWeaponTransitionValid &&
	    (weapon != cg.tceWeaponTransitionWeapon || alternate != cg.tceWeaponTransitionAlternate))
	{
		/* Non-instant switches emit their event before the drop completes. */
		if (cg.tceWeaponTransitionPendingSource == cg.tceWeaponTransitionWeapon &&
		    cg.tceWeaponTransitionPendingTarget == weapon)
			CG_TCEWeaponSwitchTransitionEvent(cg.tceWeaponTransitionPendingSource);
		else if (cg.weaponSwitchTransWeapon != weapon || cg.weaponSwitchTransAlternate != alternate)
			cg.weaponSwitchTransActive = qfalse;
		cg.tceWeaponTransitionPendingSource = 0;
		cg.tceWeaponTransitionPendingTarget = 0;
	}
	else if (dropping && ps->nextWeapon != weapon &&
	         (!cg.tceWeaponTransitionPendingSource ||
	          ps->nextWeapon != cg.tceWeaponTransitionPendingTarget))
	{
		cg.weaponSwitchTransActive = qfalse;
		cg.tceWeaponTransitionPendingSource = 0;
		cg.tceWeaponTransitionPendingTarget = 0;
	}
	else if (!dropping)
	{
		cg.tceWeaponTransitionPendingSource = 0;
		cg.tceWeaponTransitionPendingTarget = 0;
	}
	cg.tceWeaponTransitionValid = qtrue;
	cg.tceWeaponTransitionWeapon = weapon;
	cg.tceWeaponTransitionAlternate = alternate;
	CG_TCEWeaponProfileOffsets(weapon, alternate, view, aim);
	CG_TCEBlendWeaponOffsets(view, aim);
	VectorCopy(view, cg.tceWeaponTransitionViewOffset);
	VectorCopy(aim, cg.tceWeaponTransitionAimOffset);
}

const char *CG_TCEWeaponShortName(int weapon)
{
	if ((unsigned)weapon >= TCE_MAX_WEAPONS)
		return "";
	if (cg.snap && !(cg.snap->ps.pm_flags & PMF_FOLLOW) &&
	    BG_TCEWeaponAlternate(cg.tceSwitchPredictedMask, weapon) &&
	    tce_cg_altWeapons[weapon].registered && tce_cg_altWeapons[weapon].deployMenuShortName[0])
		return tce_cg_altWeapons[weapon].deployMenuShortName;
	return tce_cg_weapons[weapon].deployMenuShortName;
}

void CG_TCEPredictedWeaponForm(entityState_t *state)
{
	qboolean alternate;
	if ((cg.snap->ps.pm_flags & PMF_FOLLOW) && (unsigned)state->clientNum < MAX_CLIENTS)
	{
		centity_t *cent = &cg_entities[state->clientNum];
		alternate = cent->currentValid && cent->currentState.weapon == state->weapon &&
		            (cent->currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM);
	}
	else if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		alternate = qfalse;
	}
	else
	{
		alternate = BG_TCEWeaponAlternate(cg.tceSwitchPredictedMask, state->weapon);
	}
	state->effect1Time &= ~TCE_ES_ALT_WEAPON_FORM;
	if (alternate)
		state->effect1Time |= TCE_ES_ALT_WEAPON_FORM;
}

void CG_RegisterWeapon(int weaponNum, qboolean force)
{
	weaponInfo_t *w;
	TCE_CG_RegisterWeapon(weaponNum, force);
	if (weaponNum <= 0 || weaponNum >= TCE_MAX_WEAPONS)
	{
		return;
	}
	w = &cg_weapons[weaponNum]; if (w->registered && !force)
	{
		return;
	}
	TCE_CG_ProjectWeaponMedia(w, &tce_cg_weapons[weaponNum]);
	memset(&tce_cg_altWeaponProjection[weaponNum], 0, sizeof(tce_cg_altWeaponProjection[weaponNum]));
	if (tce_cg_altWeapons[weaponNum].registered)
		TCE_CG_ProjectWeaponMedia(&tce_cg_altWeaponProjection[weaponNum], &tce_cg_altWeapons[weaponNum]);
}

/*
========================================================================================

VIEW WEAPON

========================================================================================
*/


//
// weapon animations
//

/* SDK weapon-ID adapter; animation behavior is the verified TC:E core. */
static void CG_WeaponAnimation(playerState_t *ps, weaponInfo_t *weapon,
                               int *oldFrame, int *frame, float *backlerp)
{
	lerpFrame_t *lf            = &cg.predictedPlayerEntity.pe.weap;
	int         raiseAnimation = -1;
	if (!cg_noPlayerAnims.integer && cg_animSpeed.integer && lf->animation &&
	    ps->weapAnim != lf->animationNumber)
	{
		raiseAnimation = PM_RaiseAnimForWeapon(cg.snap->ps.nextWeapon);
	}
	TCE_CG_WeaponAnimation(ps->weapAnim, weapon->weapAnimations,
	                       oldFrame, frame, backlerp, raiseAnimation);
}

////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////


// (SA) it wasn't used anyway


/*
==============
CG_CalculateWeaponPosition
==============
*/
static void CG_WeaponWallAvoidance(vec3_t origin, vec3_t angles, int weapon)
{
    static const vec3_t standDuckDefaultOffset = { -4.f, 4.f, -9.f };
    static const vec3_t standDuckDefaultAngle = { -8.f, 4.f, -2.f };
    static const vec3_t crouchDuckDefaultOffset = { 7.f, -5.f, -25.f };
    static const vec3_t crouchDuckDefaultAngle = { -12.f, -5.f, 3.f };
    float amount, tracedAmount;
    float coverLift = 0.f;
    vec3_t forward, right, up;
    vec3_t aimAngles;
    trace_t wallHit;
    int hitFound = 0;
    const tce_weaponInfo_t *media;
    const tce_weaponCollisionPose_t *stancePose = NULL;
    const vec3_t *rotationOffset, *rotationOffsetAngle, *reloadOffset, *reloadOffsetAngle;
    qboolean hasRotationOffset, hasRotationOffsetAngle, hasReloadOffset, hasReloadOffsetAngle;
    qboolean prone, crouched, duckTier, standDuck, crouchDuck, reloading;
    float reloadBlend, collisionBlend, reloadPoseBlend;
    if (cg.renderingThirdPerson || (!cgs.tceWeaponWallAvoidance && !cg.tceWallSlamCollisionLock) ||
        !TCE_WeaponWallFirearm(weapon)) return;
	media = weapon >= 0 && weapon < TCE_MAX_WEAPONS ? CG_TCEFirstPersonMedia(weapon) : NULL;
    VectorCopy(cg.predictedPlayerState.viewangles, aimAngles);
    aimAngles[ROLL] = 0.f;
    AngleVectors(aimAngles, forward, right, up);
    tracedAmount = TCE_WeaponWallTraceFan(&cg.predictedPlayerState, aimAngles, 0, CG_Trace,
                                          &wallHit, NULL, &hitFound, &coverLift);
    if (cg.tceWallSlamCollisionLock && tracedAmount < .2f)
        cg.tceWallSlamCollisionLock = qfalse;
    if (cg.tceWallSlamCollisionLock)
        cg.pmext.tceWeaponWallAmount = 1.f;
    amount = cg.pmext.tceWeaponWallAmount;
    if (amount < 0.f) amount = 0.f;
    if (amount > 1.f) amount = 1.f;
    prone = !cg.tceWallSlamCollisionLock && (cg.predictedPlayerState.eFlags & EF_PRONE) != 0;
    crouched = !prone && (cg.tceWallSlamCollisionLock ||
                           (cg.predictedPlayerState.pm_flags & PMF_DUCKED) != 0);
    duckTier = cg.tceWallSlamCollisionLock || (cg.predictedPlayerState.eFlags & EF_DUCK_TIER) != 0;
    standDuck = !prone && !crouched && duckTier;
    crouchDuck = !prone && crouched && duckTier;
    reloading = !cg.tceWallSlamCollisionLock &&
                (cg.predictedPlayerState.weaponstate == WEAPON_RELOADING ||
                 cg.predictedPlayerState.weaponstate == WEAPON_TCE_RELOAD_START ||
                 cg.predictedPlayerState.weaponstate == WEAPON_TCE_RELOAD_END);
    if (!reloading && coverLift > 0.f)
    {
        VectorMA(origin, coverLift, up, origin);
    }
    if (!cg.tceWeaponReloadCollisionStateKnown)
    {
        cg.tceWeaponReloadCollisionBlend = 0.f;
        cg.tceWeaponReloadCollisionLastTime = cg.time;
        cg.tceWeaponReloadCollisionStateKnown = qtrue;
    }
    else
    {
        int elapsed = cg.time - cg.tceWeaponReloadCollisionLastTime;
        float step;
        if (elapsed < 0) elapsed = 0;
        if (elapsed > 50) elapsed = 50;
        cg.tceWeaponReloadCollisionLastTime = cg.time;
        step = (float)elapsed / 130.f;
        if (reloading && amount > 0.f)
        {
            cg.tceWeaponReloadCollisionBlend += step;
            if (cg.tceWeaponReloadCollisionBlend > 1.f) cg.tceWeaponReloadCollisionBlend = 1.f;
        }
        else
        {
            cg.tceWeaponReloadCollisionBlend -= step;
            if (cg.tceWeaponReloadCollisionBlend < 0.f) cg.tceWeaponReloadCollisionBlend = 0.f;
        }
    }
    reloadBlend = cg.tceWeaponReloadCollisionBlend;
    rotationOffset = NULL;
    rotationOffsetAngle = NULL;
    reloadOffset = NULL;
    reloadOffsetAngle = NULL;
    hasRotationOffset = hasRotationOffsetAngle = hasReloadOffset = hasReloadOffsetAngle = qfalse;
    if (media)
    {
        if (prone)
        {
            rotationOffset = &media->proneRotationCollisionOffset;
            rotationOffsetAngle = &media->proneRotationCollisionOffsetAngle;
            reloadOffset = &media->proneCollisionReloadOffset;
            reloadOffsetAngle = &media->proneCollisionReloadOffsetAngle;
            hasRotationOffset = media->hasProneRotationCollisionOffset;
            hasRotationOffsetAngle = media->hasProneRotationCollisionOffsetAngle;
            hasReloadOffset = media->hasProneCollisionReloadOffset;
            hasReloadOffsetAngle = media->hasProneCollisionReloadOffsetAngle;
        }
        else if (crouchDuck)
        {
			stancePose = CG_TCEFirstPersonAlternate(weapon) ? &tce_cg_altCrouchDuckCollisionPose[weapon] :
						 &tce_cg_crouchDuckCollisionPose[weapon];
            rotationOffset = &media->crouchRotationCollisionOffset;
            rotationOffsetAngle = &media->crouchRotationCollisionOffsetAngle;
            reloadOffset = &media->crouchCollisionReloadOffset;
            reloadOffsetAngle = &media->crouchCollisionReloadOffsetAngle;
            hasRotationOffset = media->hasCrouchRotationCollisionOffset;
            hasRotationOffsetAngle = media->hasCrouchRotationCollisionOffsetAngle;
            hasReloadOffset = media->hasCrouchCollisionReloadOffset;
            hasReloadOffsetAngle = media->hasCrouchCollisionReloadOffsetAngle;
        }
        else if (crouched)
        {
            rotationOffset = &media->crouchRotationCollisionOffset;
            rotationOffsetAngle = &media->crouchRotationCollisionOffsetAngle;
            reloadOffset = &media->crouchCollisionReloadOffset;
            reloadOffsetAngle = &media->crouchCollisionReloadOffsetAngle;
            hasRotationOffset = media->hasCrouchRotationCollisionOffset;
            hasRotationOffsetAngle = media->hasCrouchRotationCollisionOffsetAngle;
            hasReloadOffset = media->hasCrouchCollisionReloadOffset;
            hasReloadOffsetAngle = media->hasCrouchCollisionReloadOffsetAngle;
        }
        else if (standDuck)
        {
			stancePose = CG_TCEFirstPersonAlternate(weapon) ? &tce_cg_altStandDuckCollisionPose[weapon] :
						 &tce_cg_standDuckCollisionPose[weapon];
            rotationOffset = &media->standRotationCollisionOffset;
            rotationOffsetAngle = &media->standRotationCollisionOffsetAngle;
            reloadOffset = &media->standCollisionReloadOffset;
            reloadOffsetAngle = &media->standCollisionReloadOffsetAngle;
            hasRotationOffset = media->hasStandRotationCollisionOffset;
            hasRotationOffsetAngle = media->hasStandRotationCollisionOffsetAngle;
            hasReloadOffset = media->hasStandCollisionReloadOffset;
            hasReloadOffsetAngle = media->hasStandCollisionReloadOffsetAngle;
        }
        else
        {
            rotationOffset = &media->standRotationCollisionOffset;
            rotationOffsetAngle = &media->standRotationCollisionOffsetAngle;
            reloadOffset = &media->standCollisionReloadOffset;
            reloadOffsetAngle = &media->standCollisionReloadOffsetAngle;
            hasRotationOffset = media->hasStandRotationCollisionOffset;
            hasRotationOffsetAngle = media->hasStandRotationCollisionOffsetAngle;
            hasReloadOffset = media->hasStandCollisionReloadOffset;
            hasReloadOffsetAngle = media->hasStandCollisionReloadOffsetAngle;
        }
    }
    if (stancePose)
    {
        rotationOffset = &stancePose->rotationCollisionOffset;
        rotationOffsetAngle = &stancePose->rotationCollisionOffsetAngle;
        hasRotationOffset = stancePose->hasRotationCollisionOffset;
        hasRotationOffsetAngle = stancePose->hasRotationCollisionOffsetAngle;
    }
    if (standDuck && !hasRotationOffset)
    {
        rotationOffset = &standDuckDefaultOffset;
        hasRotationOffset = qtrue;
    }
    if (crouchDuck && !hasRotationOffset)
    {
        rotationOffset = &crouchDuckDefaultOffset;
        hasRotationOffset = qtrue;
    }
    reloadPoseBlend = !cg.tceWallSlamCollisionLock && (hasReloadOffset || hasReloadOffsetAngle) ?
                      reloadBlend : 0.f;
    collisionBlend = reloading ? 0.f : amount * (1.f - reloadPoseBlend);
    if (hasRotationOffsetAngle)
    {
        int i;
        for (i = 0; i < 3; ++i) angles[i] += (*rotationOffsetAngle)[i] * collisionBlend;
    }
    else if (standDuck || crouchDuck)
    {
        const vec3_t *defaultAngle = standDuck ?
                                     &standDuckDefaultAngle : &crouchDuckDefaultAngle;
        int i;
        for (i = 0; i < 3; ++i) angles[i] += (*defaultAngle)[i] * collisionBlend;
    }
    if (hasReloadOffsetAngle)
    {
        int i;
        for (i = 0; i < 3; ++i) angles[i] += (*reloadOffsetAngle)[i] * reloadPoseBlend;
    }
    if (collisionBlend > 0.f && hitFound &&
        !hasRotationOffsetAngle &&
        !(reloadPoseBlend > 0.f && hasReloadOffsetAngle))
    {
        float side = DotProduct(wallHit.plane.normal, right);
        angles[YAW] -= 2.f * side * collisionBlend;
        angles[ROLL] -= 3.f * side * collisionBlend;
    }
    if (prone)
    {
        if (!reloading) angles[YAW] += cg.pmext.tceWeaponWallProneYaw;
        if (hasReloadOffset) VectorMA(origin, reloadPoseBlend, *reloadOffset, origin);
        if (hasRotationOffset) VectorMA(origin, collisionBlend, *rotationOffset, origin);
        return;
    }
    angles[PITCH] = TCE_WeaponWallAimPitch(angles[PITCH],
        TCE_WeaponWallPosturePitch(cg.predictedPlayerState.eFlags,
            cg.predictedPlayerState.pm_flags | (cg.tceWallSlamCollisionLock ? PMF_DUCKED : 0),
            TCE_WeaponWallPitch(cgs.tceWeaponWallAvoidance || cg.tceWallSlamCollisionLock, weapon, collisionBlend)));
    if (hasRotationOffset)
    {
        VectorMA(origin, collisionBlend, *rotationOffset, origin);
    }
    if (hasReloadOffset)
    {
        VectorMA(origin, reloadPoseBlend, *reloadOffset, origin);
    }
    if (hasRotationOffset || hasRotationOffsetAngle ||
        (reloadPoseBlend > 0.f && (hasReloadOffset || hasReloadOffsetAngle)))
    {
        return;
    }
    if((cg.predictedPlayerState.pm_flags&PMF_DUCKED) && collisionBlend>0.f && TCE_WeaponWallFirearm(weapon)) {
        float blend=collisionBlend*2.f;if(blend>1.f)blend=1.f;
        /* High-ready view model: keep open sleeve ends below the camera and
         * move the raised rifle out of the center of the aiming view. */
        VectorMA(origin,10.f*blend,forward,origin);
        VectorMA(origin,8.f*blend,right,origin);
        VectorMA(origin,-35.f*blend,up,origin);return;
    }
    VectorMA(origin, -6.f * collisionBlend, forward, origin);
    VectorMA(origin, -4.f * collisionBlend, up, origin);
}

static float CG_TCEWeaponWallViewScale(int weapon)
{
	const tce_weaponInfo_t *media;
	float amount, scale;
	qboolean prone, crouched, duckTier, hasReloadPose;
	const tce_weaponCollisionPose_t *stancePose = NULL;
	if (cg.renderingThirdPerson || (!cgs.tceWeaponWallAvoidance && !cg.tceWallSlamCollisionLock) ||
	    !TCE_WeaponWallFirearm(weapon) || weapon < 0 || weapon >= TCE_MAX_WEAPONS)
	{
		return 1.f;
	}
	if (!cg.tceWallSlamCollisionLock &&
	    (cg.predictedPlayerState.weaponstate == WEAPON_RELOADING ||
	     cg.predictedPlayerState.weaponstate == WEAPON_TCE_RELOAD_START ||
	     cg.predictedPlayerState.weaponstate == WEAPON_TCE_RELOAD_END))
	{
		return 1.f;
	}
	media = CG_TCEFirstPersonMedia(weapon);
	prone = !cg.tceWallSlamCollisionLock && (cg.predictedPlayerState.eFlags & EF_PRONE) != 0;
	crouched = !prone && (cg.tceWallSlamCollisionLock ||
	                      (cg.predictedPlayerState.pm_flags & PMF_DUCKED) != 0);
	duckTier = cg.tceWallSlamCollisionLock || (cg.predictedPlayerState.eFlags & EF_DUCK_TIER) != 0;
	if (prone)
	{
		scale = media->proneCollisionScale;
		hasReloadPose = media->hasProneCollisionReloadOffset ||
		                media->hasProneCollisionReloadOffsetAngle;
	}
	else if (crouched && duckTier)
	{
		stancePose = CG_TCEFirstPersonAlternate(weapon) ? &tce_cg_altCrouchDuckCollisionPose[weapon] : &tce_cg_crouchDuckCollisionPose[weapon];
		scale = stancePose->hasCollisionScale ? stancePose->collisionScale : 1.f;
		hasReloadPose = media->hasCrouchCollisionReloadOffset ||
		                media->hasCrouchCollisionReloadOffsetAngle;
	}
	else if (crouched)
	{
		scale = media->crouchCollisionScale;
		hasReloadPose = media->hasCrouchCollisionReloadOffset ||
		                media->hasCrouchCollisionReloadOffsetAngle;
	}
	else if (duckTier)
	{
		stancePose = CG_TCEFirstPersonAlternate(weapon) ? &tce_cg_altStandDuckCollisionPose[weapon] : &tce_cg_standDuckCollisionPose[weapon];
		scale = stancePose->hasCollisionScale ? stancePose->collisionScale : 1.f;
		hasReloadPose = media->hasStandCollisionReloadOffset ||
		                media->hasStandCollisionReloadOffsetAngle;
	}
	else
	{
		scale = media->standCollisionScale;
		hasReloadPose = media->hasStandCollisionReloadOffset ||
		                media->hasStandCollisionReloadOffsetAngle;
	}
	amount = cg.tceWallSlamCollisionLock ? 1.f : cg.pmext.tceWeaponWallAmount;
	if (amount < 0.f) amount = 0.f;
	if (amount > 1.f) amount = 1.f;
	if (hasReloadPose && !cg.tceWallSlamCollisionLock)
	{
		amount *= 1.f - cg.tceWeaponReloadCollisionBlend;
	}
	return 1.f + (scale - 1.f) * amount;
}

static void CG_CalculateWeaponPosition(vec3_t origin, vec3_t angles)
{
	float scale;
	int   delta;
	float fracsin;
	/* Snapshot weapon IDs are TC IDs even before gear parsing completes.
	 * Original CG_CalculateWeaponPosition has no gearDef.parsed gate. */
	qboolean tc            = qtrue;
	int      weapon        = cg.predictedPlayerState.weapon;
	qboolean mountedWeapon = tc ? (weapon == 60 || weapon == 62) :
	                         (weapon == WP_MORTAR_SET || weapon == WP_MOBILE_MG42_SET);
	if (weapon >= 0 && weapon < TCE_MAX_WEAPONS)
	{
		tce_weaponPosition_t s;
		playerState_t        *ps = &cg.predictedPlayerState;
		memset(&s, 0, sizeof(s));
		s.time         = cg.time; s.weapon = weapon; s.eFlags = ps->eFlags;
		s.thirdPerson  = cg.renderingThirdPerson; s.weaponState = ps->weaponstate;
		s.mountedPitch = cg.pmext.mountedWeaponAngles[PITCH];
		VectorCopy(cg.refdef_current->vieworg, s.viewOrigin);
		AxisCopy(cg.refdef_current->viewaxis, s.viewAxis);
		VectorCopy(cg.refdefViewAngles, s.viewAngles);
		if (cg.tceWeaponViewValid)
		{
			VectorCopy(cg.tceWeaponViewOrigin, s.viewOrigin);
			AxisCopy(cg.tceWeaponViewAxis, s.viewAxis);
			VectorCopy(cg.tceWeaponViewAngles, s.viewAngles);
		}
		if (!cg.renderingThirdPerson &&
		    !(ps->stats[STAT_TCE_WEAPON_FLAGS] & 4) &&
		    ((ps->persistant[14] & TCE_PERS_CQB_IDLE_FREEAIM) ||
		     (ps->eFlags & EF_DUCK_TIER)))
		{
			float freeaimPitch, freeaimYaw;
			freeaimPitch =
				(ps->holdable[TCE_FREELOOK_PITCH] - TCE_FREELOOK_CENTER) * .01f;
			freeaimYaw =
				(ps->holdable[TCE_FREELOOK_YAW] - TCE_FREELOOK_CENTER) * .01f;
			TCE_CQB_CLAMP_FREEAIM_OFFSETS(ps, freeaimPitch, freeaimYaw);
			s.viewAngles[PITCH] += freeaimPitch;
			s.viewAngles[YAW] += freeaimYaw;
			AnglesToAxis(s.viewAngles, s.viewAxis);
		}
		VectorCopy(CG_TCEFirstPersonMedia(weapon)->gunViewAngles, s.gunViewAngles);
		s.proneMovingTime                                 = cg.proneMovingTime;
		s.flags_3407dfb0                                  = ps->stats[STAT_TCE_WEAPON_FLAGS];
		s.stanceTime                                      = cg.tceStanceTime; s.pmFlags = ps->pm_flags;
		s.duckTime                                        = cg.tceWeaponDuckTime;
		s.lean                                            = (ps->eFlags & EF_DUCK_TIER) ? 0.0f : ps->leanf;
		s.aiming                                          = cg.tceAimActive; s.leanTime = cg.zoomTime;
		s.shotTime                                        = cg.predictedPlayerEntity.muzzleFlashTime;
		s.count_3407dff8                                  = ps->persistant[PERS_BLEH_2];
		s.scopeEnabled                                    = cg_portalScopes.integer; s.firemodeTime = cg.tceFiremodeAnimationTime;
		s.speed                                           = cg.xyspeed; s.bobSin = cg.bobfracsin; s.bobCycle = cg.bobcycle;
		s.swayTime                                        = cg.tceSwayTime; VectorCopy(cg.tcePriorForward, s.priorForward);
		s.swayHorizontal                                  = cg.tceSwayHorizontal; s.swayVertical = cg.tceSwayVertical;
		VectorCopy(ps->velocity, s.velocity); s.proneTime = cg.tceProneTime;
		s.stepTime                                        = cg.stepTime; s.stepChange = cg.stepChange;
		s.scale_3407dfbc                                  = ps->stats[STAT_TCE_MOVEMENT_INSTABILITY];
		s.scale_3407dfc0                                  = ps->stats[STAT_TCE_SHOT_INSTABILITY];
		s.landTime                                        = cg.landTime; s.landChange = cg.landChange;
		s.developer                                       = developer.integer;
		VectorSet(s.developerAngles, cg_gunPitch.value, cg_gunYaw.value, cg_gunRoll.value);
		s.tacticalScale = cg.tceTacticalScale;
		s.tacticalPitch = ps->holdable[5]; s.tacticalYaw = ps->holdable[6];
		VectorCopy(cg.kickAngles, s.kickAngles);
		TCE_CG_CalculateWeaponPosition(&s, origin, angles);
		CG_WeaponWallAvoidance(origin, angles, weapon);
		cg.tceScopeBlocked = s.postureModified; cg.tceSwayTime = s.swayTime;
		VectorCopy(s.priorForward, cg.tcePriorForward);
		cg.tceSwayHorizontal = s.swayHorizontal; cg.tceSwayVertical = s.swayVertical;
		return;
	}

	VectorCopy(cg.refdef_current->vieworg, origin);
	VectorCopy(cg.refdefViewAngles, angles);

	if (cg.predictedPlayerState.eFlags & EF_MOUNTEDTANK)
	{
		angles[PITCH] = cg.refdefViewAngles[PITCH] / 1.2;
	}

	if (!cg.renderingThirdPerson &&
	    mountedWeapon &&
	    cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
	{
		angles[PITCH] = cg.pmext.mountedWeaponAngles[PITCH];
	}

	if (cg.predictedPlayerState.eFlags & EF_PRONE_MOVING)
	{
		int pronemovingtime = cg.time - cg.proneMovingTime;
		if (pronemovingtime > 0)    // div by 0
		{
			float factor = pronemovingtime > 200 ? 1.f : 1.f / (200.f / (float)pronemovingtime);
			VectorMA(origin, factor * (tc ? -25 : -20), cg.refdef_current->viewaxis[0], origin);
			VectorMA(origin, factor * (tc ? 5 : 3), cg.refdef_current->viewaxis[1], origin);
			if (tc)
			{
				VectorMA(origin, factor * -5, cg.refdef_current->viewaxis[2], origin); angles[YAW] += factor * 60;
			}
		}
	}
	else
	{
		int pronenomovingtime = cg.time - -cg.proneMovingTime;

		if (pronenomovingtime < 200)
		{
			float factor = pronenomovingtime == 0 ? 1.f : 1.f - (1.f / (200.f / (float)pronenomovingtime));
			VectorMA(origin, factor * (tc ? -25 : -20), cg.refdef_current->viewaxis[0], origin);
			VectorMA(origin, factor * (tc ? 5 : 3), cg.refdef_current->viewaxis[1], origin);
			if (tc)
			{
				VectorMA(origin, factor * -5, cg.refdef_current->viewaxis[2], origin); angles[YAW] += factor * 60;
			}
		}
	}

	// adjust 'lean' into weapon
	if (cg.predictedPlayerState.leanf != 0)
	{
		vec3_t right, up;
		float  myfrac = 1.0f;

		if (!tc)
		{
			switch (cg.predictedPlayerState.weapon)
			{
			case WP_FLAMETHROWER:
			case WP_KAR98:
			case WP_CARBINE:
			case WP_GPG40:
			case WP_M7:
			case WP_K43:
				myfrac = 2.0f;
				break;
			case WP_GARAND:
				myfrac = 3.0f;
				break;
			}
		}

		// reverse the roll on the weapon so it stays relatively level
		angles[ROLL] -= cg.predictedPlayerState.leanf / (myfrac * 2.0f);
		AngleVectors(angles, NULL, right, up);
		VectorMA(origin, angles[ROLL], right, origin);

		// this gives you some impression that the weapon stays in relatively the same
		// position while you lean, so you appear to 'peek' over the weapon
		AngleVectors(cg.refdefViewAngles, NULL, right, NULL);
		VectorMA(origin, -cg.predictedPlayerState.leanf / 4.0f, right, origin);
	}


	// on odd legs, invert some angles
	if (cg.bobcycle & 1)
	{
		scale = -cg.xyspeed;
	}
	else
	{
		scale = cg.xyspeed;
	}

	// gun angles from bobbing

	angles[ROLL]  += scale        * cg.bobfracsin * 0.005;
	angles[YAW]   += scale        * cg.bobfracsin * 0.01;
	angles[PITCH] += cg.xyspeed   * cg.bobfracsin * 0.005;

	// drop the weapon when landing
	delta = cg.time - cg.landTime;
	if (tc)
	{
		/* Windows30073270:150ms deflection,300ms return. */
		if (delta < 150)
		{
			origin[2] += cg.landChange * delta / 600.0f;
		}
		else if (delta < 450)
		{
			origin[2] += (450 - delta) * cg.landChange / 1200.0f;
		}
	}
	else if (delta < LAND_DEFLECT_TIME)
	{
		origin[2] += cg.landChange * 0.25 * delta / LAND_DEFLECT_TIME;
	}
	else if (delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME)
	{
		origin[2] += cg.landChange * 0.25 *
		             (LAND_DEFLECT_TIME + LAND_RETURN_TIME - delta) / LAND_RETURN_TIME;
	}
	if (tc && weapon > 0 && weapon < 64)
	{
		VectorAdd(angles, CG_TCEFirstPersonMedia(weapon)->gunViewAngles, angles);
	}

#if 0
	// drop the weapon when stair climbing
	delta = cg.time - cg.stepTime;
	if (delta < STEP_TIME / 2)
	{
		origin[2] -= cg.stepChange * 0.25 * delta / (STEP_TIME / 2);
	}
	else if (delta < STEP_TIME)
	{
		origin[2] -= cg.stepChange * 0.25 * (STEP_TIME - delta) / (STEP_TIME / 2);
	}
#endif

	// idle drift
	if ((!(cg.predictedPlayerState.eFlags & EF_MOUNTEDTANK)) && !mountedWeapon)
	{
		//----(SA) adjustment for MAX KAUFMAN
		//	scale = cg.xyspeed + 40;
		scale = 80;
		//----(SA)	end
		fracsin        = sin(cg.time * 0.001);
		angles[ROLL]  += scale * fracsin * 0.01;
		angles[YAW]   += scale * fracsin * 0.01;
		angles[PITCH] += scale * fracsin * 0.01;
	}

	// RF, subtract the kickAngles
	VectorMA(angles, -1.0, cg.kickAngles, angles);
}


/* Verified weapon effect dispatch lives in tce_weapon_effects.c. */

/*
=============
CG_AddPlayerWeapon

Used for both the view weapon (ps is valid) and the world modelother character models (ps is NULL)
The main player will have this called for BOTH cases, so effects like light and
sound should only be done on the world model case.
=============
*/
static qboolean debuggingweapon = qfalse;

/* CG_AddPlayerWeapon:3006fa..300701: procedural drop/raise is separate
 * from MD3 frames. The timestamp persists across the old/new weapon pair.
 * Linux retains the native fraction and translations until the final stores. */
static void TCE_CG_WeaponSwitchPose(refEntity_t *entity, int animation)
{
#if defined(__linux__)
	int         elapsed, i;
	long double fraction;
	vec3_t      angles;

	if (animation == 6)
	{
		elapsed = TCE_AddInt32(TCE_SubInt32(cg.weaponAnimationTime, cg.time), 400);
		if (elapsed <= 0)
		{
			return;
		}
	}
	else if (animation == 5)
	{
		elapsed = TCE_SubInt32(cg.time, cg.weaponAnimationTime);
		if (elapsed > 200)
		{
			cg.weaponAnimationTime = TCE_SubInt32(cg.time, 200);
			elapsed = 200;
		}
	}
	else
	{
		cg.weaponAnimationTime = cg.time;
		return;
	}
	/* Both native paths retain the FILD32/FMUL fraction and the first
	 * translation through the second translation, even across FST32. */
	fraction = (long double)elapsed * 0.004999999888241291f;
	for (i = 0; i < 3; ++i)
	{
		long double forward = (long double)cg.refdef.viewaxis[0][i] * fraction * -5.0f;
		long double up      = (long double)cg.refdef.viewaxis[2][i] * fraction * -20.0f;
		entity->origin[i] = (float)((forward + entity->origin[i]) + up);
	}
	VectorCopy(cg.refdefViewAngles, angles);
	angles[PITCH] = (float)(fraction * 30.0f + angles[PITCH]);
	angles[YAW]   = (float)(fraction * 10.0f + angles[YAW]);
	AnglesToAxis(angles, entity->axis);
#else
	float  fraction;
	vec3_t angles;
	int    i;
	if (animation == 6)
	{
		fraction = (float)(cg.weaponAnimationTime - cg.time + 400);
		if (fraction <= 0.f)
		{
			return;
		}
	}
	else if (animation == 5)
	{
		fraction = (float)(cg.time - cg.weaponAnimationTime);
		if (fraction > 200.f)
		{
			cg.weaponAnimationTime = cg.time - 200;
			fraction               = 200.f;
		}
	}
	else
	{
		cg.weaponAnimationTime = cg.time;
		return;
	}
	fraction *= .005f;
	for (i = 0; i < 3; ++i)
		entity->origin[i] += fraction * -5.f * cg.refdef.viewaxis[0][i]
		                     + fraction * -20.f * cg.refdef.viewaxis[2][i];
	VectorCopy(cg.refdefViewAngles, angles);
	angles[PITCH] += fraction * 30.f;
	angles[YAW]   += fraction * 10.f;
	AnglesToAxis(angles, entity->axis);
#endif
}

#if defined(__linux__)
/* Linux FILD32/FMUL reciprocal/1-minus/FMUL quarter, then one Float store. */
static float CG_WeaponSmokeAlpha(int elapsed, float reciprocal)
{
	return (float)((1.0L - (long double)elapsed * reciprocal) * 0.25f);
}
#endif

static void CG_FlashlightSetVertex(polyVert_t *vertex, const vec3_t point,
                                   float s, float t, const byte color[4])
{
	VectorCopy(point, vertex->xyz);
	vertex->st[0] = s;
	vertex->st[1] = t;
	memcpy(vertex->modulate, color, 4);
}

static void CG_FlashlightQuad(qhandle_t shader, const vec3_t origin,
                              const vec3_t right, const vec3_t up,
                              float radius, const byte color[4])
{
	polyVert_t verts[4];
	vec3_t point;
	if (!shader || !(radius > 0.0f))
	{
		return;
	}
	VectorMA(origin, -radius, right, point);
	VectorMA(point, radius, up, point);
	CG_FlashlightSetVertex(&verts[0], point, 0.0f, 0.0f, color);
	VectorMA(origin, radius, right, point);
	VectorMA(point, radius, up, point);
	CG_FlashlightSetVertex(&verts[1], point, 1.0f, 0.0f, color);
	VectorMA(origin, radius, right, point);
	VectorMA(point, -radius, up, point);
	CG_FlashlightSetVertex(&verts[2], point, 1.0f, 1.0f, color);
	VectorMA(origin, -radius, right, point);
	VectorMA(point, -radius, up, point);
	CG_FlashlightSetVertex(&verts[3], point, 0.0f, 1.0f, color);
	trap_R_AddPolyToScene(shader, 4, verts);
}

static void CG_FlashlightCone(qhandle_t shader, const vec3_t origin,
                              const vec3_t direction, const vec3_t endpoint,
                              float length,
                              float brightness, qboolean firstPersonView)
{
	enum { CONE_SIDES = 12 };
	polyVert_t verts[3];
	vec3_t right, up, p0, p1;
	byte color[4];
	float radius, a0, a1;
	int i;
	if (!shader || !(length > 1.0f) || !(brightness > 0.0f))
	{
		return;
	}
	if (brightness > 1.0f)
	{
		brightness = 1.0f;
	}
	PerpendicularVector(right, direction);
	CrossProduct(direction, right, up);
	radius = length * 0.105f;
	color[0] = (byte)(int)(brightness * (firstPersonView ? 150.0f : 190.0f));
	color[1] = color[0];
	color[2] = color[0];
	color[3] = 255;
	for (i = 0; i < CONE_SIDES; ++i)
	{
		a0 = (float)i * 6.28318530718f / (float)CONE_SIDES;
		a1 = (float)(i + 1) * 6.28318530718f / (float)CONE_SIDES;
		VectorScale(right, (float)cos(a0), p0);
		VectorMA(p0, (float)sin(a0), up, p0);
		VectorMA(endpoint, radius, p0, p0);
		VectorScale(right, (float)cos(a1), p1);
		VectorMA(p1, (float)sin(a1), up, p1);
		VectorMA(endpoint, radius, p1, p1);
		CG_FlashlightSetVertex(&verts[0], origin, 0.5f, 0.0f, color);
		CG_FlashlightSetVertex(&verts[1], p0, 0.0f, 1.0f, color);
		CG_FlashlightSetVertex(&verts[2], p1, 1.0f, 1.0f, color);
		trap_R_AddPolyToScene(shader, 3, verts);
	}
}

static void CG_AddWeaponFlashlight(const refEntity_t *source, centity_t *cent,
                                   qboolean firstPersonView, qboolean localFirstPerson)
{
	static int dlightFrame = -1;
	static int dlightCount;
	trace_t rayTrace, viewTrace;
	vec3_t direction, rayEnd, rayDelta, toView, viewOrigin, lightOrigin, dlightOrigin;
	float distance, incidence, distanceFade, coneBrightness, viewDistance, lightIntensity;
	float viewDot, range, flareBrightness, flareRadius;
	byte color[4];
	int i;
	VectorCopy(source->origin, lightOrigin);
	VectorCopy(source->axis[0], direction);
	VectorNormalize(direction);
	if (VectorLengthSquared(direction) == 0.0f)
	{
		return;
	}
	VectorMA(lightOrigin, 1500.0f, direction, rayEnd);
	CG_Trace(&rayTrace, lightOrigin, NULL, NULL, rayEnd,
	         cent->currentState.number, MASK_SOLID);
	if (rayTrace.startsolid || rayTrace.allsolid)
	{
		return;
	}
	VectorCopy(rayTrace.endpos, rayEnd);
	VectorSubtract(rayEnd, lightOrigin, rayDelta);
	distance = VectorLength(rayDelta);
	if (distance < 0.0f)
	{
		distance = 0.0f;
	}
	if (distance > 1500.0f)
	{
		distance = 1500.0f;
	}
	VectorSubtract(cg.refdef_current->vieworg, lightOrigin, toView);
	viewDistance = VectorNormalize(toView);
	if (viewDistance > 0.0f)
	{
		viewDot = DotProduct(direction, toView);
	}
	else
	{
		viewDot = 0.0f;
	}
	distanceFade = 1.0f - distance / 1500.0f;
	if (distanceFade < 0.0f)
	{
		distanceFade = 0.0f;
	}
	if (localFirstPerson)
	{
		coneBrightness = 0.55f + 0.30f * distanceFade;
	}
	else
	{
		coneBrightness = distanceFade;
		if (viewDot > 0.65f)
		{
			coneBrightness *= 1.0f - (viewDot - 0.65f) / 0.35f;
		}
		if (coneBrightness < 0.0f)
		{
			coneBrightness = 0.0f;
		}
	}
	CG_FlashlightCone(firstPersonView ? cgs.media.flashlightConeShader :
	                  cgs.media.flashlightWorldConeShader,
	                  lightOrigin, direction, rayEnd, distance, coneBrightness,
	                  firstPersonView);
	if (rayTrace.fraction < 1.0f && !(rayTrace.surfaceFlags & SURF_SKY))
	{
		incidence = -DotProduct(direction, rayTrace.plane.normal);
		if (incidence < 0.35f)
		{
			incidence = 0.35f;
		}
		if (incidence > 1.0f)
		{
			incidence = 1.0f;
		}
		CG_FlashlightSpot(cgs.media.flashlightWallShader, rayTrace.endpos,
		                  rayTrace.plane.normal, 24.0f + distance * 0.15f,
		                  incidence * (1.0f - distance / 1800.0f));
		if (dlightFrame != cg.clientFrame)
		{
			dlightFrame = cg.clientFrame;
			dlightCount = 0;
		}
		if (dlightCount < 6)
		{
			VectorMA(rayTrace.endpos, 16.0f, rayTrace.plane.normal, dlightOrigin);
			lightIntensity = 1.0f - 0.45f * distance / 1500.0f;
			if (lightIntensity < 0.55f)
			{
				lightIntensity = 0.55f;
			}
			trap_R_AddLightToScene(dlightOrigin, 280.0f + distance * 0.14f,
			                       lightIntensity, 0.92f, 0.96f, 1.0f, 0, 0);
			if (distance > 180.0f)
			{
				VectorMA(lightOrigin, distance * 0.5f, direction, dlightOrigin);
				trap_R_AddLightToScene(dlightOrigin, 200.0f, 0.55f,
				                       0.92f, 0.96f, 1.0f, 0, 0);
			}
			++dlightCount;
		}
	}
	if (localFirstPerson)
	{
		return;
	}
	if (viewDot <= 0.35f)
	{
		return;
	}
	VectorCopy(cg.refdef_current->vieworg, viewOrigin);
	CG_Trace(&viewTrace, lightOrigin, NULL, NULL, viewOrigin,
	         cent->currentState.number, MASK_SOLID);
	if (viewTrace.startsolid || viewTrace.allsolid || viewTrace.fraction < 1.0f)
	{
		return;
	}
	range = 900.0f / (900.0f + viewDistance);
	flareBrightness = range * viewDot;
	if (flareBrightness > 1.0f)
	{
		flareBrightness = 1.0f;
	}
	VectorCopy(cg.refdef_current->viewaxis[1], direction);
	VectorCopy(cg.refdef_current->viewaxis[2], rayEnd);
	flareRadius = 10.0f + 52.0f * flareBrightness;
	color[0] = (byte)(int)(96.0f * flareBrightness);
	color[1] = (byte)(int)(220.0f * flareBrightness);
	color[2] = (byte)(int)(128.0f * flareBrightness);
	color[3] = (byte)(int)(180.0f * flareBrightness);
	CG_FlashlightQuad(cgs.media.flashlightBackdropShader, lightOrigin,
	                  direction, rayEnd, flareRadius, color);
	flareRadius = 4.0f + 22.0f * flareBrightness;
	for (i = 0; i < 3; ++i)
	{
		color[i] = (byte)(int)(255.0f * flareBrightness);
	}
	color[3] = (byte)(int)(255.0f * flareBrightness);
	CG_FlashlightQuad(cgs.media.flashlightFlareShader, lightOrigin,
	                  direction, rayEnd, flareRadius, color);
}

static qboolean CG_FlashlightHasTag(const refEntity_t *entity, const char *tagName)
{
	orientation_t tag;
	return trap_R_LerpTag(&tag, entity, tagName, 0) >= 0;
}

static qboolean CG_FlashlightPositionOnTag(refEntity_t *result,
                                           const refEntity_t *entity,
                                           const char *tagName)
{
	if (!CG_FlashlightHasTag(entity, tagName))
	{
		return qfalse;
	}
	memset(result, 0, sizeof(*result));
	CG_PositionRotatedEntityOnTag(result, entity, tagName);
	return qtrue;
}

void CG_AddPlayerWeapon(refEntity_t *parent, playerState_t *ps, centity_t *cent)
{
	refEntity_t tceBrassParent;
	refEntity_t muzzleBarrel;
	refEntity_t muzzleFlash;
	refEntity_t flashlightAttachment;
	refEntity_t flashlightFlashAttachment;
	refEntity_t flashlightSource;
	orientation_t muzzleTag;
	qboolean    tceBrassParentReady  = qfalse;
	qboolean    tceRestoreDualFrames = qfalse;
	qboolean    muzzleBarrelValid   = qfalse;
	qboolean    flashlightActive, flashlightBarrelLightValid, flashlightBarrelFlashValid;
	int         tceDualFrame = 0, tceDualOldFrame = 0;
	vec3_t      tceSecondaryOffset = { 0, 0, 0 };

	refEntity_t  gun;
	refEntity_t  barrel;
	refEntity_t  flash;
	vec3_t       angles;
	weapon_t     weaponNum;
	weaponInfo_t *weapon;
	const tce_weaponInfo_t *tceMedia;
	const tce_weaponDef_t *tceDef;
	qboolean     alternate;
	centity_t    *nonPredictedCent;
	qboolean     firing; // Ridah
	qboolean     akimboFire = qfalse;

//	qboolean	playerScaled;
	qboolean drawpart;
	int      i;
	qboolean isPlayer;

	bg_playerclass_t *classInfo;

	if (cg.renderingThirdPerson)
		ps = NULL;
	classInfo = BG_GetPlayerClassInfo(cgs.clientinfo[cent->currentState.clientNum].team, cgs.clientinfo[cent->currentState.clientNum].cls);

	// (SA) might as well have this check consistant throughout the routine
	isPlayer = (qboolean)(cent->currentState.clientNum == cg.snap->ps.clientNum);

	weaponNum = cent->currentState.weapon;
	if ((unsigned)weaponNum >= TCE_MAX_WEAPONS)
		return;
	alternate = (ps ? CG_TCEFirstPersonAlternate(weaponNum) :
	             (cent->currentState.effect1Time & TCE_ES_ALT_WEAPON_FORM) != 0) &&
	            tce_cg_altWeapons[weaponNum].registered &&
	            tce_cg_altWeaponProjection[weaponNum].registered;
	tceMedia = alternate ? &tce_cg_altWeapons[weaponNum] : &tce_cg_weapons[weaponNum];
	tceDef = alternate ? &altWeaponDef[weaponNum] : &weaponDef[weaponNum];
	flashlightActive = tceDef->hasFlashlight ||
	                   (developer.integer >= 2 && cg_debugFlashlight.integer != 0);
	flashlightBarrelLightValid = qfalse;
	flashlightBarrelFlashValid = qfalse;

	if (ps && cg.cameraMode)
	{
		return;
	}

	// don't draw any weapons when the binocs are up
	if (cent->currentState.eFlags & EF_ZOOMING)
	{
		return;
	}

	// don't draw weapon stuff when looking through a scope
	if (weaponNum == 57 || weaponNum == 58 || weaponNum == 59)
	{
		if (isPlayer && !cg.renderingThirdPerson)
		{
			return;
		}
	}

	if (TCE_IS_HAND_GRENADE(weaponNum)) // First line
	{
		if (ps && !ps->ammoclip[weaponNum] &&
		    (ps->weapAnim & ~ANIM_TOGGLEBIT) != 3)
		{
			return;
		}
	} // Last line

	// no weapon when on mg_42
	if (cent->currentState.eFlags & EF_MOUNTEDTANK)
	{
		if (isPlayer && !cg.renderingThirdPerson)
		{
			return;
		}

		if (TCE_SubInt32(cg.time, cent->muzzleFlashTime) < MUZZLE_FLASH_TIME)
		{
			memset(&flash, 0, sizeof(flash));
			flash.renderfx = RF_LIGHTING_ORIGIN;
			flash.hModel   = cgs.media.mg42muzzleflash;

			VectorCopy(cg_entities[cg_entities[cent->currentState.number].tagParent].mountedMG42Flash.origin, flash.origin);
			AxisCopy(cg_entities[cg_entities[cent->currentState.number].tagParent].mountedMG42Flash.axis, flash.axis);

			trap_R_AddRefEntityToScene(&flash);

			// ydnar: add dynamic light
			trap_R_AddLightToScene(flash.origin, 320, 1.25 + (rand() & 31) / 128, 1.0, 0.6, 0.23, 0, 0);
		}
		return;
	}

	if (cent->currentState.eFlags & EF_MG42_ACTIVE || cent->currentState.eFlags & EF_AAGUN_ACTIVE)
	{
		// Arnout: MG42 Muzzle Flash
		if (TCE_SubInt32(cg.time, cent->muzzleFlashTime) < MUZZLE_FLASH_TIME)
		{
			CG_MG42EFX(cent);
		}
		return;
	}

	weapon = alternate ? &tce_cg_altWeaponProjection[weaponNum] : &cg_weapons[weaponNum];

	if (BG_IsAkimboWeapon(weaponNum))
	{
		if (isPlayer)
		{
			akimboFire = BG_AkimboFireSequence(weaponNum, cg.predictedPlayerState.ammoclip[BG_FindClipForWeapon(weaponNum)], cg.predictedPlayerState.ammoclip[BG_FindClipForWeapon(BG_AkimboSidearm(weaponNum))]);
		}
		else if (ps)
		{
			akimboFire = BG_AkimboFireSequence(weaponNum, ps->ammoclip[BG_FindClipForWeapon(weaponNum)], ps->ammoclip[BG_FindClipForWeapon(BG_AkimboSidearm(weaponNum))]);
		}
		// Gordon: FIXME: alternate for other clients, store flip-flop on cent or smuffin
	}


	// add the weapon
	memset(&gun, 0, sizeof(gun));
	VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
	gun.shadowPlane = parent->shadowPlane;
	gun.renderfx    = parent->renderfx;

	if (ps)
	{
		team_t         team = ps->persistant[PERS_TEAM];
		bg_character_t *character;
		/* Original CG_AddPlayerWeapon3006f4b0: role character precedes disguising the
		 * weapon team. Arms override weapon skins only when registered. */
		if (cent->currentState.effect1Time & 0x60)
		{
			character = BG_GetCharacter(team, 6);
		}
		else
		{
			character = CG_CharacterForClientinfo(&cgs.clientinfo[cent->currentState.clientNum], cent);
		}

		if (weaponNum != 27 && (cent->currentState.powerups & (1 << PW_OPS_DISGUISED)))
		{
			team = team == TEAM_AXIS ? TEAM_ALLIES : TEAM_AXIS;
		}

		gun.hModel = weapon->weaponModel[W_FP_MODEL].model;
		if (weaponNum == 1 && character->armsSkins[2])
		{
			gun.customSkin = character->armsSkins[2];
		}
		else if (weaponNum == 9 && character->armsSkins[1])
		{
			gun.customSkin = character->armsSkins[1];
		}
		else if (character->armsSkins[0])
		{
			gun.customSkin = character->armsSkins[0];
		}
		else if ((team == TEAM_AXIS) &&
		         weapon->weaponModel[W_FP_MODEL].skin[TEAM_AXIS])
		{
			gun.customSkin = weapon->weaponModel[W_FP_MODEL].skin[TEAM_AXIS];
		}
		else if ((team == TEAM_ALLIES) &&
		         weapon->weaponModel[W_FP_MODEL].skin[TEAM_ALLIES])
		{
			gun.customSkin = weapon->weaponModel[W_FP_MODEL].skin[TEAM_ALLIES];
		}
		else
		{
			gun.customSkin = weapon->weaponModel[W_FP_MODEL].skin[0];   // if not loaded it's 0 so doesn't do any harm
		}
	}
	else
	{
		team_t team = cgs.clientinfo[cent->currentState.clientNum].team;

		if (weaponNum != 27 && cent->currentState.powerups & (1 << PW_OPS_DISGUISED))
		{
			team = team == TEAM_AXIS ? TEAM_ALLIES : TEAM_AXIS;
		}

		gun.hModel = weapon->weaponModel[W_TP_MODEL].model;
		if ((team == TEAM_AXIS) &&
		    weapon->weaponModel[W_TP_MODEL].skin[TEAM_AXIS])
		{
			gun.customSkin = weapon->weaponModel[alternate ? W_TP_MODEL : W_FP_MODEL].skin[TEAM_AXIS];
		}
		else if ((team == TEAM_ALLIES) &&
		         weapon->weaponModel[W_TP_MODEL].skin[TEAM_ALLIES])
		{
			gun.customSkin = weapon->weaponModel[W_TP_MODEL].skin[TEAM_ALLIES];
		}
		else
		{
			gun.customSkin = weapon->weaponModel[W_TP_MODEL].skin[0];   // if not loaded it's 0 so doesn't do any harm
		}
	}

	if (!gun.hModel)
	{
		if (debuggingweapon)
		{
			CG_Printf("returning due to: !gun.hModel\n");
		}
		return;
	}

	if (!ps && cg.snap->ps.pm_flags & PMF_LADDER && isPlayer)        //----(SA) player on ladder
	{
		if (debuggingweapon)
		{
			CG_Printf("returning due to: !ps && cg.snap->ps.pm_flags & PMF_LADDER\n");
		}
		return;
	}

	if (!ps)
	{
		// add weapon ready sound
		cent->pe.lightningFiring = qfalse;
		if ((cent->currentState.eFlags & EF_FIRING) && weapon->firingSound)
		{
			// lightning gun and guantlet make a different sound when fire is held down
			trap_S_AddLoopingSound(cent->lerpOrigin, vec3_origin, weapon->firingSound, 255, 0);
			cent->pe.lightningFiring = qtrue;
		}
		else if (weapon->readySound)
		{
			trap_S_AddLoopingSound(cent->lerpOrigin, vec3_origin, weapon->readySound, 255, 0);
		}
	}

	// Ridah
	firing = ((cent->currentState.eFlags & EF_FIRING) != 0);
	/* Original dual-pistol empty hand: preserve the caller's frames for
	 * the later second-hand parts; the first hand uses frame21. */
	if (ps && !cg.renderingThirdPerson && (weaponNum == 37 || weaponNum == 38) &&
	    ps->ammoclip[BG_FindClipForWeapon(weaponNum)] < 1 &&
	    (parent->frame == tceMedia->animations[0].firstFrame ||
	     parent->oldframe == tceMedia->animations[0].firstFrame ||
	     (ps->weapAnim & ~ANIM_TOGGLEBIT) == 3))
	{
		tceDualFrame         = parent->frame;
		tceDualOldFrame      = parent->oldframe;
		parent->frame        = parent->oldframe = 21;
		tceRestoreDualFrames = ps->ammoclip[BG_FindClipForWeapon(BG_AkimboSidearm(weaponNum))] > 0 ||
		                       (ps->weapAnim & ~ANIM_TOGGLEBIT) == 3;
	}

	/* Original dual pistols move the tag parent; UT models move the root. */
	if (ps && (weaponNum == 37 || weaponNum == 38))
	{
		TCE_CG_WeaponSwitchPose(parent, ps->weapAnim & ~ANIM_TOGGLEBIT);
	}

	if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weapon == 60 && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
	{
		vec3_t angles;

		angles[YAW]   = angles[ROLL] = 0.f;
		angles[PITCH] = -.4f * AngleNormalize180(cg.pmext.mountedWeaponAngles[PITCH] - ps->viewangles[PITCH]);

		AnglesToAxis(angles, gun.axis);

		CG_PositionRotatedEntityOnTag(&gun, parent, "tag_weapon");
	}
	else if ((!ps || cg.renderingThirdPerson) && (weaponNum == 60 || weaponNum == 35))
	{
		CG_PositionEntityOnTag(&gun, parent, "tag_weapon2", 0, NULL);
	}
	else
	{
		CG_PositionEntityOnTag(&gun, parent, "tag_weapon", 0, NULL);
	}

	if (!ps && developer.integer > 1 && weaponNum > 0 && weaponNum < TCE_MAX_WEAPONS &&
	    tceMedia->collisionModel)
	{
		refEntity_t collisionModel;
		memset(&collisionModel, 0, sizeof(collisionModel));
		collisionModel.hModel = tceMedia->collisionModel;
		collisionModel.renderfx = parent->renderfx;
		collisionModel.shadowPlane = parent->shadowPlane;
		VectorCopy(parent->lightingOrigin, collisionModel.lightingOrigin);
		CG_PositionEntityOnTag(&collisionModel, parent, "tag_weapon", 0, NULL);
		trap_R_AddRefEntityToScene(&collisionModel);
	}

/*	playerScaled = (qboolean)(cgs.clientinfo[ cent->currentState.clientNum ].playermodelScale[0] != 0);
	if(!ps && playerScaled) {	// don't "un-scale" weap up in 1st person
		for(i=0;i<3;i++) {	// scale weapon back up so it doesn't pick up the adjusted scale of the character models.
							// this will affect any parts attached to the gun as well (barrel/bolt/flash/brass/etc.)
			VectorScale( gun.axis[i], 1.0/(cgs.clientinfo[ cent->currentState.clientNum ].playermodelScale[i]), gun.axis[i]);
		}

	}*/

	if (ps)
	{
		drawpart = CG_GetPartFramesFromWeap(cent, &gun, parent, W_MAX_PARTS, weapon);   // W_MAX_PARTS specifies this as the primary view model
		/* TC:E CG_AddPlayerWeapon 3006f4b0: UT root uses the full animation.
		 * Part 7 deliberately does not alter frames in GetPartFramesFromWeap. */
		if (BG_CheckUTWeapon(weaponNum))
		{
			int                    animation = ps->weapAnim & ~ANIM_TOGGLEBIT;
			const tce_weaponInfo_t *media    = tceMedia;
			gun.frame = parent->frame; gun.oldframe = parent->oldframe; gun.backlerp = parent->backlerp;
			drawpart  = qtrue;
			/* Bolt cycling owns the same timestamp in the original. */
			if (!tceDef->bolt || animation != 7 ||
			    gun.frame < 9 || gun.frame > 23)
			{
				TCE_CG_WeaponSwitchPose(&gun, animation);
			}
			else
			{
				/* Original3006f4b0: bolt cycle translates along view-up;
				 * it deliberately does not reset the switch/bolt timestamp. */
#if defined(__linux__)
				/* Linux keeps the two Float factors, doubling and Double PI
				 * separate, then stores the displacement before applying it. */
				const float frameScale = 0.010000000707805157f;
				const float cycleScale = 0.0714285746216774f;
				long double phase = (long double)TCE_SubInt32(cg.time, cg.weaponAnimationTime) * frameScale;
				float shift;

				phase *= cycleScale;
				phase += phase;
				phase *= (long double)3.141592653589793;
				shift = (float)((1.0L - cosl(phase)) * -12.5f);
				for (i = 0; i < 3; ++i)
				{
					long double offset = i == 2 ? (long double)shift * cg.refdef.viewaxis[2][i]
					                               : (long double)cg.refdef.viewaxis[2][i] * shift;
					gun.origin[i] = (float)(offset + gun.origin[i]);
				}
#else
				double shift = (1.0 - cos((double)TCE_SubInt32(cg.time, cg.weaponAnimationTime)
				                          * (double)0.01f * (double)0.4487989544868469f)) * -12.5;
				for (i = 0; i < 3; ++i)
					gun.origin[i] = (float)(shift * (double)cg.refdef.viewaxis[2][i] + (double)gun.origin[i]);
#endif
			}
			/* UT idle animations use the first frame, not a stale interpolated
			 * hand frame. Developer cg_gun_frame still has precedence. */
			if (!cg_gun_frame.integer && (animation == 0 || animation == 1))
			{
				int idle = media->animations[animation].firstFrame;
				if (gun.frame != idle)
				{
					gun.frame = gun.oldframe = idle;
				}
			}
			/* Original weaponDef+0x11c is the existing recovered field;
			 * retain the original numeric condition without guessing a category. */
			if (!tceDef->loadoutWeight &&
			    ps->ammoclip[BG_FindClipForWeapon(weaponNum)] < 1 &&
			    (gun.frame == media->animations[0].firstFrame ||
			     gun.oldframe == media->animations[0].firstFrame))
			{
				gun.frame = gun.oldframe = media->animations[1].firstFrame;
			}
			/* Original UT scoped/bolt/persistent-state frame suppression. */
			if ((tceDef->bolt &&
			     (cg.predictedPlayerState.stats[STAT_TCE_WEAPON_FLAGS] & 4) &&
			     (animation == 2 || animation == 3 || animation == 4)) ||
			    (tceDef->loadoutWeight && cg.predictedPlayerState.persistant[10] > 0 &&
			     tceDef->unknown_0f8[6] &&
			     (animation == 0 || animation == 2 || animation == 3 || animation == 4)) ||
			    (tceDef->scoped > 1.0f && cg.tceAimActive && cg_portalScopes.integer &&
			     (animation == 0 || animation == 2 || animation == 3 || animation == 4)))
			{
				gun.frame = gun.oldframe = media->animations[0].firstFrame;
			}
			if ((cg.predictedPlayerState.eFlags & 0x00100000) && // Line 1955
			    (TCE_IS_HAND_GRENADE(weaponNum) || weaponNum == 30) &&
			    (animation == 2 || animation == 3 || animation == 4))
			{
				return;
			} // Line 1960
		}


		/* Windows300702dc..300703ff: offset uses the unshortened UT parent
		 * axes; only the rendered UT gun is shortened afterwards. */
		if (!cg.renderingThirdPerson && weaponNum > 0 && weaponNum < TCE_MAX_WEAPONS)
		{
			tce_weaponOffset_t state; vec3_t offset, secondary; float tactical;
			const tce_weaponInfo_t *media = tceMedia;
			memset(&state, 0, sizeof(state)); state.time = cg.time; state.aimTime = cg.zoomTime;
			state.aiming                                 = cg.tceAimActive &&
				!(cg.predictedPlayerState.eFlags & EF_DUCK_TIER);
			state.secondaryAiming                        = cg.tceAimWeaponLatch;
			state.secondaryAimTime                       = cg.tceSecondaryAimTime;
			state.gunPosition                            = cg_gunPosition.integer;
			state.developer                              = developer.integer;
			state.developerOffset[0]                     = cg_tacX.value;
			state.developerOffset[1]                     = cg_tacY.value;
			state.developerOffset[2]                     = cg_tacZ.value;
			if (cg.tceWeaponTransitionValid && cg.tceWeaponTransitionWeapon == weaponNum &&
			    cg.tceWeaponTransitionAlternate == alternate)
			{
				VectorCopy(cg.tceWeaponTransitionViewOffset, state.gunViewOffset);
				VectorCopy(cg.tceWeaponTransitionAimOffset, state.gunAimOffset);
			}
			else
			{
				CG_TCEWeaponProfileOffsets(weaponNum, alternate, state.gunViewOffset, state.gunAimOffset);
			}
			TCE_CG_EliteFPWeaponOffset(weaponNum, &state, parent->axis, offset, secondary, &tactical, NULL);
			VectorCopy(secondary, tceSecondaryOffset);
			cg.tceTacticalScale = tactical;
			if (BG_CheckUTWeapon(weaponNum))
			{
				float wallAmount = cg.pmext.tceWeaponWallAmount;
#if defined(__linux__)
				/* Native FCOM/JE retains the default for zero and NaN. */
				float shorten = media->foreShorten > 0.f || media->foreShorten < 0.f ? media->foreShorten : 1.f;
#else
				float shorten = media->foreShorten != 0?media->foreShorten:1.f;
#endif
				if (wallAmount < 0.f) wallAmount = 0.f;
				if (wallAmount > 1.f) wallAmount = 1.f;
				if (cg_gun_foreshorten.value > 0.f)
				{
					shorten = cg_gun_foreshorten.value;
				}
				shorten *= 1.f + (media->foreshortenCollisionMax - 1.f) * wallAmount;
				VectorScale(gun.axis[0], shorten, gun.axis[0]); gun.nonNormalizedAxes = qtrue;
			}
			else
			{
				VectorAdd(parent->origin, offset, parent->origin);
			}
			VectorAdd(gun.origin, offset, gun.origin);
		}
	}
	else
	{
		drawpart = qtrue;
	}
	if ((!ps || cg.renderingThirdPerson) && (developer.integer || tceDef->maxammo > 2))
	{
		vec3_t adjustment;
		float  scale = tceDef->maxammo > 2 ? 1.075f : 1.0f;
#if defined(__linux__)
		long double shifted[3];
		int component;
		for (component = 0; component < 3; ++component)
		{
			shifted[component] = gun.origin[component];
		}
		VectorSet(adjustment, cg_gun_x.value + 0.f, cg_gun_y.value + 0.f,
		          cg_gun_z.value + (tceDef->maxammo > 2 ? -1.0f : 0.0f));
#else
		VectorSet(adjustment, cg_gun_x.value, cg_gun_y.value,
		          cg_gun_z.value + (tceDef->maxammo > 2 ? -1.0f : 0.0f));
#endif
		for (i = 0; i < 3; ++i)
		{
#if defined(__linux__)
			/* Original keeps all three sums across the axis-scaling loop. */
			for (component = 0; component < 3; ++component)
			{
				shifted[component] += component == 2 ? (long double)adjustment[i] * gun.axis[i][component]
				                                   : (long double)gun.axis[i][component] * adjustment[i];
			}
#else
			VectorMA(gun.origin, adjustment[i], gun.axis[i], gun.origin);
#endif
			VectorScale(gun.axis[i], scale, gun.axis[i]);
		}
#if defined(__linux__)
		for (component = 0; component < 3; ++component)
		{
			gun.origin[component] = (float)shifted[component];
		}
#endif
	}
	/* Non-portal scopes hide the model but still consume the shot's casing
	 * at its original tag before returning. */
	if (ps && !cg.renderingThirdPerson && cg.tceAimActive &&
	    tceDef->scoped > 1.f && !cg_portalScopes.integer)
	{
		if (flashlightActive)
		{
			qboolean flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource, &gun, "tag_light");
			if (!flashlightSourceValid)
			{
				flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource, &gun, "tag_flash");
			}
			if (!flashlightSourceValid)
			{
				flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource, parent,
				                                                       BG_IsAkimboWeapon(weaponNum) && !cent->akimboFire ?
				                                                       "tag_flash2" : "tag_flash");
			}
			if (flashlightSourceValid)
			{
				CG_AddWeaponFlashlight(&flashlightSource, cent, qtrue,
				                       isPlayer && !cg.renderingThirdPerson);
			}
		}
		if (cent->tceEjectPending)
		{
			tce_brassContext_t context;
			localEntity_t      *fragment;
			qboolean           tagsInMain = tceMedia->tagsInMain != 0;
			if (tagsInMain)
			{
				refEntity_t casing;
				memset(&casing, 0, sizeof(casing));
				CG_PositionRotatedEntityOnTag(&casing, &gun, "tag_weapon");
				VectorCopy(casing.origin, ejectBrassCasingOrigin);
			}
			memset(&context, 0, sizeof(context));
			context.weapon = weaponNum;
			VectorCopy(cent->tceEntityMotion, context.entityVelocity);
			context.sizeVariant = tceSmokeNewBBox;
			fragment            = TCE_CG_AddEjectBrass(&gun, cent, &context, isPlayer, tagsInMain);
			if (fragment)
			{
				fragment->tceFragment = qtrue;
			}
			cent->tceEjectPending = 0;
		}
		return;
	}

	if (drawpart)
	{
		if (weaponNum == 12)
		{
			if (ps)
			{
				if (cgs.clientinfo[ps->clientNum].skill[SK_SIGNALS] >= 1)
				{
					gun.customShader = weapon->modModels[0];
				}
			}
			else
			{
				if (cgs.clientinfo[cent->currentState.clientNum].skill[SK_SIGNALS] >= 1)
				{
					gun.customShader = weapon->modModels[0];
				}
			}
		}
		if (!ps)
		{
			if (weaponNum == 11)
			{
				if (cgs.clientinfo[cent->currentState.clientNum].skill[SK_FIRST_AID] >= 3)
				{
					gun.customShader = weapon->modModels[0];
				}
			}
		}
		CG_AddWeaponWithPowerups(&gun, cent->currentState.powerups, ps, cent);
	}

	if (!ps && alternate && drawpart)
	{
		team_t team = cgs.clientinfo[cent->currentState.clientNum].team;
		if (weaponNum != 27 && (cent->currentState.powerups & (1 << PW_OPS_DISGUISED)))
			team = team == TEAM_AXIS ? TEAM_ALLIES : TEAM_AXIS;
		for (i = 0; i < W_MAX_PARTS; ++i)
		{
			const partModel_t *part = &weapon->partModels[W_TP_MODEL][i];
			refEntity_t attachment;
			int flags = tceMedia->partModels[W_TP_MODEL][i].modFlags;
			int slot = gearDef.slot[weaponNum];
			int first = slot == 1 ? 2 : 0x20;
			int second = slot == 1 ? 4 : 0x40;
			int equipment = cent->currentState.effect3Time;
			if (!part->model)
				continue;
			if (flags && (slot == 1 || slot == 2) &&
			    (((flags & 1) && !(equipment & first)) ||
			     ((flags & 2) && (equipment & first)) ||
			     ((flags & 4) && !(equipment & second)) ||
			     ((flags & 8) && (equipment & second))))
				continue;
			memset(&attachment, 0, sizeof(attachment));
			attachment.hModel = part->model;
			attachment.customSkin = (team == TEAM_AXIS || team == TEAM_ALLIES) && part->skin[team] ?
			                        part->skin[team] : part->skin[0];
			attachment.renderfx = gun.renderfx;
			attachment.shadowPlane = gun.shadowPlane;
			VectorCopy(gun.lightingOrigin, attachment.lightingOrigin);
			CG_PositionEntityOnTag(&attachment, &gun, part->tagName, 0, NULL);
			CG_AddWeaponWithPowerups(&attachment, cent->currentState.powerups, NULL, cent);
		}
	}

	if ((!ps || cg.renderingThirdPerson) &&
	    (weaponNum == 37 || weaponNum == 53 || weaponNum == 38 || weaponNum == 54))
	{
		// add to other hand as well
		CG_PositionEntityOnTag(&gun, parent, "tag_weapon2", 0, NULL);
		CG_AddWeaponWithPowerups(&gun, cent->currentState.powerups, ps, cent);
	}

	// ydnar: test hack
	//%	if( weaponNum == 1 )
	//%		trap_R_AddLightToScene( gun.origin, 512, 1.5, 1.0, 1.0, 1.0, 0, 0 );

	{
		refEntity_t brass;
		qboolean    dual = BG_IsAkimboWeapon(weaponNum);
		memset(&brass, 0, sizeof(brass));
		if (isPlayer && !cg.renderingThirdPerson)
		{
			CG_PositionRotatedEntityOnTag(&brass, parent, !dual || akimboFire ? "tag_brass" : "tag_brass2");
			if (dual && !akimboFire)
			{
				VectorAdd(brass.origin, tceSecondaryOffset, brass.origin);
			}
		}
		else if (!ps || cg.renderingThirdPerson)
		{
			CG_PositionRotatedEntityOnTag(&brass, parent, !dual || akimboFire ? "tag_weapon" : "tag_weapon2");
		}
		if ((isPlayer && !cg.renderingThirdPerson) || !ps || cg.renderingThirdPerson)
		{
			VectorCopy(brass.origin, ejectBrassCasingOrigin);
		}
		if (cent->tceEjectPending && (!isPlayer || cg.renderingThirdPerson || ps) &&
		    (!ps || !BG_CheckUTWeapon(weaponNum) || dual))
		{
			if (!BG_CheckUTWeapon(weaponNum) && !dual)
			{
				if (weapon->ejectBrassFunc)
				{
					weapon->ejectBrassFunc(cent);
				}
			}
			else
			{
				tce_brassContext_t context;
				localEntity_t      *fragment;
				memset(&context, 0, sizeof(context));
				context.weapon      = weaponNum;
				context.sizeVariant = tceSmokeNewBBox;
				VectorCopy(cent->tceEntityMotion, context.entityVelocity);
				fragment = TCE_CG_AddEjectBrass(&gun, cent, &context, isPlayer, dual);
				if (fragment)
				{
					fragment->tceFragment = qtrue;
				}
			}
			cent->tceEjectPending = 0;
		}
	}

	memset(&barrel, 0, sizeof(barrel));
	VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
	barrel.shadowPlane = parent->shadowPlane;
	barrel.renderfx    = parent->renderfx;

	// add barrels
	// attach generic weapon parts to the first person weapon.
	// if a barrel should be attached for third person, add it in the (!ps) section below
	angles[YAW] = angles[PITCH] = 0;

	if (ps)
	{
		qboolean spunpart;

		for ( i = W_PART_1; i < W_MAX_PARTS; i++ )
		{
			if (weaponNum == 60 && (i == W_PART_4 || i == W_PART_5))
			{
				if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
				{
					continue;
				}
			}

			spunpart      = qfalse;
			barrel.hModel = weapon->partModels[W_FP_MODEL][i].model;

			if (weaponNum == 60)
			{
				if (i == W_PART_3)
				{
					if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
					{
						angles[PITCH] = angles[YAW] = 0.f;
						angles[ROLL]  = .8f * AngleNormalize180(cg.pmext.mountedWeaponAngles[YAW] - ps->viewangles[YAW]);
						spunpart      = qtrue;
					}
				}
				else if (i == W_PART_1 || i == W_PART_2)
				{
					if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
					{
						angles[YAW]   = angles[ROLL] = 0.f;
						angles[PITCH] = -.4f * AngleNormalize180(cg.pmext.mountedWeaponAngles[PITCH] - ps->viewangles[PITCH]);
						spunpart      = qtrue;
					}
				}
			}
			else if (weaponNum == 62)
			{

			}

			if (spunpart)
			{
				AnglesToAxis(angles, barrel.axis);
			}

			if (barrel.hModel)
			{
				if (spunpart)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->partModels[W_FP_MODEL][i].tagName);
				}
				else
				{
					if (BG_CheckUTWeapon(weaponNum) && (ps->eFlags & 0x01000000))
					{
						int component;
						/* The original mutates gun.origin once per drawable UT
						 * part. Do not hoist this cumulative displacement. */
						for (component = 0; component < 3; ++component)
						{
#if defined(__linux__)
							/* Keep the native x87 product until the origin store.
							 * Its Y/Z lower clamps also select -1 for NaN. */
							long double drift = (long double)cg.predictedPlayerState.velocity[component] * 0.0033333334140479565f;
							if (drift > 1.0L)
							{
								drift = 1.0L;
							}
							if (component == 0 ? drift < -1.0L : !(drift >= -1.0L))
							{
								drift = -1.0L;
							}
							gun.origin[component] = (float)((component == 2 ? drift + drift : drift * 4.0f) + gun.origin[component]);
#else
							float drift = cg.predictedPlayerState.velocity[component] * 0.0033333334140479565f;
							if (drift > 1.0f)
							{
								drift = 1.0f;
							}
							else if (drift < -1.0f)
							{
								drift = -1.0f;
							}
							gun.origin[component] += drift * (component == 2 ? 2.0f : 4.0f);
#endif
						}
					}
					if (!BG_CheckUTWeapon(weaponNum) && (weaponNum == 37 || weaponNum == 38) && i > 1 && tceRestoreDualFrames)
					{
						parent->frame    = tceDualFrame;
						parent->oldframe = tceDualOldFrame;
					}
					CG_PositionEntityOnTag(&barrel, BG_CheckUTWeapon(weaponNum)?&gun:parent, weapon->partModels[W_FP_MODEL][i].tagName, 0, NULL);
					if (!BG_CheckUTWeapon(weaponNum) && (weaponNum == 37 || weaponNum == 38) && i > 1)
					{
						VectorAdd(barrel.origin, tceSecondaryOffset, barrel.origin);
					}
				}

				if (BG_CheckUTWeapon(weaponNum) && i == 0 && tceMedia->tagsInMain)
				{
					memset(&tceBrassParent, 0, sizeof(tceBrassParent));
					tceBrassParent.hModel = barrel.hModel;
					VectorCopy(barrel.origin, tceBrassParent.origin);
					AxisCopy(barrel.axis, tceBrassParent.axis);
					tceBrassParentReady = qtrue;
				}
				/* Original part modFlags consume the selected gear slot and
				 * ps+0x10c (stats15). Other slots do not filter these flags. */
				{
					int flags  = tceMedia->partModels[W_FP_MODEL][i].modFlags;
					int slot   = gearDef.slot[weaponNum];
					int first  = slot == 1 ? 2 : 0x20;
					int second = slot == 1 ? 4 : 0x40;
					if (flags && (slot == 1 || slot == 2) &&
					    (((flags & 1) && !(ps->stats[15] & first)) ||
					     ((flags & 2) && (ps->stats[15] & first)) ||
					     ((flags & 4) && !(ps->stats[15] & second)) ||
					     ((flags & 8) && (ps->stats[15] & second))))
					{
						continue;
					}
				}
				drawpart = BG_CheckUTWeapon(weaponNum) ? qtrue :
				           CG_GetPartFramesFromWeap(cent, &barrel, parent, i, weapon);



				if (weaponNum == 60 && (i == W_PART_1 || i == W_PART_2))
				{
					if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
					{
						VectorMA(barrel.origin, .5f * angles[PITCH], cg.refdef_current->viewaxis[0], barrel.origin);
					}
				}

				if (drawpart)
				{
					if ((ps->persistant[PERS_TEAM] == TEAM_AXIS ||
					     (ps->persistant[PERS_TEAM] == TEAM_ALLIES && cent->currentState.powerups & (1 << PW_OPS_DISGUISED))) &&
					    weapon->partModels[W_FP_MODEL][i].skin[TEAM_AXIS])
					{
						barrel.customSkin = weapon->partModels[W_FP_MODEL][i].skin[TEAM_AXIS];
					}
					else if ((ps->persistant[PERS_TEAM] == TEAM_ALLIES ||
					          (ps->persistant[PERS_TEAM] == TEAM_AXIS && cent->currentState.powerups & (1 << PW_OPS_DISGUISED))) &&
					         weapon->partModels[W_FP_MODEL][i].skin[TEAM_ALLIES])
					{
						barrel.customSkin = weapon->partModels[W_FP_MODEL][i].skin[TEAM_ALLIES];
					}
					else
					{
						barrel.customSkin = weapon->partModels[W_FP_MODEL][i].skin[0];  // if not loaded it's 0 so doesn't do any harm
					}
					if ((weaponNum == 37 || weaponNum == 38) && i == 2)
					{
						barrel.customSkin = gun.customSkin;
					}

					if (weaponNum == 11 && i == W_PART_1)
					{
						if (cgs.clientinfo[ps->clientNum].skill[SK_FIRST_AID] >= 3)
						{
							barrel.customShader = weapon->modModels[0];
						}
					}

					{
						const tce_partModel_t *part = &tceMedia->partModels[W_FP_MODEL][i];
						qboolean              aimed = cg.tceAimActive && cg.tceAimComplete &&
						                              !cg.tceScopeBlocked && !cg.renderingThirdPerson;
						qboolean              muzzlePartDrawn;
						if (aimed && cg_portalScopes.integer && tceDef->scoped > 1.f)
						{
							muzzlePartDrawn = !part->portalScope && !part->noPortalScope;
						}
						else
						{
							muzzlePartDrawn = !(part->tacView && !aimed) && !(part->noTacView && aimed);
						}
						if (flashlightActive && muzzlePartDrawn &&
						    !flashlightBarrelLightValid && CG_FlashlightHasTag(&barrel, "tag_light"))
						{
							flashlightAttachment = barrel;
							flashlightBarrelLightValid = qtrue;
						}
						if (flashlightActive && muzzlePartDrawn &&
						    !flashlightBarrelFlashValid && CG_FlashlightHasTag(&barrel, "tag_flash"))
						{
							flashlightFlashAttachment = barrel;
							flashlightBarrelFlashValid = qtrue;
						}
						if (muzzlePartDrawn && ps && isPlayer && !cg.renderingThirdPerson &&
						    !cg.tcePortalScopeRendering &&
						    !muzzleBarrelValid && trap_R_LerpTag(&muzzleTag, &barrel, "tag_flash", 0) >= 0)
						{
							muzzleBarrel = barrel;
							muzzleBarrelValid = qtrue;
						}
						if (aimed && cg_portalScopes.integer && tceDef->scoped > 1.f)
						{
							if (part->portalScope)
							{
								/* The native capture updates these fields only; frame,
								 * interpolation and remaining renderer state persist. */
								VectorCopy(barrel.lightingOrigin, cg.tcePortalScopeEntity.lightingOrigin);
								cg.tcePortalScopeEntity.shadowPlane = barrel.shadowPlane;
								cg.tcePortalScopeEntity.renderfx = barrel.renderfx;
								cg.tcePortalScopeEntity.hModel = barrel.hModel;
								AxisCopy(barrel.axis, cg.tcePortalScopeEntity.axis);
								VectorCopy(barrel.origin, cg.tcePortalScopeEntity.origin);
								cg.tcePortalScopeEntity.customShader = barrel.customShader;
								cg.tcePortalScopeEntity.customSkin = barrel.customSkin;
							}
							else if (muzzlePartDrawn)
							{
								CG_AddWeaponWithPowerups(&barrel, cent->currentState.powerups, ps, cent);
							}
						}
						else if (muzzlePartDrawn)
						{
							CG_AddWeaponWithPowerups(&barrel, cent->currentState.powerups, ps, cent);
						}
					}

					if (weaponNum == 28 && i == W_PART_1)
					{
						float       rangeSquared;
						qboolean    inRange;
						refEntity_t satchelDetPart;

						if (cg.satchelCharge)
						{
							rangeSquared = DistanceSquared(cg.satchelCharge->lerpOrigin, cg.predictedPlayerEntity.lerpOrigin);
						}
						else
						{
							rangeSquared = Square(2001.f);
						}

						if (rangeSquared <= Square(2000))
						{
							inRange = qtrue;
						}
						else
						{
							inRange = qfalse;
						}

						memset(&satchelDetPart, 0, sizeof(satchelDetPart));
						VectorCopy(parent->lightingOrigin, satchelDetPart.lightingOrigin);
						satchelDetPart.shadowPlane = parent->shadowPlane;
						satchelDetPart.renderfx    = parent->renderfx;

						satchelDetPart.hModel = weapon->modModels[0];
						CG_PositionEntityOnTag(&satchelDetPart, &barrel, "tag_rlight", 0, NULL);
						satchelDetPart.customShader = inRange ? weapon->modModels[2] : weapon->modModels[3];
						CG_AddWeaponWithPowerups(&satchelDetPart, cent->currentState.powerups, ps, cent);

						CG_PositionEntityOnTag(&satchelDetPart, &barrel, "tag_glight", 0, NULL);
						satchelDetPart.customShader = inRange ? weapon->modModels[5] : weapon->modModels[4];
						CG_AddWeaponWithPowerups(&satchelDetPart, cent->currentState.powerups, ps, cent);

						satchelDetPart.hModel = weapon->modModels[1];
						angles[PITCH]         = angles[ROLL] = 0.f;
						if (inRange)
						{
							angles[YAW] = -30.f + (60.f * (rangeSquared / Square(2000)));
						}
						else
						{
							angles[YAW] = 30.f;
						}
						AnglesToAxis(angles, satchelDetPart.axis);
						CG_PositionRotatedEntityOnTag(&satchelDetPart, &barrel, "tag_needle");
						satchelDetPart.customShader = weapon->modModels[2];
						CG_AddWeaponWithPowerups(&satchelDetPart, cent->currentState.powerups, ps, cent);
					}
					else if (weaponNum == 60 && i == W_PART_3)
					{
						if (ps && !cg.renderingThirdPerson && cg.predictedPlayerState.weaponstate != WEAPON_RAISING)
						{
							refEntity_t bipodLeg;

							memset(&bipodLeg, 0, sizeof(bipodLeg));
							VectorCopy(parent->lightingOrigin, bipodLeg.lightingOrigin);
							bipodLeg.shadowPlane = parent->shadowPlane;
							bipodLeg.renderfx    = parent->renderfx;

							bipodLeg.hModel = weapon->partModels[W_FP_MODEL][3].model;
							CG_PositionEntityOnTag(&bipodLeg, &barrel, "tag_barrel4", 0, NULL);
							CG_AddWeaponWithPowerups(&bipodLeg, cent->currentState.powerups, ps, cent);

							bipodLeg.hModel = weapon->partModels[W_FP_MODEL][4].model;
							CG_PositionEntityOnTag(&bipodLeg, &barrel, "tag_barrel5", 0, NULL);
							CG_AddWeaponWithPowerups(&bipodLeg, cent->currentState.powerups, ps, cent);
						}
					}
				}
			}
		}
	}

	/* TC custom weapons defer ejection until their animated tag exists.
	 * The local third-person entity must not consume the first-person event. */
	if (weaponNum > 0 && weaponNum < TCE_MAX_WEAPONS && cent->tceEjectPending && ps)
	{
		const refEntity_t *ejectParent = &gun;
		if (ps && tceMedia->tagsInMain)
		{
			ejectParent = tceBrassParentReady?&tceBrassParent:NULL;
		}
		if (ejectParent)
		{
			tce_brassContext_t context;
			localEntity_t      *fragment;
			memset(&context, 0, sizeof(context)); context.weapon = weaponNum;
			VectorCopy(cent->tceEntityMotion, context.entityVelocity);
			context.sizeVariant = tceSmokeNewBBox;
			fragment            = TCE_CG_AddEjectBrass(ejectParent, cent, &context, isPlayer, qfalse);
			if (fragment)
			{
				fragment->tceFragment = qtrue;
				if (cg_debugEvents.integer == 2)
				{
					CG_Printf("TCE brass entity %d weapon %d frame %d origin %.2f %.2f %.2f\n",
					          cent->currentState.number, weaponNum, ejectParent->frame,
					          fragment->refEntity.origin[0], fragment->refEntity.origin[1], fragment->refEntity.origin[2]);
				}
			}
			cent->tceEjectPending = 0;
		}
	}

	/* TC has no SDK rifle-scope/riflegrenade attachment block here. */

	// make sure we aren't looking at cg.predictedPlayerEntity for LG
	nonPredictedCent = &cg_entities[cent->currentState.clientNum];

	// if the index of the nonPredictedCent is not the same as the clientNum
	// then this is a fake player (like on the single player podiums), so
	// go ahead and use the cent
	if ((nonPredictedCent - cg_entities) != cent->currentState.clientNum)
	{
		nonPredictedCent = cent;
	}

	// add the flash
	memset(&flash, 0, sizeof(flash));
	VectorCopy(parent->lightingOrigin, flash.lightingOrigin);
	flash.shadowPlane = parent->shadowPlane;
	flash.renderfx    = parent->renderfx;

	if (ps)
	{
		flash.hModel = weapon->flashModel[W_FP_MODEL];
	}
	else
	{
		flash.hModel = weapon->flashModel[W_TP_MODEL];
	}

	angles[YAW]   = 0;
	angles[PITCH] = 0;
	angles[ROLL]  = crandom() * 10;
	AnglesToAxis(angles, flash.axis);

	if (/*isPlayer &&*/ BG_IsAkimboWeapon(weaponNum))
	{
		if (!ps || cg.renderingThirdPerson)
		{
			if (!cent->akimboFire)
			{
				CG_PositionRotatedEntityOnTag(&flash, parent, "tag_weapon");
				VectorMA(flash.origin, 10, flash.axis[0], flash.origin);
			}
			else
			{
				CG_PositionRotatedEntityOnTag(&flash, &gun, "tag_flash");
			}
		}
		else
		{
			if (!cent->akimboFire)
			{
				CG_PositionRotatedEntityOnTag(&flash, parent, "tag_flash2");

			}
			else
			{
				CG_PositionRotatedEntityOnTag(&flash, parent, "tag_flash");
				VectorAdd(flash.origin, tceSecondaryOffset, flash.origin);
			}
		}
	}
	else
	{
		CG_PositionRotatedEntityOnTag(&flash,
		                              (tceMedia->tagsInMain && isPlayer && !cg.renderingThirdPerson && tceBrassParentReady)
		    ? &tceBrassParent : &gun, "tag_flash");
	}

	if (flashlightActive)
	{
		qboolean flashlightSourceValid = qfalse;
		if (flashlightBarrelLightValid)
		{
			flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource,
			                                                   &flashlightAttachment, "tag_light");
		}
		if (!flashlightSourceValid)
		{
			flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource, &gun, "tag_light");
		}
		if (!flashlightSourceValid && flashlightBarrelFlashValid)
		{
			flashlightSourceValid = CG_FlashlightPositionOnTag(&flashlightSource,
			                                                   &flashlightFlashAttachment, "tag_flash");
		}
		if (!flashlightSourceValid)
		{
			flashlightSource = flash;
			flashlightSourceValid = qtrue;
		}
		if (flashlightSourceValid &&
		    !(isPlayer && !cg.renderingThirdPerson && !ps && !cg.tcePortalScopeRendering))
		{
			CG_AddWeaponFlashlight(&flashlightSource, cent,
			                      ps && !cg.renderingThirdPerson,
			                      isPlayer && !cg.renderingThirdPerson);
		}
	}

	if (ps && isPlayer && cg.snap &&
	    cent->currentState.clientNum == cg.snap->ps.clientNum &&
	    !cg.renderingThirdPerson && !cg.tcePortalScopeRendering)
	{
		if (muzzleBarrelValid && (!BG_IsAkimboWeapon(weaponNum) || cent->akimboFire))
		{
			memset(&muzzleFlash, 0, sizeof(muzzleFlash));
			CG_PositionRotatedEntityOnTag(&muzzleFlash, &muzzleBarrel, "tag_flash");
			if (BG_IsAkimboWeapon(weaponNum))
			{
				VectorAdd(muzzleFlash.origin, tceSecondaryOffset, muzzleFlash.origin);
			}
			VectorCopy(muzzleFlash.origin, cg.tceViewMuzzleOrigin);
		}
		else
		{
			VectorCopy(flash.origin, cg.tceViewMuzzleOrigin);
		}
		cg.tceViewMuzzleValid = qtrue;
	}

	// store this position for other cgame elements to access
	cent->pe.gunRefEnt      = gun;
	cent->pe.gunRefEntFrame = cg.clientFrame;

	if ((weaponNum == 66) && (nonPredictedCent->currentState.eFlags & EF_FIRING))
	{
		// continuous flash

	}
	else
	{

		// continuous smoke after firing
#define BARREL_SMOKE_TIME 1000

		if (ps || cg.renderingThirdPerson || !isPlayer)
		{
			if (weaponNum == 10 || weaponNum == 31 || weaponNum == 62)
			{
				// hot smoking gun
				if (TCE_SubInt32(cg.time, cent->overheatTime) < 3000)
				{
					if (!(rand() % 3))
					{
						float alpha;
#if defined(__linux__)
						alpha = CG_WeaponSmokeAlpha(TCE_SubInt32(cg.time, cent->overheatTime),
						                            0.00033333332976326346f);
#else
						alpha  = 1.0f - ((float)(TCE_SubInt32(cg.time, cent->overheatTime)) / 3000.0f);
						alpha *= 0.25f;     // .25 max alpha
#endif
						CG_ParticleImpactSmokePuffExtended(cgs.media.smokeParticleShader, flash.origin, 1000, 8, 20, 30, alpha, 8.f);
					}
				}

			}
			else if (weaponNum == 65 || weaponNum == 46)
			{
				if (TCE_SubInt32(cg.time, cent->muzzleFlashTime) < BARREL_SMOKE_TIME)
				{
					if (!(rand() % 5))
					{
						float alpha;
#if defined(__linux__)
						alpha = CG_WeaponSmokeAlpha(TCE_SubInt32(cg.time, cent->muzzleFlashTime),
						                            0.0010000000474974513f);
#else
						alpha  = 1.0f - ((float)(TCE_SubInt32(cg.time, cent->muzzleFlashTime)) / (float)BARREL_SMOKE_TIME); // what fraction of BARREL_SMOKE_TIME are we at
						alpha *= 0.25f;     // .25 max alpha
#endif
						CG_ParticleImpactSmokePuffExtended(cgs.media.smokeParticleShader, flash.origin, 1000, 8, 20, 30, alpha, 8.f);
					}
				}
			}
		}

		if (weaponNum == 60)
		{
			if (ps && !cg.renderingThirdPerson && cg.time - cent->muzzleFlashTime < 800)
			{
				CG_ParticleImpactSmokePuffExtended(cgs.media.smokeParticleShader, flash.origin, 700, 16, 20, 30, .12f, 4.f);
			}
		}

		// Original non-continuous flash expires even for a stopped flamer.
		if (TCE_SubInt32(cg.time, cent->muzzleFlashTime) > 30)
		{
			return;
		}

	}

	// weapons that don't need to go any further as they have no flash or light
	if (weaponNum == 4 ||
	    weaponNum == 9 ||
	    weaponNum == 1 ||
	    weaponNum == 15 ||
	    weaponNum == 55 ||
	    weaponNum == 56 ||
	    weaponNum == 26 ||
	    weaponNum == 27 ||
	    weaponNum == 28 ||
	    weaponNum == 29 ||
	    weaponNum == 30 ||
	    weaponNum == 11 || // First line
	    weaponNum == 61 ||
	    TCE_IS_HAND_GRENADE(weaponNum)
	    )
	{
		return;
	}

	/* Original world exposure modulates the flash, with a longer recent
	 * aim-transition window only for weapon46. */
	if (flash.hModel && weaponNum != 66)
	{
		int lifetime = ps && !cg.renderingThirdPerson && weaponNum == 46 &&
		               TCE_SubInt32(cg.time, cg.zoomTime) < 600 ? 50 : 30;
		byte color = TCE_WeaponFlashColor(cg.tceSparkIntensity);
		flash.shaderRGBA[0] = flash.shaderRGBA[1] = flash.shaderRGBA[2] = color;
		flash.shaderRGBA[3] = 255;
		if (TCE_SubInt32(cg.time, cent->muzzleFlashTime) < lifetime)
		{
			trap_R_AddRefEntityToScene(&flash);
		}
	}

	// Ridah, zombie fires from his head
	//if (CG_MonsterUsingWeapon( cent, AICHAR_ZOMBIE, WP_MONSTER_ATTACK1 )) {
	//	CG_PositionEntityOnTag( &flash, parent, parent->hModel, "tag_head", NULL);
	//}

	if (ps || cg.renderingThirdPerson || !isPlayer)
	{
		// ydnar: no flamethrower flame on prone moving
		// ydnar: or dead players
		if (firing && !(cent->currentState.eFlags & (EF_PRONE_MOVING | EF_DEAD)))
		{
			// Ridah, Flamethrower effect
			CG_FlamethrowerFlame(cent, flash.origin);

		}
		else
		{
			if (weaponNum == 66)
			{
				vec3_t angles;
				AxisToAngles(flash.axis, angles);
// JPW NERVE
				weaponNum = BG_FindAmmoForWeapon(66);
				if (ps)
				{
					if (ps->ammoclip[weaponNum])
					{
						CG_FireFlameChunks(cent, flash.origin, angles, 1.0, qfalse);
					}
				}
				else
				{
					CG_FireFlameChunks(cent, flash.origin, angles, 1.0, qfalse);
				}
// jpw
			}
		}
	}

	/* CG_AddPlayerWeapon3006f4b0: consume the shot's deferred muzzle smoke
	 * only in the view which owns this weapon; underwater/intermission shots
	 * still consume the request rather than displaying it on a later frame. */
	if (cent->tceFireEffectPending && (ps || cg.renderingThirdPerson ||
	                                   cent->currentState.number != cg.predictedPlayerState.clientNum))
	{
		if (cgs.gamestate != 3)
		{
			vec3_t                    direction, smokeOrigin;
			tce_impactParticleMedia_t media;
			int                       type;
			float                     alpha = 1.0f;
			AngleVectors(cent->lerpAngles, direction, NULL, NULL);
			VectorNormalize(direction);
			VectorMA(flash.origin, 18.0f, direction, smokeOrigin);
			if (!(trap_CM_PointContents(smokeOrigin, 0) & CONTENTS_WATER))
			{
				if (!ps || cg.renderingThirdPerson)
				{
					type = weaponDef[cent->currentState.weapon].unknown_1b0 == 2 ? 40 : 37;
					if (type == 37)
					{
						alpha = 0.6f;
					}
				}
				else
				{
					type = weaponDef[cent->currentState.weapon].unknown_1b0 == 2 ? 39 : 41;
					VectorCopy(flash.origin, smokeOrigin);
				}
				media.blood  = cgs.media.bloodTrailShader;
				media.smoke3 = cgs.media.tceImpactSmokePuff3;
				media.smoke4 = cgs.media.tceImpactSmokePuff4;
				TCE_CG_ParticleTest(smokeOrigin, direction, 0, type, alpha, &media);
			}
		}
		cent->tceFireEffectPending = 0;
	}
}

enum
{
	TCE_WEAPON_CONTACT_METAL,
	TCE_WEAPON_CONTACT_WOOD,
	TCE_WEAPON_CONTACT_GLASS,
	TCE_WEAPON_CONTACT_CONCRETE
};

enum
{
	TCE_WEAPON_CONTACT_SLOW,
	TCE_WEAPON_CONTACT_FAST
};

static int CG_TCEWeaponContactMaterial(int surfaceFlags)
{
	if (surfaceFlags & SURF_METAL) return TCE_WEAPON_CONTACT_METAL;
	if (surfaceFlags & SURF_WOOD) return TCE_WEAPON_CONTACT_WOOD;
	if (surfaceFlags & SURF_GLASS) return TCE_WEAPON_CONTACT_GLASS;
	return TCE_WEAPON_CONTACT_CONCRETE;
}

static void CG_TCEWeaponContactFeedback(playerState_t *ps, vec3_t angles)
{
	trace_t trace;
	vec3_t right, up, aimAngles, aimForward;
	float reach, distance, closingSpeed = 0.f, step, wallAmount;
	int material, sample, elapsed, i;
	sfxHandle_t sound = 0;
	int hitFound;
	qboolean contact, wasContact, fastStrike = qfalse, applyStrike = qfalse;
	static vec3_t previousAimForward;
	static qboolean previousAimValid;

	if (!ps || ps != &cg.predictedPlayerState || !cg.snap ||
	    !TCE_WeaponWallFirearm(ps->weapon))
	{
		return;
	}
	reach = BG_GetMD3CollisionReach(ps->weapon);
	if (ps->stats[STAT_TCE_WEAPON_FLAGS] & 4)
	{
		reach *= BG_GetMD3AdsCollisionScale(ps->weapon);
	}
	if (!(reach > 0.f))
	{
		return;
	}
	if (cg.refdef_current)
	{
		vectoangles(cg.refdef_current->viewaxis[0], aimAngles);
	}
	else
	{
		VectorCopy(ps->viewangles, aimAngles);
	}
	aimAngles[ROLL] = 0.f;
	wallAmount = TCE_WeaponWallTraceFan(ps, aimAngles,
	                                    0,
	                                    CG_Trace, &trace, &distance, &hitFound,
	                                    NULL);
	contact = hitFound && wallAmount > 0.f;
	if (contact && trace.entityNum >= 0 && trace.entityNum < cgs.maxclients)
	{
		contact = qfalse;
	}
	if (!contact)
	{
		distance = reach;
	}
	AngleVectors(aimAngles, aimForward, right, up);
	if (!cg.tceWeaponContactInitialized)
	{
		cg.tceWeaponContactMaterial = -1;
		cg.tceWeaponContactDistance = reach;
		cg.tceWeaponContactLastTime = cg.time;
		cg.tceWeaponContactInitialized = qtrue;
		previousAimValid = qfalse;
	}
	elapsed = cg.time - cg.tceWeaponContactLastTime;
	if (elapsed < 0) elapsed = 0;
	if (elapsed > 50) elapsed = 50;
	cg.tceWeaponContactLastTime = cg.time;
	step = (float)elapsed * .001f;
	wasContact = cg.tceWeaponContactMaterial >= 0;
	if (contact && step > 0.f)
	{
		closingSpeed = (cg.tceWeaponContactDistance - distance) / step;
		if (closingSpeed < 0.f) closingSpeed = 0.f;
	}
	if (contact)
	{
		float velocitySpeed = -DotProduct(ps->velocity, trace.plane.normal);
		if (velocitySpeed > closingSpeed) closingSpeed = velocitySpeed;
		if (previousAimValid && step > 0.f)
		{
			vec3_t aimVelocity;
			VectorSubtract(aimForward, previousAimForward, aimVelocity);
			VectorScale(aimVelocity, reach / step, aimVelocity);
			velocitySpeed = -DotProduct(aimVelocity, trace.plane.normal);
			if (velocitySpeed > closingSpeed) closingSpeed = velocitySpeed;
		}
	}
	VectorCopy(aimForward, previousAimForward);
	previousAimValid = qtrue;
	material = contact ? CG_TCEWeaponContactMaterial(trace.surfaceFlags) : -1;
	if (contact)
	{
		qboolean entered = !wasContact || material != cg.tceWeaponContactMaterial;
		if (entered)
		{
			applyStrike = qtrue;
		}
		fastStrike = closingSpeed >= 180.f;
		if (fastStrike)
		{
			if (!cg.tceWeaponContactLastStrikeTime ||
			    cg.time - cg.tceWeaponContactLastStrikeTime >= 220)
			{
				sample = TCE_WEAPON_CONTACT_FAST;
				cg.tceWeaponContactLastStrikeTime = cg.time;
				applyStrike = qtrue;
			}
			else
			{
				sample = -1;
			}
		}
		else if (entered || !cg.tceWeaponContactLastSoundTime ||
		         cg.time - cg.tceWeaponContactLastSoundTime >= 500)
		{
			sample = TCE_WEAPON_CONTACT_SLOW;
			applyStrike = entered;
		}
		else
		{
			sample = -1;
		}
		if (sample >= 0)
		{
			sound = cgs.media.tceWeaponContact[material][sample];
			cg.tceWeaponContactLastSoundTime = cg.time;
			if (sound)
			{
				trap_S_StartSound(trace.endpos, ENTITYNUM_WORLD, CHAN_AUTO, sound);
			}
		}
		if (applyStrike)
		{
			float impulse = fastStrike ? 1.f : .35f;
			float side = DotProduct(trace.plane.normal, right);
			float vertical = DotProduct(trace.plane.normal, up);
			cg.tceWeaponContactSpringVelocity[YAW] += side * 55.f * impulse;
			cg.tceWeaponContactSpringVelocity[ROLL] +=
				(-side * 75.f + vertical * 55.f) * impulse;
			cg.tceWeaponContactSpringVelocity[PITCH] -=
				vertical * 55.f * impulse;
		}
	}
	cg.tceWeaponContactMaterial = material;
	cg.tceWeaponContactDistance = distance;
	if (step > 0.f)
	{
		const float omega = 20.f;
		const float decay = expf(-omega * step);
		for (i = 0; i < 3; ++i)
		{
			float displacement = cg.tceWeaponContactSpring[i];
			float coefficient = cg.tceWeaponContactSpringVelocity[i] +
			                    omega * displacement;
			cg.tceWeaponContactSpring[i] =
				(displacement + coefficient * step) * decay;
			cg.tceWeaponContactSpringVelocity[i] =
				(cg.tceWeaponContactSpringVelocity[i] -
				 omega * coefficient * step) * decay;
		}
	}
	if (cg.tceWeaponContactSpring[YAW] > 4.f) cg.tceWeaponContactSpring[YAW] = 4.f;
	if (cg.tceWeaponContactSpring[YAW] < -4.f) cg.tceWeaponContactSpring[YAW] = -4.f;
	if (cg.tceWeaponContactSpring[ROLL] > 4.f) cg.tceWeaponContactSpring[ROLL] = 4.f;
	if (cg.tceWeaponContactSpring[ROLL] < -4.f) cg.tceWeaponContactSpring[ROLL] = -4.f;
	if (cg.tceWeaponContactSpring[PITCH] > 4.f) cg.tceWeaponContactSpring[PITCH] = 4.f;
	if (cg.tceWeaponContactSpring[PITCH] < -4.f) cg.tceWeaponContactSpring[PITCH] = -4.f;
	angles[YAW] += cg.tceWeaponContactSpring[YAW];
	angles[ROLL] += cg.tceWeaponContactSpring[ROLL];
	angles[PITCH] += cg.tceWeaponContactSpring[PITCH];
}

/*
==============
CG_AddViewWeapon

Add the weapon, and flash for the player's view
==============
*/
void CG_AddViewWeapon(playerState_t *ps)
{
	refEntity_t  hand;
	vec3_t       angles;
	vec3_t       gunoff;
	weaponInfo_t *weapon;
	cg.tceViewMuzzleValid = qfalse;
	/* Portal capture is a native adapter cache; clear before every view pass. */
	cg.tcePortalScopeEntity.hModel = 0;

	if (ps->persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		return;
	}

	if (ps->pm_type == PM_INTERMISSION)
	{
		return;
	}

	// no gun if in third person view
	if (cg.renderingThirdPerson)
	{
		return;
	}

	if (cg.editingSpeakers)
	{
		return;
	}

	// allow the gun to be completely removed
	if (!cg_drawGun.integer && developer.integer)
	{
		vec3_t origin;

		//bani - #589
		if (cg.predictedPlayerState.eFlags & EF_FIRING && !(cg.predictedPlayerState.eFlags & (EF_MG42_ACTIVE | EF_MOUNTEDTANK)))
		{
			// special hack for flamethrower...
#if defined(__linux__)
			int component;
			for (component = 0; component < 3; ++component)
			{
				origin[component] = (float)(((long double)cg.refdef_current->viewaxis[0][component] * 18.f
				                                  + cg.refdef_current->vieworg[component])
				                                 + (long double)cg.refdef_current->viewaxis[1][component] * -7.f
				                                 + (long double)cg.refdef_current->viewaxis[2][component] * -4.f);
			}
#else
			VectorCopy(cg.refdef_current->vieworg, origin);

			VectorMA(origin, 18, cg.refdef_current->viewaxis[0], origin);
			VectorMA(origin, -7, cg.refdef_current->viewaxis[1], origin);
			VectorMA(origin, -4, cg.refdef_current->viewaxis[2], origin);
#endif

			// Ridah, Flamethrower effect
			CG_FlamethrowerFlame(&cg.predictedPlayerEntity, origin);
		}

		if (cg.binocZoomTime)
		{
			if (cg.binocZoomTime < 0)
			{
#if defined(__linux__)
				if (TCE_SubInt32(700, cg.binocZoomTime) < cg.time)
#else
				if (-cg.binocZoomTime + 500 + 200 < cg.time)
#endif
				{
					cg.binocZoomTime = 0;
				}
			}
			else
			{
#if defined(__linux__)
				if (TCE_AddInt32(cg.binocZoomTime, 500) < cg.time)
#else
				if (cg.binocZoomTime + 500 < cg.time)
#endif
				{
					trap_SendConsoleCommand("+zoom\n");
					cg.binocZoomTime = 0;
				}
				else
				{
				}
			}
		}

		return;
	}

	// don't draw if testing a gun model
	if (cg.testGun)
	{
		return;
	}

	if (ps->eFlags & EF_MG42_ACTIVE || ps->eFlags & EF_AAGUN_ACTIVE)
	{
		return;
	}

	// Gordon: mounted gun drawing
	if (ps->eFlags & EF_MOUNTEDTANK)
	{
		// FIXME: Arnout: HACK dummy model to just draw _something_
		refEntity_t flash;

		memset(&hand, 0, sizeof(hand));
		CG_CalculateWeaponPosition(hand.origin, angles);
		AnglesToAxis(angles, hand.axis);
		hand.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON | RF_MINLIGHT;

		if (cg_entities[cg_entities[cg_entities[ps->clientNum].tagParent].tankparent].currentState.density & 8)      // should we use a browning?
		{
			hand.hModel = cgs.media.hMountedFPBrowning;
		}
		else
		{
			hand.hModel = cgs.media.hMountedFPMG42;
		}

		//gunoff[0] = cg_gun_x.value;
		//gunoff[1] = cg_gun_y.value;
		//gunoff[2] = cg_gun_z.value;

		gunoff[0] = 20;

#if defined(__linux__)
		if (TCE_SubInt32(cg.time, cg.predictedPlayerEntity.muzzleFlashTime) < MUZZLE_FLASH_TIME)
#else
		if (cg.time - cg.predictedPlayerEntity.muzzleFlashTime < MUZZLE_FLASH_TIME)
#endif
		{
#if defined(__linux__)
			long double jitter = (long double)(rand() & 0x7fff) * (1.f / 32767.f);
			gunoff[0] = (float)(20.f + (jitter + jitter));
#else
			gunoff[0] += random() * 2.f;
#endif
		}
		{
			int component;
			for (component = 0; component < 3; ++component)
#if defined(__linux__)
				hand.origin[component] = (float)(((long double)gunoff[0] * cg.refdef_current->viewaxis[0][component]
				                                  + hand.origin[component]) + (long double)cg.refdef_current->viewaxis[1][component] * -10.f
				                                 + (long double)cg.refdef_current->viewaxis[2][component] * -8.f);
#else
				hand.origin[component] = (float)(((double)gunoff[0] * cg.refdef_current->viewaxis[0][component]
				                                  + hand.origin[component]) - (double)cg.refdef_current->viewaxis[1][component] * 10.0
				                                 - (double)cg.refdef_current->viewaxis[2][component] * 8.0);
#endif
		}

		CG_AddWeaponWithPowerups(&hand, cg.predictedPlayerEntity.currentState.powerups, ps, &cg.predictedPlayerEntity);


#if defined(__linux__)
		if (TCE_SubInt32(cg.time, cg.predictedPlayerEntity.overheatTime) < 3000)
#else
		if (cg.time - cg.predictedPlayerEntity.overheatTime < 3000)
#endif
		{
			if (!(rand() % 3))
			{
				float alpha;
#if defined(__linux__)
				alpha = (float)((1.f - (long double)TCE_SubInt32(cg.time, cg.predictedPlayerEntity.overheatTime)
				                       * (1.f / 3000.f)) * 0.25f);
#else
				alpha  = 1.0f - ((float)(cg.time - cg.predictedPlayerEntity.overheatTime) / 3000.0f);
				alpha *= 0.25f;     // .25 max alpha
#endif
				CG_ParticleImpactSmokePuffExtended(cgs.media.smokeParticleShader, cg.tankflashorg, 1000, 8, 20, 30, alpha, 8.f);
			}
		}

		{
			memset(&flash, 0, sizeof(flash));
			flash.renderfx = (RF_LIGHTING_ORIGIN | RF_DEPTHHACK);
			flash.hModel   = cgs.media.mg42muzzleflash;

			angles[YAW]   = 0;
			angles[PITCH] = 0;
#if defined(__linux__)
			{
				long double roll = (long double)(rand() & 0x7fff) * (1.f / 32767.f) - 0.5f;
				angles[ROLL] = (float)((roll + roll) * 10.f);
			}
#else
			angles[ROLL]  = crandom() * 10;
#endif
			AnglesToAxis(angles, flash.axis);

			CG_PositionRotatedEntityOnTag(&flash, &hand, "tag_flash");

			VectorMA(flash.origin, 22, flash.axis[0], flash.origin);

			VectorCopy(flash.origin, cg.tankflashorg);


#if defined(__linux__)
		if (TCE_SubInt32(cg.time, cg.predictedPlayerEntity.muzzleFlashTime) < MUZZLE_FLASH_TIME)
#else
		if (cg.time - cg.predictedPlayerEntity.muzzleFlashTime < MUZZLE_FLASH_TIME)
#endif
			{
				trap_R_AddRefEntityToScene(&flash);
			}
		}
		return;
	}

	if (ps->weapon > WP_NONE)
	{
		weapon = CG_TCEFirstPersonAlternate(ps->weapon) ? &tce_cg_altWeaponProjection[ps->weapon] : &cg_weapons[ps->weapon];

		memset(&hand, 0, sizeof(hand));

		// set up gun position
		CG_CalculateWeaponPosition(hand.origin, angles);
		CG_TCEWeaponContactFeedback(ps, angles);

		gunoff[0] = cg_gun_x.value + 3.f;
		gunoff[1] = cg_gun_y.value;
		gunoff[2] = cg_gun_z.value - 4.f;

//----(SA)	removed

		AnglesToAxis(angles, hand.axis);
		{
			int axis;
			float scale = CG_TCEWeaponWallViewScale(ps->weapon);
			for (axis = 0; axis < 3; ++axis)
			{
				VectorScale(hand.axis[axis], scale, hand.axis[axis]);
			}
		}
		{
			int component;
			for (component = 0; component < 3; ++component)
#if defined(__linux__)
				hand.origin[component] = (float)(((long double)gunoff[0] * hand.axis[0][component]
				                                  + hand.origin[component]) + (long double)gunoff[1] * hand.axis[1][component]
				                                 + (0.0L + gunoff[2]) * hand.axis[2][component]);
#else
				hand.origin[component] = (float)((double)gunoff[2] * hand.axis[2][component]
				                                 + (double)gunoff[1] * hand.axis[1][component]
				                                 + (double)gunoff[0] * hand.axis[0][component] + hand.origin[component]);
#endif
		}

		if (cg_gun_frame.integer)
		{
			hand.frame    = hand.oldframe = cg_gun_frame.integer;
			hand.backlerp = 0;
		}
		else    // get the animation state
		{
			if (cg.binocZoomTime)
			{
				if (cg.binocZoomTime < 0)
				{
#if defined(__linux__)
					if (TCE_SubInt32(700, cg.binocZoomTime) < cg.time)
#else
					if (-cg.binocZoomTime + 500 + 200 < cg.time)
#endif
					{
						cg.binocZoomTime = 0;
					}
					else
					{
#if defined(__linux__)
						if (TCE_SubInt32(200, cg.binocZoomTime) < cg.time)
#else
						if (-cg.binocZoomTime + 200 < cg.time)
#endif
						{
							CG_ContinueWeaponAnim(WEAP_ALTSWITCHFROM);
						}
						else
						{
							CG_ContinueWeaponAnim(WEAP_IDLE2);
						}
					}
				}
				else
				{
#if defined(__linux__)
					if (TCE_AddInt32(cg.binocZoomTime, 500) < cg.time)
#else
					if (cg.binocZoomTime + 500 < cg.time)
#endif
					{
						trap_SendConsoleCommand("+zoom\n");
						cg.binocZoomTime = 0;
						CG_ContinueWeaponAnim(WEAP_IDLE2);
					}
					else
					{
						CG_ContinueWeaponAnim(WEAP_ALTSWITCHTO);
					}
				}
			}
			CG_WeaponAnimation(ps, weapon, &hand.oldframe, &hand.frame, &hand.backlerp);    //----(SA)	changed
		}


		if (!BG_CheckUTWeapon(ps->weapon))
		{
			tce_weaponInfo_t *media  = CG_TCEFirstPersonMedia(ps->weapon);
#if defined(__linux__)
			float shorten = TCE_FloatIsZeroOrNaN(media->foreShorten) ? 1.f : media->foreShorten;
#else
			float            shorten = media->foreShorten != 0?media->foreShorten:1.f;
#endif
			float wallAmount = cg.pmext.tceWeaponWallAmount;
			if (wallAmount < 0.f) wallAmount = 0.f;
			if (wallAmount > 1.f) wallAmount = 1.f;
			if (cg_gun_foreshorten.value > 0.f)
			{
				shorten = cg_gun_foreshorten.value;
			}
			shorten *= 1.f + (media->foreshortenCollisionMax - 1.f) * wallAmount;
			VectorScale(hand.axis[0], shorten, hand.axis[0]); hand.nonNormalizedAxes = qtrue;
		}
		hand.hModel   = weapon->handsModel;
		hand.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON | RF_MINLIGHT;   //----(SA)

		// add everything onto the hand
		CG_AddPlayerWeapon(&hand, ps, &cg.predictedPlayerEntity);
		// Ridah

	}
}

/*
==============================================================================

WEAPON SELECTION

==============================================================================
*/

#define WP_ICON_X       38  // new sizes per MK
#define WP_ICON_X_WIDE  72  // new sizes per MK
#define WP_ICON_Y       38
#define WP_ICON_SPACE_Y 10
#define WP_DRAW_X       640 - WP_ICON_X - 4 // 4 is 'selected' border width
#define WP_DRAW_X_WIDE  640 - WP_ICON_X_WIDE - 4
#define WP_DRAW_Y       4

// secondary fire icons
#define WP_ICON_SEC_X   18  // new sizes per MK
#define WP_ICON_SEC_Y   18

/*
==============
CG_WeaponHasAmmo
	check for ammo
==============
*/
static qboolean CG_WeaponHasAmmo(int i)
{
	// ydnar: certain weapons don't have ammo
	if (i == WP_KNIFE || i == WP_PLIERS)
	{
		return qtrue;
	}

	if (!(cg.predictedPlayerState.ammo[BG_FindAmmoForWeapon(i)]) &&
	    !(cg.predictedPlayerState.ammoclip[BG_FindClipForWeapon(i)]))
	{
		return qfalse;
	}

	return qtrue;
}

/*
===============
CG_WeaponSelectable
===============
*/
qboolean CG_WeaponSelectable(int i)
{

	// allow the player to unselect all weapons
//	if(i == WP_NONE)
//		return qtrue;

	// if holding a melee weapon (chair/shield/etc.) only allow single-handed weapons
/*	if(cg.snap->ps.eFlags & EF_MELEE_ACTIVE) {
		if(!(WEAPS_ONE_HANDED & (1<<i)))
			return qfalse;
	}*/

	if (BG_PlayerMounted(cg.predictedPlayerState.eFlags))
	{
		return qfalse;
	}

	// check for weapon
	if (!(COM_BitCheck(cg.predictedPlayerState.weapons, i)))
	{
		return qfalse;
	}

	/* Original TC selection depends on ownership, including empty weapons. */

	return qtrue;
}

/*
==============
CG_WeaponIndex
==============
*/
int CG_WeaponIndex(int weapnum, int *bank, int *cycle)
{
	static int bnk, cyc;

	if (weapnum <= 0 || weapnum >= TCE_MAX_WEAPONS)
	{
		if (bank)
		{
			*bank = 0;
		}
		if (cycle)
		{
			*cycle = 0;
		}
		return 0;
	}

	for (bnk = 0; bnk < MAX_WEAP_BANKS_MP; bnk++)
	{
		for (cyc = 0; cyc < MAX_WEAPS_IN_BANK_MP; cyc++)
		{

			if (!weapBanksMultiPlayer[bnk][cyc])
			{
				break;
			}

			// found the current weapon
			if (weapBanksMultiPlayer[bnk][cyc] == weapnum)
			{
				if (bank)
				{
					*bank = bnk;
				}
				if (cycle)
				{
					*cycle = cyc;
				}
				return 1;
			}
// jpw
		}
	}

	// failed to find the weapon in the table
	// probably an alternate

	return 0;
}

/*
==============
getNextWeapInBank
	Pass in a bank and cycle and this will return the next valid weapon higher in the cycle.
	if the weap passed in is above highest in a cycle (MAX_WEAPS_IN_BANK), this will safely loop around
==============
*/
static int getNextWeapInBank(int bank, int cycle)
{

	cycle++;

	cycle = cycle % MAX_WEAPS_IN_BANK_MP;

	if (weapBanksMultiPlayer[bank][cycle])          // return next weapon in bank if there is one
	{
		return weapBanksMultiPlayer[bank][cycle];
	}
	else                                    // return first in bank
	{
		return weapBanksMultiPlayer[bank][0];
	}
}

static int getNextWeapInBankBynum(int weapnum)
{
	int bank, cycle;

	if (!CG_WeaponIndex(weapnum, &bank, &cycle))
	{
		return weapnum;
	}

	return getNextWeapInBank(bank, cycle);
}

/*
==============
getPrevWeapInBank
	Pass in a bank and cycle and this will return the next valid weapon lower in the cycle.
	if the weap passed in is the lowest in a cycle (0), this will loop around to the
	top (MAX_WEAPS_IN_BANK-1) and start down from there looking for a valid weapon position
==============
*/
static int getPrevWeapInBank(int bank, int cycle)
{
	cycle--;
	if (cycle < 0)
	{
		cycle = MAX_WEAPS_IN_BANK_MP - 1;
	}


	while (!weapBanksMultiPlayer[bank][cycle])
	{
		cycle--;

		if (cycle < 0)
		{
			cycle = MAX_WEAPS_IN_BANK_MP - 1;
		}
	}
	return weapBanksMultiPlayer[bank][cycle];
}


static int getPrevWeapInBankBynum(int weapnum)
{
	int bank, cycle;

	if (!CG_WeaponIndex(weapnum, &bank, &cycle))
	{
		return weapnum;
	}

	return getPrevWeapInBank(bank, cycle);
}



/*
==============
getNextBankWeap
	Pass in a bank and cycle and this will return the next valid weapon in a higher bank.
	sameBankPosition: if there's a weapon in the next bank at the same cycle,
	return that	(colt returns thompson for example) rather than the lowest weapon
==============
*/
static int getNextBankWeap(int bank, int cycle, qboolean sameBankPosition)
{
	bank++;

	bank = bank % MAX_WEAP_BANKS_MP;

	if (sameBankPosition && weapBanksMultiPlayer[bank][cycle])
	{
		return weapBanksMultiPlayer[bank][cycle];
	}
	else
	{
		return weapBanksMultiPlayer[bank][0];
	}
}

/*
==============
getPrevBankWeap
	Pass in a bank and cycle and this will return the next valid weapon in a lower bank.
	sameBankPosition: if there's a weapon in the prev bank at the same cycle,
	return that	(thompson returns colt for example) rather than the highest weapon
==============
*/
static int getPrevBankWeap(int bank, int cycle, qboolean sameBankPosition)
{
	int i;

	bank--;

	if (bank < 0)        // don't go below 0, cycle up to top
	{
		bank += MAX_WEAP_BANKS_MP; // JPW NERVE

	}
	bank = bank % MAX_WEAP_BANKS_MP;

	if (sameBankPosition && weapBanksMultiPlayer[bank][cycle])
	{
		return weapBanksMultiPlayer[bank][cycle];
	}
	else
	{       // find highest weap in bank
		for (i = MAX_WEAPS_IN_BANK_MP - 1; i >= 0; i--)
		{
			if (weapBanksMultiPlayer[bank][i])
			{
				return weapBanksMultiPlayer[bank][i];
			}
		}

		// if it gets to here, no valid weaps in this bank, go down another bank
		return getPrevBankWeap(bank, cycle, sameBankPosition);
	}
}

/*
==============
getAltWeapon
==============
*/
static int getAltWeapon(int weapnum)
{
/*	if(weapnum > MAX_WEAP_ALTS) Gordon: seems unneeded
		return weapnum;*/

	if (weapAlts[weapnum])
	{
		return weapAlts[weapnum];
	}

	return weapnum;
}

/*
==============
getEquivWeapon
	return the id of the opposite team's weapon.
	Passing the weapnum of the mp40 returns the id of the thompson, and likewise
	passing the weapnum of the thompson returns the id of the mp40.
	No equivalent available will return the weapnum passed in.
==============
*/
int getEquivWeapon(int weapnum)
{
	/* TC:E30074300: numeric protocol IDs, not the SDK weapon enum. */
	switch (weapnum)
	{
	case 2: return 7; case 7: return 2;
	case 3: return 8; case 8: return 3;
	case 4: return 9; case 9: return 4;
	case 14: return 52; case 52: return 14;
	case 23: return 24; case 24: return 23;
	default: return weapnum;
	}
}




/*
==============
CG_SetSniperZoom
==============
*/

void CG_SetSniperZoom(int lastweap, int newweap)
{
	int scope;
	if (lastweap == newweap)
	{
		return;
	}
	if (!(cg.predictedPlayerState.eFlags & EF_ZOOMING))
	{
		cg.zoomval = 0;
	}
#if defined(__linux__) && defined(__i386__)
	cg.zoomedScope = 0;
#endif
	if (newweap == 57 || newweap == 58)
	{
		scope = 900;
	}
	else if (newweap == 59)
	{
		scope = 1;
	}
	else
	{
#if !defined(__linux__) || !defined(__i386__)
		cg.zoomedScope = 0;
#endif
		return;
	}
#if defined(__linux__) && defined(__i386__)
	cg.zoomval = cg_zoomDefaultSniper.value;
	cg.zoomedScope = scope;
#else
	cg.zoomedScope = scope;
	cg.zoomval = cg_zoomDefaultSniper.value;
#endif
#if defined(__linux__) && defined(__i386__)
	/* The original upper-bound FCOM also clamps unordered values. */
	if (!(cg.zoomval <= zoomTable[ZOOM_SNIPER][ZOOM_OUT]))
#else
	if (cg.zoomval > zoomTable[ZOOM_SNIPER][ZOOM_OUT])
#endif
	{ cg.zoomval = zoomTable[ZOOM_SNIPER][ZOOM_OUT]; }
#if defined(_MSC_VER) && defined(_M_IX86)
	/* Windows clamps an unordered lower-bound comparison instead. */
	if (!(cg.zoomval >= zoomTable[ZOOM_SNIPER][ZOOM_IN]))
#else
	if (cg.zoomval < zoomTable[ZOOM_SNIPER][ZOOM_IN])
#endif
	{ cg.zoomval = zoomTable[ZOOM_SNIPER][ZOOM_IN]; }
	cg.zoomTime = cg.time;
}

/*
==============
CG_PlaySwitchSound
	Get special switching sounds if they're there
==============
*/
void CG_PlaySwitchSound(int lastweap, int newweap)
{
	sfxHandle_t sound;
	if (newweap > 0 && newweap < TCE_MAX_WEAPONS)
	{
		TCE_CG_RegisterWeapon(newweap, qfalse);
		if (tce_cg_weapons[newweap].equipSound[0] || tce_cg_weapons[newweap].equipSound[1] ||
		    tce_cg_weapons[newweap].equipSound[2] || tce_cg_weapons[newweap].equipSound[3])
			return;
	}
	if (getAltWeapon(lastweap) != newweap)
	{
		return;
	}
	sound = cgs.media.selectSound;
	switch (newweap)
	{
	case 2: case 7: case 14: case 31: case 35: case 52:
	case 55: case 56: case 60: case 62:
		sound = cg_weapons[newweap].switchSound;
		break;
	case 23: case 24:
		if (cg.predictedPlayerState.ammoclip[lastweap])
		{
			sound = cg_weapons[newweap].switchSound;
		}
		break;
	default: return;
	}
	trap_S_StartSound(NULL, cg.snap->ps.clientNum, CHAN_WEAPON, sound);
}

/*
==============
CG_FinishWeaponChange
==============
*/
void CG_FinishWeaponChange(int lastweap, int newweap)
{
	int bank;
	if (cg.binocZoomTime)
	{
		return;
	}
	cg.mortarImpactTime = -2;
	if (lastweap == 20 && (cg.snap->ps.eFlags & EF_ZOOMING))
	{
		trap_SendConsoleCommand("-zoom\n");
	}
	cg.weaponSelectTime = cg.time;
	if (cg.newCrosshairIndex)
	{
		unsigned int crosshairBits = (unsigned int)cg.newCrosshairIndex - 1u;
		int crosshairIndex;
		memcpy(&crosshairIndex, &crosshairBits, sizeof(crosshairIndex));
		trap_Cvar_Set("cg_drawCrossHair", va("%d", crosshairIndex));
	}
	cg.newCrosshairIndex = 0;
	if (CG_WeaponIndex(newweap, &bank, NULL))
	{
		cg.lastWeapSelInBank[bank] = newweap;
	}
	if (lastweap == newweap)
	{
		return;
	}
	CG_PlaySwitchSound(lastweap, newweap);
	CG_SetSniperZoom(lastweap, newweap);
	if ((lastweap == cg.lastFiredWeapon && !(lastweap >= 57 && lastweap <= 59)) ||
	    (lastweap != cg.lastFiredWeapon && cg.switchbackWeapon == newweap))
	{
		cg.switchbackWeapon = lastweap;
	}
	cg.weaponSelect = newweap;
}

extern pmove_t cg_pmove;

/*
==============
CG_AltfireWeapon_f
	for example, switching between WP_MAUSER and WP_SNIPERRIFLE
==============
*/
void CG_AltWeapon_f(void)
{
	int original, num;

	if (!cg.snap)
	{
		return;
	}

	/* TC:E blocks alternate selection while this status bit is set. */
	if (cg.snap->ps.eFlags & 0x01000000)
	{
		return;
	}

	// Overload for spec mode when following
	if ((cg.snap->ps.pm_flags & PMF_FOLLOW) || cg.mvTotalClients > 0)
	{
		return;
	}

	// Need ground for this
	if (cg.weaponSelect == WP_MORTAR)
	{
		int    contents;
		vec3_t point;

		if (cg.predictedPlayerState.groundEntityNum == ENTITYNUM_NONE)
		{
			return;
		}
		if (!cg.predictedPlayerState.ammoclip[WP_MORTAR])
		{
			return;
		}

		if (cg.predictedPlayerState.eFlags & EF_PRONE)
		{
			return;
		}

		if (cg_pmove.waterlevel == 3)
		{
			return;
		}

		// ydnar: don't allow set if moving
#if defined(__linux__) && defined(__i386__)
		/* The original comparison permits unordered values. */
		long double movement = VectorLengthSquared(cg.snap->ps.velocity);
		if (movement > 0.0L || movement < 0.0L)
#else
		if (VectorLengthSquared(cg.snap->ps.velocity))
#endif
		{
			return;
		}

		// eurgh, need it here too else we play sounds :/
		point[0] = cg.snap->ps.origin[0];
		point[1] = cg.snap->ps.origin[1];
		point[2] = cg.snap->ps.origin[2] + cg.snap->ps.crouchViewHeight;
		contents = CG_PointContents(point, cg.snap->ps.clientNum);
		if (contents & MASK_WATER)
		{
			return;
		}
	}
	else if (cg.weaponSelect == WP_MOBILE_MG42)
	{
		if (!(cg.predictedPlayerState.eFlags & EF_PRONE))
		{
			return;
		}
	}

	if (TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return; // force pause so holding it down won't go too fast

	}
	// Don't try to switch when in the middle of reloading.
	if (cg.snap->ps.weaponstate == WEAPON_RELOADING)
	{
		return;
	}

	original = cg.weaponSelect;

	num = getAltWeapon(original);

	if (original == WP_BINOCULARS)
	{
		/*if(cg.snap->ps.eFlags & EF_ZOOMING) {
		    trap_SendConsoleCommand( "-zoom\n" );
		} else {
			trap_SendConsoleCommand( "+zoom\n" );
		}*/
		if (cg.snap->ps.eFlags & EF_ZOOMING)
		{
			trap_SendConsoleCommand("-zoom\n");
			cg.binocZoomTime = TCE_CG_WeaponTimeDelta(0, cg.time);
		}
		else
		{
			if (!cg.binocZoomTime)
			{
				cg.binocZoomTime = cg.time;
			}
		}
	}

	/* Use TC:E protocol IDs while either weapon is raising or dropping. */
	if ((cg.snap->ps.weaponstate == WEAPON_RAISING ||
	     cg.snap->ps.weaponstate == WEAPON_DROPPING) &&
	    (original == 55 || num == 55 || original == 56 || num == 56 ||
	     original == 14 || num == 14 || original == 52 || num == 52 ||
	     original == 53 || num == 53 || original == 54 || num == 54 ||
	     original == 60 || num == 60 || original == 62 || num == 62))
	{
		return;
	}

	if (CG_WeaponSelectable(num))       // new weapon is valid
	{
		CG_FinishWeaponChange(original, num);
	}
}


/*
==============
CG_NextWeap

  switchBanks - curweap is the last in a bank, 'qtrue' means go to the next available bank, 'qfalse' means loop to the head of the bank
==============
*/
#if defined(__linux__) || defined(_WIN32)
/* The native exhausted-bank scan continues into the following cg words.
 * Read their object representations without indexing beyond the bank array. */
static int TCE_CG_RememberedBankWord(int index)
{
	int value;
	typedef char contiguousBankWords[
		(offsetof(cg_t, v_dmg_roll) == offsetof(cg_t, lastWeapSelInBank)
		                              + 19 * sizeof(int)) ? 1 : -1];
	(void)sizeof(contiguousBankWords);
	memcpy(&value, (const unsigned char *)&cg
	               + offsetof(cg_t, lastWeapSelInBank) + index * sizeof(int),
	       sizeof(value));
	return value;
}

/* Bank 10 reaches reloadableWeapons in the original data image, after four
 * padding words on Linux. Do not overrun the declared C bank array. */
static int TCE_CG_BankWeaponWord(int bank, int cycle)
{
	if (bank == MAX_WEAP_BANKS_MP)
	{
#if defined(__linux__)
		return cycle < 4 ? 0 : reloadableWeapons[cycle - 4];
#else
		return reloadableWeapons[cycle];
#endif
	}
	return weapBanksMultiPlayer[bank][cycle];
}
#endif

void CG_NextWeap(qboolean switchBanks)
{
	int      bank = 0, cycle = 0, newbank = 0, newcycle = 0;
	int      num, curweap;
	qboolean nextbank = qfalse;     // need to switch to the next bank of weapons?
	int      i, j;

	num = curweap = cg.weaponSelect;

	/* Windows TC controllers30074870/30074c10 use numeric protocol IDs. */
	if (curweap == 60 || curweap == 62 || (cg.snap->ps.eFlags & 0x1000000))
	{
		return;
	}

	switch (num)
	{
	case 14:
		curweap = num = 2;
		break;
	case 52:
		curweap = num = 7;
		break;
	case 55:
		curweap = num = 23;
		break;
	case 56:
		curweap = num = 24;
		break;
	case 60:
		curweap = num = 35;
		break;
	}

	CG_WeaponIndex(curweap, &bank, &cycle);     // get bank/cycle of current weapon

	// if you're using an alt mode weapon, try switching back to the parent first
	if (curweap >= 55 && curweap <= 59)
	{
		num = getAltWeapon(curweap);    // base any further changes on the parent
		if (CG_WeaponSelectable(num))    // the parent was selectable, drop back to that
		{
			CG_FinishWeaponChange(curweap, num);
			return;
		}
	}

	if (cg_cycleAllWeaps.integer || !switchBanks)
	{
		for (i = 0; i < MAX_WEAPS_IN_BANK_MP; i++)
		{
			num = getNextWeapInBankBynum(num);

			CG_WeaponIndex(num, NULL, &newcycle);       // get cycle of new weapon.  if it's lower than the original, then it cycled around

			if (switchBanks)
			{
				if (newcycle <= cycle)
				{
					nextbank = qtrue;
					break;
				}
			}
			else        // don't switch banks if you get to the end
			{
				if (num == curweap)      // back to start, just leave it where it is
				{
					return;
				}
			}

			if (CG_WeaponSelectable(num))
			{
				break;
			}
			else
			{
				qboolean found = qfalse;
				switch (num)
				{
				case 24:
					if ((found = CG_WeaponSelectable(56)))
					{
						num = 56;
					}
					break;
				case 23:
					if ((found = CG_WeaponSelectable(55)))
					{
						num = 55;
					}
					break;
				}

				if (found)
				{
					break;
				}
			}
		}
	}
	else
	{
		nextbank = qtrue;
	}

	if (nextbank)
	{
		for (i = 0; i < MAX_WEAP_BANKS_MP; i++)
		{
			if (cg_cycleAllWeaps.integer)
			{
				num = getNextBankWeap(bank + i, cycle, qfalse);   // cycling all weaps always starts the next bank at the bottom
			}
			else
			{
#if defined(__linux__) || defined(_WIN32)
				int remembered = TCE_CG_RememberedBankWord(bank + i + 1);
				if (remembered)
				{
					num = remembered;
				}
#else
				/* The original reads past this array on an exhausted bank scan.
				 * Ignore nonexistent remembered banks instead of reading other cg fields. */
				if (bank + i + 1 < MAX_WEAP_BANKS_MP && cg.lastWeapSelInBank[bank + i + 1])
				{
					num = cg.lastWeapSelInBank[bank + i + 1];
				}
#endif
				else
				{
					num = getNextBankWeap(bank + i, cycle, qtrue);
				}
			}

			if (num == 0)
			{
				continue;
			}

//			if(num == WP_BINOCULARS) {
//				continue;
//			}

			if (CG_WeaponSelectable(num))      // first entry in bank was selectable, no need to scan the bank
			{
				break;
			}
			else
			{
				qboolean found = qfalse;
				switch (num)
				{
				case 24:
					if ((found = CG_WeaponSelectable(56)))
					{
						num = 56;
					}
					break;
				case 23:
					if ((found = CG_WeaponSelectable(55)))
					{
						num = 55;
					}
					break;
				}

				if (found)
				{
					break;
				}
			}

			CG_WeaponIndex(num, &newbank, &newcycle);   // get the bank of the new weap

			for (j = newcycle; j < MAX_WEAPS_IN_BANK_MP; j++)
			{
				num = getNextWeapInBank(newbank, j);

/*				if(num == WP_BINOCULARS) {
					continue;
				}*/

				if (CG_WeaponSelectable(num))      // found selectable weapon
				{
					break;
				}
				else
				{
					qboolean found = qfalse;
					switch (num)
					{
					case 24:
						if ((found = CG_WeaponSelectable(56)))
						{
							num = 56;
						}
						break;
					case 23:
						if ((found = CG_WeaponSelectable(55)))
						{
							num = 55;
						}
						break;
					}

					if (found)
					{
						break;
					}
				}

				num = 0;
			}

			if (num)    // a selectable weapon was found in the current bank
			{
				break;
			}
		}
	}

	CG_FinishWeaponChange(curweap, num);  //----(SA)
}

/*
==============
CG_PrevWeap

  switchBanks - curweap is the last in a bank
		'qtrue'  - go to the next available bank
		'qfalse' - loop to the head of the bank
==============
*/
void CG_PrevWeap(qboolean switchBanks)
{
	int      bank = 0, cycle = 0, newbank = 0, newcycle = 0;
	int      num, curweap;
	qboolean prevbank = qfalse;     // need to switch to the next bank of weapons?
	int      i, j;

	num = curweap = cg.weaponSelect;

	/* Windows TC controllers30074870/30074c10 use numeric protocol IDs. */
	if (curweap == 60 || curweap == 62 || (cg.snap->ps.eFlags & 0x1000000))
	{
		return;
	}

	switch (num)
	{
	case 14:
		curweap = num = 2;
		break;
	case 52:
		curweap = num = 7;
		break;
	case 55:
		curweap = num = 23;
		break;
	case 56:
		curweap = num = 24;
		break;
	case 60:
		curweap = num = 35;
		break;
	}

	CG_WeaponIndex(curweap, &bank, &cycle);     // get bank/cycle of current weapon

	// if you're using an alt mode weapon, try switching back to the parent first
	if (curweap >= 55 && curweap <= 59)
	{
		num = getAltWeapon(curweap);    // base any further changes on the parent
		if (CG_WeaponSelectable(num))    // the parent was selectable, drop back to that
		{
			CG_FinishWeaponChange(curweap, num);
			return;
		}
	}

	// initially, just try to find a lower weapon in the current bank
	if (cg_cycleAllWeaps.integer || !switchBanks)
	{
		for ( i = cycle; i >= 0; i-- )
		{
			num = getPrevWeapInBankBynum(num);

			CG_WeaponIndex(num, NULL, &newcycle);       // get cycle of new weapon.  if it's greater than the original, then it cycled around

			if (switchBanks)
			{
				if (newcycle > (cycle - 1))
				{
					prevbank = qtrue;
					break;
				}
			}
			else        // don't switch banks if you get to the end
			{
				if (num == curweap)      // back to start, just leave it where it is
				{
					return;
				}
			}

//				if(num == WP_BINOCULARS) {
//					continue;
//				}

			if (CG_WeaponSelectable(num))
			{
				break;
			}
			else
			{
				qboolean found = qfalse;
				switch (num)
				{
				case 24:
					if ((found = CG_WeaponSelectable(56)))
					{
						num = 56;
					}
					break;
				case 23:
					if ((found = CG_WeaponSelectable(55)))
					{
						num = 55;
					}
					break;
				}

				if (found)
				{
					break;
				}
			}
		}
	}
	else
	{
		prevbank = qtrue;
	}

	// cycle to previous bank.
	//	if cycleAllWeaps: find highest weapon in bank
	//		else: try to find weap in bank that matches cycle position
	//			else: use base weap in bank

	if (prevbank)
	{
		for ( i = 0; i < MAX_WEAP_BANKS_MP; i++ )
		{
			if (cg_cycleAllWeaps.integer)
			{
				num = getPrevBankWeap(bank - i, cycle, qfalse);   // cycling all weaps always starts the next bank at the bottom
			}
			else
			{
				num = getPrevBankWeap(bank - i, cycle, qtrue);
			}

			if (num == 0)
			{
				continue;
			}

			if (CG_WeaponSelectable(num))      // first entry in bank was selectable, no need to scan the bank
			{
				break;
			}
			else
			{
				qboolean found = qfalse;
				switch (num)
				{
				case 24:
					if ((found = CG_WeaponSelectable(56)))
					{
						num = 56;
					}
					break;
				case 23:
					if ((found = CG_WeaponSelectable(55)))
					{
						num = 55;
					}
					break;
				}

				if (found)
				{
					break;
				}
			}

			CG_WeaponIndex(num, &newbank, &newcycle);   // get the bank of the new weap

			for (j = MAX_WEAPS_IN_BANK_MP; j > 0; j--)
			{
				num = getPrevWeapInBank(newbank, j);

				if (CG_WeaponSelectable(num))      // found selectable weapon
				{
					break;
				}
				else
				{
					qboolean found = qfalse;
					switch (num)
					{
					case 24:
						if ((found = CG_WeaponSelectable(56)))
						{
							num = 56;
						}
						break;
					case 23:
						if ((found = CG_WeaponSelectable(55)))
						{
							num = 55;
						}
						break;
					}

					if (found)
					{
						break;
					}
				}

				num = 0;
			}

			if (num)    // a selectable weapon was found in the current bank
			{
				break;
			}
		}
	}

	CG_FinishWeaponChange(curweap, num);  //----(SA)
}


/*
==============
CG_LastWeaponUsed_f
==============
*/
void CG_LastWeaponUsed_f(void)
{
	//fretn - #447
	//osp-rtcw & et pause bug
	if (cg.snap->ps.pm_type == PM_FREEZE)
	{
		return;
	}

	if (TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return; // force pause so holding it down won't go too fast

	}
	if (cg.weaponSelect == 60 || cg.weaponSelect == 62 || (cg.snap->ps.eFlags & 0x1000000))
	{
		return;
	}

	cg.weaponSelectTime = cg.time;  // flash the current weapon icon

	if (!cg.switchbackWeapon)
	{
		cg.switchbackWeapon = cg.weaponSelect;
		return;
	}

	if (CG_WeaponSelectable(cg.switchbackWeapon))
	{
		CG_FinishWeaponChange(cg.weaponSelect, cg.switchbackWeapon);
	}
	else        // switchback no longer selectable, reset cycle
	{
		cg.switchbackWeapon = 0;
	}

}

/*
==============
CG_NextWeaponInBank_f
==============
*/
void CG_NextWeaponInBank_f(void)
{
	/* Windows TC bank commands do not reinterpret wheel input as zoom. */
	if (cg.snap->ps.pm_type == PM_FREEZE)
	{
		return;
	}
	if (TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	CG_NextWeap(qfalse);
}

/*
==============
CG_PrevWeaponInBank_f
==============
*/
void CG_PrevWeaponInBank_f(void)
{
	/* Windows TC bank commands do not reinterpret wheel input as zoom. */
	if (cg.snap->ps.pm_type == PM_FREEZE)
	{
		return;
	}
	if (TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	CG_PrevWeap(qfalse);
}


/*
==============
CG_NextWeapon_f
==============
*/
/* Windows next/previous commands and their HUD share these cg-owned fields.
 * cg is cleared at CG_Init, including reconnect/map changes. */
static void CG_TCECycleRead(tce_weaponCycle_t *s)
{
	memset(s, 0, sizeof(*s)); s->hasSnapshot = cg.snap != NULL;
	if (cg.snap)
	{
		s->snapshotFlags       = cg.snap->ps.eFlags; s->snapshotPmFlags = cg.snap->ps.pm_flags;
		s->snapshotWeaponState = cg.snap->ps.weaponstate; s->snapshotWeapon = cg.snap->ps.weapon;
	}
	s->time                 = cg.time; s->weaponSelectTime = cg.weaponSelectTime;
	s->predictedWeaponState = cg.predictedPlayerState.weaponstate;
	s->predictedWeapon      = cg.predictedPlayerState.weapon;
	s->cycleTime            = cg.tceCycleTime; s->cycleOffset = cg.tceCycleOffset;
	s->cycleSelected        = cg.tceCycleSelected; s->weaponSelect = cg.weaponSelect;
	s->cycleDelay           = cg_weaponCycleDelay.integer;
}
static void CG_TCECycleWrite(const tce_weaponCycle_t *s)
{
	cg.weaponSelectTime = s->weaponSelectTime; cg.weaponSelect = s->weaponSelect;
	cg.tceCycleTime     = s->cycleTime; cg.tceCycleOffset = s->cycleOffset;
	cg.tceCycleSelected = s->cycleSelected;
}
static void CG_TCECycleCommand(int direction)
{
	tce_weaponCycle_t s; CG_TCECycleRead(&s);
	TCE_CG_CycleWeaponCommand(&s, direction); CG_TCECycleWrite(&s);
}
void CG_NextWeaponBar_f(void)
{
	CG_TCECycleCommand(1);
}
void CG_PrevWeaponBar_f(void)
{
	CG_TCECycleCommand(-1);
}
static int CG_TCECycleWidth(int weapon)
{
	return CG_Text_Width_Ext(CG_TCEWeaponShortName(weapon), .2f, 0, &cgs.media.limboFont1);
}
static void CG_TCECycleBorder(float x, float y, float w, float h, const float *color)
{
	CG_DrawRect(x, y, w, h, 1, color);
}
static void CG_TCECycleText(float x, float y, const float *color, int weapon)
{
	vec4_t ink; memcpy(ink, color, sizeof(ink));
	CG_Text_Paint_Ext(x, y, .2f, .2f, ink, CG_TCEWeaponShortName(weapon), 0, 0, 3, &cgs.media.limboFont1);
}
static int CG_TCECycleSelectable(int weapon)
{
	return CG_WeaponSelectable(weapon);
}
static int tceCycleFinishOld, tceCycleFinishNew;
static void CG_TCECycleFinish(int oldWeapon, int newWeapon)
{
	tceCycleFinishOld = oldWeapon; tceCycleFinishNew = newWeapon;
}
#if defined(__linux__) && !defined(Q3_VM)
void CG_DrawPlayerWeaponBar(rectDef_t *rect, qboolean drawHighlighted, int align, vec4_t *refcolor)
{
	int slots[6] = { -1, -1, -1, -1, -1, -1 };
	int bank, col, count = 0, index = 0, drawn = 0;
	int current = cg.snap->ps.weapon;
	vec4_t shadow = { 0, 0, 0, cg.tceWeaponBarAlpha };
	vec4_t ink;
	(void)drawHighlighted;
	(void)align;
	VectorCopy(*refcolor, ink);
	ink[3] = cg.tceWeaponBarAlpha;
	if (TCE_SubInt32(cg.time, cg.tceCycleTime) > 2000 ||
	    (cg.snap->ps.pm_flags & PMF_FOLLOW) ||
	    TCE_SubInt32(cg.time, cg.weaponSelectTime) <= 1599 ||
	    cg.snap->ps.weaponstate != WEAPON_READY || cg.predictedPlayerState.weaponstate != WEAPON_READY ||
	    current != cg.predictedPlayerState.weapon)
	{
		if (cg.weaponSelect == 56)
		{
			cg.weaponSelect = cg.predictedPlayerState.weapon;
		}
		return;
	}
	for (col = 0; col < 22; ++col)
	{
		for (bank = 0; bank < 6; ++bank)
		{
			int weapon = weapBanksMultiPlayer[bank + 1][col];
			if (CG_WeaponSelectable(weapon))
			{
				slots[bank] = weapBanksMultiPlayer[bank + 1][col];
				++count;
				if (current == slots[bank])
				{
					index = bank;
				}
			}
		}
	}
	/* The original has undefined state for an empty or unmatched loadout.
	 * Keep the existing safe fallback outside the normal equipped-bank case. */
	index = TCE_AddInt32(index, cg.tceCycleOffset);
	if (count)
	{
		long double reciprocal = 1.0L / (long double)count;
		if (index < 0)
		{
			int quotient = TCE_TruncateNativeInteger((long double)~index * reciprocal);
			unsigned bits = ((unsigned)quotient + 1u) * (unsigned)count;
			int delta;
			memcpy(&delta, &bits, sizeof(delta));
			index = TCE_AddInt32(index, delta);
		}
		else
		{
			int quotient = TCE_TruncateNativeInteger((long double)index * reciprocal);
			unsigned bits = (unsigned)quotient * (unsigned)count;
			int delta;
			memcpy(&delta, &bits, sizeof(delta));
			index = TCE_SubInt32(index, delta);
		}
	}
	for (bank = 0; bank < 6; ++bank)
	{
		int weapon = slots[bank];
		const char *name;
		float width, x, y;
		if (weapon <= 0 || weapon >= 64)
		{
			continue;
		}
		name = CG_TCEWeaponShortName(weapon);
		width = (float)CG_Text_Width_Ext(name, .2f, 0, &cgs.media.limboFont1);
		x = (float)((long double)rect->x + 82.0L - 12.0L - width);
		y = (float)((long double)rect->y - 18.0L + 12.0L - 4.0L - 12.0L - 12.0L - (5 - bank) * 16);
		if (index == drawn)
		{
			ink[3] = 1;
			cg.tceCycleSelected = weapon;
			CG_DrawRect_FixedBorder(x - 2 + 1, y - 26, width + 6, 14, 1, shadow);
			CG_DrawRect_FixedBorder(x - 2, y - 27, width + 6, 14, 1, ink);
		}
		else
		{
			ink[3] = .5f;
		}
		CG_Text_Paint_Ext(x, y - 16, .2f, .2f, ink, name, 0, 0, 3, &cgs.media.limboFont1);
		++drawn;
	}
	if ((cg_pmove.cmd.buttons & 1) &&
	    cg_weaponCycleDelay.integer < TCE_SubInt32(cg.time, cg.weaponSelectTime))
	{
		cg.weaponSelectTime = cg.time;
		cg.tceCycleTime = 0;
		cg.weaponSelect = cg.predictedPlayerState.weapon;
		if (current != cg.tceCycleSelected)
		{
			CG_FinishWeaponChange(current, cg.tceCycleSelected);
		}
	}
}
#endif

void CG_TCEDrawWeaponCycle(float bottom)
{
	tce_weaponCycle_t         s; usercmd_t cmd;
	float                     rect[4] = { 770, 0, 60, 32 };
	tce_weaponCycleServices_t api     = { CG_TCECycleSelectable, CG_TCECycleWidth,
		                                  CG_TCECycleBorder,         CG_TCECycleText, CG_TCECycleFinish };
	if (!gearDef.parsed || !cg.snap)
	{
		return;
	}
	CG_TCECycleRead(&s); memset(&cmd, 0, sizeof(cmd));
	trap_GetUserCmd(trap_GetCurrentCmdNumber(), &cmd); s.buttons = cmd.buttons;
	rect[1]                                                      = bottom; tceCycleFinishNew = -1;
	TCE_CG_DrawSelectedWeapon(&s, rect, colorWhite, &api);
	TCE_CG_DrawWeaponCycle(&s, weapBanksMultiPlayer, rect, colorWhite, 0, &api);
	CG_TCECycleWrite(&s);
	/* Apply after projection writeback: Finish updates cg selection/time too. */
	if (tceCycleFinishNew >= 0)
	{
		CG_FinishWeaponChange(tceCycleFinishOld, tceCycleFinishNew);
	}
}

void CG_NextWeapon_f(void)
{
	if (!cg.snap || (cg.snap->ps.eFlags & 0x1000000))
	{
		return;
	}
	if (cg.mvTotalClients > 0)
	{
		CG_mvToggleView_f();
		return;
	}
	if (cg.snap->ps.pm_type == PM_FREEZE ||
	    (cg.snap->ps.pm_flags & PMF_FOLLOW) ||
	    TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	CG_NextWeap(qtrue);
}


/*
==============
CG_PrevWeapon_f
==============
*/
void CG_PrevWeapon_f(void)
{
	if (!cg.snap || (cg.snap->ps.eFlags & 0x1000000))
	{
		return;
	}
	if (cg.mvTotalClients > 0)
	{
		CG_mvSwapViews_f();
		return;
	}
	if (cg.snap->ps.pm_type == PM_FREEZE ||
	    (cg.snap->ps.pm_flags & PMF_FOLLOW) ||
	    TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	CG_PrevWeap(qtrue);
}


/*
==============
CG_WeaponBank_f
	weapon keys are not generally bound directly('bind 1 weapon 1'),
	rather the key is bound to a given bank ('bind 1 weaponbank 1')
==============
*/
void CG_WeaponBank_f(void)
{
	int num, i, curweap;
	int curbank = 0, curcycle = 0, bank = 0, cycle = 0;

	if (!cg.snap)
	{
		return;
	}

	//fretn - #447
	//osp-rtcw & et pause bug
	if (cg.snap->ps.pm_type == PM_FREEZE)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (TCE_CG_WeaponTimeDelta(cg.time, cg.weaponSelectTime) < cg_weaponCycleDelay.integer)
	{
		return; // force pause so holding it down won't go too fast

	}
	if (cg.weaponSelect == 60 || cg.weaponSelect == 62)
	{
		return;
	}

	if (cg.snap->ps.eFlags & 0x01000000)
	{
		return;
	}

	cg.weaponSelectTime = cg.time;  // flash the current weapon icon

	bank = atoi(CG_Argv(1));

#if defined(__linux__) || defined(_WIN32)
	if (bank <= 0 || bank > MAX_WEAP_BANKS_MP)
#else
	if (bank <= 0 || bank >= MAX_WEAP_BANKS_MP)
#endif
	{
		return;
	}

	curweap = cg.weaponSelect;
	CG_WeaponIndex(curweap, &curbank, &curcycle);       // get bank/cycle of current weapon

#if defined(__linux__) || defined(_WIN32)
	{
		int remembered = TCE_CG_RememberedBankWord(bank);
		if (!remembered)
		{
			cycle -= 1;
		}
		else
		{
			CG_WeaponIndex(remembered, &bank, &cycle);
			if (bank != curbank)
			{
				cycle -= 1;
			}
		}
	}
#else
	if (!cg.lastWeapSelInBank[bank])
	{
		num    = weapBanksMultiPlayer[bank][0];
		cycle -= 1; // cycle up to first weap
	}
	else
	{
		num = cg.lastWeapSelInBank[bank];
		CG_WeaponIndex(num, &bank, &cycle);
		if (bank != curbank)
		{
			cycle -= 1;
		}
	}

#endif

	for (i = 0; i < MAX_WEAPS_IN_BANK_MP; i++)
	{
#if defined(__linux__) || defined(_WIN32)
		num = TCE_CG_BankWeaponWord(bank, (cycle + i + 1) % MAX_WEAPS_IN_BANK_MP);
		if (!num)
		{
			num = TCE_CG_BankWeaponWord(bank, 0);
		}
#else
		num = getNextWeapInBank(bank, cycle + i);
#endif

		if (CG_WeaponSelectable(num))
		{
			break;
		}
		else
		{
			qboolean found = qfalse;
			switch (num)
			{
			case WP_CARBINE:
				if ((found = CG_WeaponSelectable(56)))
				{
					num = 56;
				}
				break;
			case WP_KAR98:
				if ((found = CG_WeaponSelectable(55)))
				{
					num = 55;
				}
				break;
			}

			if (found)
			{
				break;
			}
		}
	}

	if (i == MAX_WEAPS_IN_BANK_MP)
	{
		return;
	}

	// Arnout: don't allow another weapon switch when we're still swapping the gpg40, to prevent animation breaking
	if ((cg.snap->ps.weaponstate == WEAPON_RAISING || cg.snap->ps.weaponstate == WEAPON_DROPPING) &&
	    ((curweap == 55 || num == 55 || curweap == 56 || num == 56) ||
	     (curweap == WP_SILENCER || num == WP_SILENCER || curweap == 52 || num == 52) ||
	     (curweap == 60 || num == 60)))
	{
		return;
	}

	CG_FinishWeaponChange(curweap, num);

}

/*
===============
CG_Weapon_f
===============
*/
void CG_Weapon_f(void)
{
	int num;
//	int bank = 0, cycle = 0, newbank = 0, newcycle = 0;
//	qboolean banked = qfalse;

	if (!cg.snap)
	{
		return;
	}

	//fretn - #447
	//osp-rtcw & et pause bug
	if (cg.snap->ps.pm_type == PM_FREEZE)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.weaponSelect == 60 || cg.weaponSelect == 62)
	{
		return;
	}
	if (cg.snap->ps.eFlags & 0x01000000)
	{
		return;
	}

	num = atoi(CG_Argv(1));

// JPW NERVE
// weapon bind should execute weaponbank instead -- for splitting out class weapons, per Id request
	if (num < MAX_WEAP_BANKS_MP)
	{
		CG_WeaponBank_f();
	}
	return;
// jpw

/*	cg.weaponSelectTime = cg.time;	// flash the current weapon icon

	// Don't try to switch when in the middle of reloading.
	if ( cg.snap->ps.weaponstate == WEAPON_RELOADING )
		return;


	if ( num <= WP_NONE || num > WP_NUM_WEAPONS ) {
		return;
	}

	curweap = cg.weaponSelect;

	CG_WeaponIndex(curweap, &bank, &cycle);		// get bank/cycle of current weapon
	banked = CG_WeaponIndex(num, &newbank, &newcycle);		// get bank/cycle of requested weapon

	// the new weapon was not found in the reglar banks
	// assume the player want's to go directly to it if possible
	if(!banked) {
		if(CG_WeaponSelectable(num)) {
			CG_FinishWeaponChange(curweap, num);
			return;
		}
	}

	if(bank != newbank)
		cycle = newcycle - 1;	//	drop down one from the requested weap's cycle so it will
								//	try to initially cycle up to the requested weapon

	for(i = 0; i < MAX_WEAPS_IN_BANK; i++) {
		num = getNextWeapInBank(newbank, cycle+i);

		if(num == curweap)	// no other weapons in bank
			return;

		if(CG_WeaponSelectable(num)) {
			break;
		}
	}

	if(i == MAX_WEAPS_IN_BANK)
		return;

	CG_FinishWeaponChange(curweap, num);*/
}

/*
===================
CG_OutOfAmmoChange

The current weapon has just run out of ammo
===================
*/
void CG_OutOfAmmoChange(qboolean allowforceswitch)
{
	int i;
	int bank = 0, cycle = 0;
	int equiv = WP_NONE;

	//
	// trivial switching (Windows TC 30075480; retain original bank order)
	//

	if (cg.weaponSelect == WP_PLIERS || (cg.weaponSelect == WP_SATCHEL_DET && cg.predictedPlayerState.ammo[WP_SATCHEL_DET]))
	{
		return;
	}

	/* The original special-case returns above precede the snapshot read. */
	if (cg.snap->ps.eFlags & 0x01000000)
	{
		return;
	}

	/* Keep hands empty after throwing the last grenade; require manual weapon switch. */ // Line 4757
	if (TCE_IS_HAND_GRENADE(cg.weaponSelect) || cg.weaponSelect == TCE_WP_NONE)
	{
		return;
	} // Line 4761

	if (allowforceswitch)
	{
		if (cg.weaponSelect == WP_SMOKE_BOMB)
		{
			if (CG_WeaponSelectable(WP_LUGER))
			{
				cg.weaponSelect = WP_LUGER;
				CG_FinishWeaponChange(cg.predictedPlayerState.weapon, WP_LUGER);
				return;
			}
			else if (CG_WeaponSelectable(WP_COLT))
			{
				cg.weaponSelect = WP_COLT;
				CG_FinishWeaponChange(cg.predictedPlayerState.weapon, WP_COLT);
				return;
			}
		}
		else if (cg.weaponSelect == WP_LANDMINE)
		{
			if (CG_WeaponSelectable(WP_PLIERS))
			{
				cg.weaponSelect = WP_PLIERS;
				CG_FinishWeaponChange(cg.predictedPlayerState.weapon, WP_PLIERS);
				return;
			}
		}
		else if (cg.weaponSelect == WP_SATCHEL)
		{
			if (CG_WeaponSelectable(WP_SATCHEL_DET))
			{
				cg.weaponSelect = WP_SATCHEL_DET;
				return;
			}
		}
		else if (cg.weaponSelect == 60)
		{
			cg.weaponSelect = 35;
			return;
		}
		else if (cg.weaponSelect == 62)
		{
			cg.weaponSelect = 31;
			return;
		}

		// JPW NERVE -- early out if we just dropped dynamite, go to pliers
		if (cg.weaponSelect == WP_DYNAMITE)
		{
			if (CG_WeaponSelectable(WP_PLIERS))
			{
				cg.weaponSelect = WP_PLIERS;
				CG_FinishWeaponChange(cg.predictedPlayerState.weapon, WP_PLIERS);
				return;
			}
		}

		// JPW NERVE -- early out if we just fired Panzerfaust, go to pistola, then grenades
		if (cg.weaponSelect == 65)
		{
			for ( i = 0; i < MAX_WEAPS_IN_BANK_MP; i++ )
			{
				if (CG_WeaponSelectable(weapBanksMultiPlayer[2][i]))   // find a pistol
				{
					cg.weaponSelect = weapBanksMultiPlayer[2][i];
					CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);
					return;
				}
			}
			for ( i = 0; i < MAX_WEAPS_IN_BANK_MP; i++ )
			{
				if (CG_WeaponSelectable(weapBanksMultiPlayer[4][i]))   // find a grenade
				{
					cg.weaponSelect = weapBanksMultiPlayer[4][i];
					CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);
					return;
				}
			}
		}

		// if you're using an alt mode weapon, try switching back to the parent
		// otherwise, switch to the equivalent if you've got it
		if (cg.weaponSelect >= 55 && cg.weaponSelect <= 59)
		{
			cg.weaponSelect = equiv = getAltWeapon(cg.weaponSelect);    // base any further changes on the parent
			if (CG_WeaponSelectable(equiv))      // the parent was selectable, drop back to that
			{
				CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);//----(SA)
				return;
			}
		}


		// now try the opposite team's equivalent weap
		equiv = getEquivWeapon(cg.weaponSelect);

		if (equiv != cg.weaponSelect && CG_WeaponSelectable(equiv))
		{
			cg.weaponSelect = equiv;
			CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);//----(SA)
			return;
		}
	}

	//
	// more complicated selection
	//

	// didn't have available alternative or equivalent, try another weap in the bank
	CG_WeaponIndex(cg.weaponSelect, &bank, &cycle);     // get bank/cycle of current weapon

	// JPW NERVE -- more useful weapon changes -- check if rifle or pistol is still working, and use that if available
	for ( i = 0; i < MAX_WEAPS_IN_BANK_MP; i++ )
	{
		if (CG_WeaponSelectable(weapBanksMultiPlayer[3][i]))    // find a rifle
		{
			cg.weaponSelect = weapBanksMultiPlayer[3][i];
			CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);
			return;
		}
	}
	for ( i = 0; i < MAX_WEAPS_IN_BANK_MP; i++ )
	{
		if (CG_WeaponSelectable(weapBanksMultiPlayer[2][i]))    // find a pistol
		{
			cg.weaponSelect = weapBanksMultiPlayer[2][i];
			CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);
			return;
		}
	}

	// otherwise just do something
	for ( i = cycle; i < MAX_WEAPS_IN_BANK_MP; i++ )
	{
		equiv = getNextWeapInBank(bank, i);
		if (CG_WeaponSelectable(equiv))     // found a reasonable replacement
		{
			cg.weaponSelect = equiv;
			CG_FinishWeaponChange(cg.predictedPlayerState.weapon, cg.weaponSelect);//----(SA)
			return;
		}
	}


	// still nothing available, just go to the next
	// available weap using the regular selection scheme
	CG_NextWeap(qtrue);

}

/*
===================================================================================================

WEAPON EVENTS

===================================================================================================
*/

/* CG_MG42EFX is verified in tce_mg42_effect.c. */

// Note to self this is dead code
/*void CG_FLAKEFX (centity_t *cent, int whichgun)
{
	entityState_t *ent;
	vec3_t			forward, right, up;
	vec3_t			point;
	refEntity_t		flash;

	ent = &cent->currentState;

	VectorCopy (cent->currentState.pos.trBase, point);
	AngleVectors (cent->currentState.apos.trBase, forward, right, up);

	// gun 1 and 2 were switched
	if (whichgun == 2)
	{
		VectorMA (point, 136, forward, point);
		VectorMA (point, 31, up, point);
		VectorMA (point, 22, right, point);
	}
	else if (whichgun == 1)
	{
		VectorMA (point, 136, forward, point);
		VectorMA (point, 31, up, point);
		VectorMA (point, -22, right, point);
	}
	else if (whichgun == 3)
	{
		VectorMA (point, 136, forward, point);
		VectorMA (point, 10, up, point);
		VectorMA (point, 22, right, point);
	}
	else if (whichgun == 4)
	{
		VectorMA (point, 136, forward, point);
		VectorMA (point, 10, up, point);
		VectorMA (point, -22, right, point);
	}

	trap_R_AddLightToScene( point, 200 + (rand()&31),1.0, 0.6, 0.23, 0 );

	memset (&flash, 0, sizeof (flash));
	flash.renderfx = RF_LIGHTING_ORIGIN;
	flash.hModel = cgs.media.mg42muzzleflash;

	VectorCopy( point, flash.origin );
	AnglesToAxis (cg.refdefViewAngles, flash.axis);

	trap_R_AddRefEntityToScene( &flash );

	trap_S_StartSound( NULL, ent->number , CHAN_WEAPON, hflakWeaponSnd );
}*/


//----(SA)
/*
==============
CG_MortarEFX
	Right now mostly copied directly from Raf's MG42 FX, but with the optional addtion of smoke
==============
*/
void CG_MortarEFX(centity_t *cent)
{
	refEntity_t flash;

	if (cent->currentState.density & 1)
	{
		// smoke
		CG_ParticleImpactSmokePuff(cgs.media.smokePuffShader, cent->currentState.origin);
	}

	if (cent->currentState.density & 2)
	{
		float intensity;
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(Q3_VM)
		int sample = rand() & 31;
		if (!TCE_MortarLightFinite(sample, &intensity))
		{
			intensity = 0.75 + 8.0 / sample;
		}
#else
		intensity = 0.75 + 8.0 / (rand() & 31);
#endif
		trap_R_AddLightToScene(cent->currentState.origin, 256, intensity, 1.0, 1.0, 1.0, 0, 0);

		// muzzle flash
		memset(&flash, 0, sizeof(flash));
		flash.renderfx = RF_LIGHTING_ORIGIN;
		flash.hModel   = cgs.media.mg42muzzleflash;
		VectorCopy(cent->currentState.origin, flash.origin);
		AnglesToAxis(cg.refdefViewAngles, flash.axis);
		trap_R_AddRefEntityToScene(&flash);
	}
}

//----(SA)	end


// RF
/*
==============
CG_WeaponFireRecoil
==============
*/
void CG_WeaponFireRecoil(int weapon)
{
	float       pitch = 0.0f, yawScale = 0.0f;
	long double yaw;
#if defined(_WIN32)
	float negativeYaw;
#else
	float storedYaw;
#endif

	switch (weapon)
	{
	case 2: case 7: case 14: case 37: case 38:
	case 52: case 53: case 54: case 65:
		break;
	case 3: case 8: case 10: case 31: case 33: case 41: case 59: case 62:
		pitch    = (float)((long double)(rand() % 3 + 1) * (long double)0.3);
		yawScale = 0.6f;
		break;
	case 23: case 24: case 25: case 32:
		pitch    = 2.0f;
		yawScale = 1.0f;
		break;
	case 57: case 58:
		pitch = 0.3f;
		break;
	default:
		return;
	}

	yaw = (long double)(rand() & 0x7fff) *
	      (long double)3.0518509447574615e-05f - 0.5L;
	yaw = (yaw + yaw) * (long double)yawScale;
#if defined(_WIN32)
	/* Windows rounds the negative lane before scaling, but retains yaw. */
	negativeYaw        = (float)-yaw;
	cg.kickAVel[YAW]   = (float)(yaw * 30.0L);
	cg.kickAVel[PITCH] = (float)(-(long double)pitch * 30.0L);
	cg.kickAVel[ROLL]  = (float)((long double)negativeYaw * 30.0L);
#else
	/* Linux spills yaw before producing both signed lanes. */
	storedYaw          = (float)yaw;
	cg.kickAVel[PITCH] = (float)(-(long double)pitch * 30.0L);
	cg.kickAVel[YAW]   = (float)((long double)storedYaw * 30.0L);
	cg.kickAVel[ROLL]  = (float)(-(long double)storedYaw * 30.0L);
	cg.recoilPitch     = (float)((long double)cg.recoilPitch - 0.0L);
#endif
}


/*
================
CG_FireWeapon

Caused by an EV_FIRE_WEAPON event

================
*/
/* Original CG_EliteEffectSound30076de0 / Linux000cd6ee. Both sides of
 * the room transition are retained, including its repeated old-side sound. */
void CG_EliteEffectSound(centity_t *cent, int volume);


/* The grenade callout has no binary32 intermediate between its arithmetic
 * and conversion. Windows consumes __ftol's low32; Linux uses FISTP32. */
static int CG_TCEFireWarningVolume853(void)
{
	return TCE_TruncateNativeInteger((1.0L - (long double)tceFlash.deafness) * 127.0L);
}

#if defined(_WIN32)
/* Distance spills its three differences, but its native x87 result stays wide
 * until the sound attenuation calculation consumes it. */
static long double CG_TCESoundDistanceValue(const vec3_t origin)
{
	vec3_t delta;
	VectorSubtract(cg.refdef.vieworg, origin, delta);
	return TCE_VectorLengthValue(delta);
}
#endif

/* TC sound attenuation, including the platform-specific range clamp. */
int CG_SoundVolume(vec3_t origin, float amount, float range, int linear)
{
#if defined(_WIN32)
	long double distance = CG_TCESoundDistanceValue(origin);
#else
	long double distance     = Distance(origin, cg.refdef.vieworg);
#endif
	long double nearDistance = (long double)range * (linear ? 0.01f : 0.1f);
	long double gain, result;
	float       deafness;

	if (tceSmokeNewBBox)
	{
		distance *= 0.8f;
	}
#if defined(_WIN32)
	/* The Windows original stores nearDistance as a float before clamping. */
	nearDistance = (float)nearDistance;
	if (!(distance >= nearDistance))
	{
		distance = nearDistance;
	}
#else
	if (distance < nearDistance)
	{
		distance = nearDistance;
	}
#endif
	if (linear)
	{
#if defined(__linux__)
		gain = (1.0L / distance) * nearDistance;
#else
		gain = nearDistance / distance;
#endif
	}
	else
	{
#if defined(__linux__)
		gain = (1.0L / (distance * distance)) * (nearDistance * nearDistance);
#else
		gain = (nearDistance * nearDistance) / (distance * distance);
#endif
	}
	result = (long double)amount * gain;

	deafness = tceFlash.deafness;
	if (!TCE_FloatIsZeroOrNaN(deafness))
	{
		result *= 1.0L - tceFlash.deafness;
#if defined(__linux__)
		/* The native JBE keeps an unordered result for integer conversion. */
		if (result < 0.0L)
#else
		if (!(result >= 0.0L))
#endif
		{
			result = 0.0L;
		}
	}
	return TCE_TruncateNativeInteger(result);
}

/* Original CG_FireWeapon platform schedules, connected to the actual
 * mutable cgame fields and cached media. Extraction frames and direct
 * sound/vector/reverb dependencies remain separately tracked. */

static void CG_TCEFireSway855(void)
{
	unsigned int holdBits = (unsigned int)cg.time + 100u;
	long double  angle, instability;

	memcpy(&cg.tceShotHoldUntil, &holdBits, sizeof(cg.tceShotHoldUntil));
	angle = (long double)(rand() & 0x7fff) *
	        (long double)3.0518509447574615e-05f;
	instability = (long double)cg.predictedPlayerState.stats[STAT_TCE_SHOT_INSTABILITY] *
	              (long double)0.0010000000474974513f;
#if defined(_WIN32)
	/* The Windows original spills instability and uses a binary32 period. */
	instability = (float)instability;
	angle      *= (long double)6.2831854820251465f;
#else
	angle *= (long double)6.283185307179586;
#endif
	cg.tceSwayVertical = (float)(sinl(angle) * instability *
	                             1.5L + (long double)cg.tceSwayVertical);
	cg.tceSwayHorizontal = (float)(cosl(angle) * instability *
	                               1.5L + (long double)cg.tceSwayHorizontal);
}


static void CG_TCEFireSound855(centity_t *cent, tce_weaponInfo_t *weap, int *sounds)
{
	int         count, index, volume, reverb, weapon;
	int         *echo = weap->flashEchoSound;
	centity_t   *source;
	vec3_t      direction, position;
	float       attenuation;
	long double distance;

	for (count = 0; count < 4 && sounds[count]; ++count)
	{
	}
	if (count <= 0)
	{
		return;
	}
	index = rand() % count;
	if (!sounds[index])
	{
		return;
	}
	attenuation = tceFlash.deafness;
	if (attenuation == 1.0f || TCE_FloatIsNaN(attenuation))
	{
		return;
	}

	source = &cg_entities[cent->currentState.number];
	weapon = cent->currentState.weapon;
	if (!weaponDef[weapon].suppressed && !weaponDef[weapon].subsonic)
	{
		volume = TCE_TruncateNativeInteger(
			(1.0L - (long double)tceFlash.deafness) * 127.0L);
	}
	else
	{
		volume = CG_SoundVolume(source->currentState.pos.trBase, 127.0f, 1800.0f, 0);
	}
	trap_S_StartSoundExVControl(NULL, cent->currentState.number, CHAN_WEAPON,
	                            sounds[index], SND_NOCUT, volume);
	reverb = weap->flashReverbVolume;
	if (reverb)
	{
		reverb = TCE_TruncateNativeInteger((long double)volume * (long double)reverb *
		                                   (long double)0.003921568859368563f);
	}
	else
	{
		reverb = volume;
	}
	CG_EliteEffectSound(source, reverb);
	/* Echo variants are an independent list: a weapon may supply several
	 * close shots but only one distant report. Reusing the close-shot index
	 * intermittently selects an empty echo slot for custom weapons. */
	for (count = 0; count < 4 && echo[count]; ++count)
	{
	}
	if (!count)
	{
		return;
	}
	index = rand() % count;

#if defined(__linux__)
	/* Linux converts this before normalization; Windows converts it afterward. */
	volume = TCE_TruncateNativeInteger((long double)volume * 0.5L);
#endif
	VectorSubtract(source->currentState.pos.trBase, cg.refdef_current->vieworg, direction);
	distance = TCE_VectorNormalizeValue(direction);
	if (!(distance > 512.0L && distance < 4096.0L))
	{
		return;
	}
	position[0] = (float)((long double)direction[0] * 64.0L +
	                      (long double)cg.refdef_current->vieworg[0]);
	position[1] = (float)((long double)direction[1] * 64.0L +
	                      (long double)cg.refdef_current->vieworg[1]);
	position[2] = (float)((long double)direction[2] * 64.0L +
	                      (long double)cg.refdef_current->vieworg[2]);
#if defined(_WIN32)
	volume = TCE_TruncateNativeInteger((long double)volume * 0.5L);
#endif
	trap_S_StartSoundExVControl(position, cent->currentState.number, CHAN_WEAPON,
	                            echo[index], SND_NOCUT, volume);
}

/* TCE room response with live room lookups and native rounding points. */

static void CG_TCESoundZonePosition856(float distance, vec3_t position)
{
	refdef_t *view = cg.refdef_current;
	int      i;
	for (i = 0; i < 3; ++i)
	{
		position[i] = (float)((long double)distance * (long double)view->viewaxis[1][i] +
		                      (long double)view->vieworg[i]);
	}
}

void CG_EliteEffectSound(centity_t *cent, int volume)
{
	int          weapon, active, amount, elapsed;
	unsigned int elapsedBits;
	float        distance, blend = 1.0f, storedScale;
	long double  scale, normalized;
	vec3_t       direction, position;

	if (!volume)
	{
		return;
	}
	weapon = cent->currentState.weapon;
		if (weapon == 1 || TCE_IS_HAND_GRENADE(weapon) || weapon == 30 ||
	    weapon == 12 || weapon == 21 || weapon == 11 ||
	    weaponDef[weapon].subsonic || weaponDef[weapon].suppressed)
	{
		return;
	}
	if (!cg.tceSoundZoneSounds[0][0] && !cg.tceSoundZoneSounds[1][0])
	{
		return;
	}

	VectorSubtract(cent->currentState.pos.trBase, cg.refdef_current->vieworg, direction);
	normalized = TCE_VectorNormalizeValue(direction);
	distance   = (float)normalized;
#if defined(_WIN32)
	/* The Windows C0 test also clamps an unordered result. */
	if (!(normalized >= 64.0L))
	{
		distance = 64.0f;
	}
#else
	if (normalized < 64.0L)
	{
		distance = 64.0f;
	}
#endif
	elapsedBits = (unsigned int)cg.time - (unsigned int)cg.tceSoundZoneTransitionTime;
	memcpy(&elapsed, &elapsedBits, sizeof(elapsed));
	if (elapsed < 1000)
	{
		blend = (float)((long double)elapsed * (long double)0.0010000000474974513f);
	}
	scale       = (long double)cg_snd_reverb.integer * (long double)0.003921568859368563f;
	storedScale = (float)scale;
	active      = cg.tceSoundZoneActive;
	if (cg.tceSoundZoneSounds[active][0])
	{
#if defined(_WIN32)
		amount = TCE_TruncateNativeInteger((long double)volume *
		                                   (long double)storedScale * (long double)blend);
#else
		amount = TCE_TruncateNativeInteger((long double)volume * (long double)blend * scale);
#endif
		CG_TCESoundZonePosition856(distance, position);
		trap_S_StartSoundExVControl(position, -1, CHAN_WEAPON,
		                            cgs.gameSounds[cg.tceSoundZoneEffects[active][0]], SND_NOCUT, amount);
		CG_TCESoundZonePosition856(-distance, position);
		trap_S_StartSoundExVControl(position, -1, CHAN_WEAPON,
		                            cgs.gameSounds[cg.tceSoundZoneEffects[cg.tceSoundZoneActive][1]], SND_NOCUT, amount);
	}

	active = cg.tceSoundZoneActive;
	if (cg.tceSoundZoneSounds[1 - active][0] &&
	    (blend < 1.0f || TCE_FloatIsNaN(blend)))
	{
		amount = TCE_TruncateNativeInteger((1.0L - (long double)blend) *
		                                   (long double)volume * (long double)storedScale);
		CG_TCESoundZonePosition856(distance, position);
		trap_S_StartSoundExVControl(position, -1, CHAN_WEAPON,
		                            cgs.gameSounds[cg.tceSoundZoneEffects[1 - cg.tceSoundZoneActive][0]], SND_NOCUT, amount);
		CG_TCESoundZonePosition856(-distance, position);
		/* Both original old-side calls use the first effect. */
		trap_S_StartSoundExVControl(position, -1, CHAN_WEAPON,
		                            cgs.gameSounds[cg.tceSoundZoneEffects[1 - cg.tceSoundZoneActive][0]], SND_NOCUT, amount);
	}
}

/* Original fire controller: retain initial media but reread live entity state. */



void CG_FireWeapon(centity_t *cent)
{
	entityState_t    *ent = &cent->currentState;
	tce_weaponInfo_t *weap;
	int              weapon, count, index, volume;
	int              *sound;

	if (cg.tcePortalScopeRendering)
	{
		CG_Printf("ELITE PORTAL: CG_FireWeapon\n");
	}
	if (ent->eFlags & 0x8000)
	{
		int tank = cg_entities[cg_entities[cg_entities[ent->number].tagParent].tankparent].currentState.density & 8;
		trap_S_StartSound(NULL, ent->number, CHAN_WEAPON,
		                  tank ? cgs.media.hWeaponSnd_2 : cgs.media.hWeaponSnd);
		cent->muzzleFlashTime = cg.time;
		return;
	}
	if (ent->eFlags & (0x20 | 0x400000))
	{
		if (!(ent->eFlags & 0x400000))
		{
			trap_S_StartSound(NULL, ent->number, CHAN_WEAPON, cgs.media.hWeaponSnd);
		}
		if (cg_brassTime.integer > 0)
		{
			CG_MachineGunEjectBrass(cent);
		}
		cent->muzzleFlashTime = cg.time;
		return;
	}
	weapon = ent->weapon;
	if (!weapon)
	{
		return;
	}
	if (weapon >= 64)
	{
		CG_Error("CG_FireWeapon: ent->weapon >= WP_NUM_WEAPONS");
		return;
	}
	weap = &tce_cg_weapons[weapon];
	if (ent->clientNum == cg.snap->ps.clientNum)
	{
		cg.lastFiredWeapon = weapon;
	}
	cent->muzzleFlashTime = cg.time;
	if (ent->number == cg.snap->ps.clientNum)
	{
		CG_WeaponFireRecoil(ent->weapon);
		CG_TCEFireSway855();
	}
	if (ent->number == cg.snap->ps.clientNum && cg_predictBullets.integer > 0 && !cgs.tceWeaponWallAvoidance)
	{
		CG_PredictedFire(cent);
	}
	if (ent->number == cg.snap->ps.clientNum && ent->weapon == 46 && cg.tceAimRequested)
	{
		unsigned int zoomBits = (unsigned int)cg.time - 300u;
		cg.tceAimRequested = 0;
		cg.tceAimActive    = 0;
		memcpy(&cg.zoomTime, &zoomBits, sizeof(cg.zoomTime));
		cg.tceAimSyncTime  = cg.zoomTime;
		cg.tceAimRetryTime = 0;
	}
	if (ent->weapon == 60 && ent->clientNum == cg.snap->ps.clientNum)
	{
		cg.mortarImpactTime        = -1;
#if defined(__linux__)
		memcpy(&cg.mortarFireAngles[YAW], &cg.predictedPlayerState.viewangles[YAW], sizeof(float));
		memcpy(&cg.mortarFireAngles[PITCH], &cg.predictedPlayerState.viewangles[PITCH], sizeof(float));
#else
		memcpy(&cg.mortarFireAngles[PITCH], &cg.predictedPlayerState.viewangles[PITCH], sizeof(float));
		memcpy(&cg.mortarFireAngles[YAW], &cg.predictedPlayerState.viewangles[YAW], sizeof(float));
#endif
	}
	weapon = ent->weapon;
	if (weapon == 66)
	{
		if (cent->pe.lightningFiring)
		{
			return;
		}
	}
	else if (TCE_IS_HAND_GRENADE(weapon) || weapon == 15 || weapon == 22 ||
	         weapon == 26 || weapon == 27 || weapon == 29 || weapon == 30)
	{
		if (weapon == 9 && cgs.clientinfo[ent->number].infoValid &&
		    cgs.clientinfo[ent->number].team == cg.snap->ps.persistant[PERS_TEAM])
		{
			int team = cgs.clientinfo[ent->number].team;
			if (team == 1 || team == 2)
			{
#if defined(__linux__)
				index  = rand() % 2;
				volume = CG_TCEFireWarningVolume853();
#else
				volume = CG_TCEFireWarningVolume853();
				index  = rand() % 2;
#endif
				trap_S_StartSoundVControl(NULL, ent->number, CHAN_WEAPON,
				                          cgs.media.tceRoundWarning[team - 1][index], volume);
			}
		}
		if (ent->apos.trBase[0] > 0.0f)
		{
			return;
		}
	}
	if (ent->weapon == 55)
	{
		if (ent->clientNum == cg.snap->ps.clientNum)
		{
			cg.weaponSelect = 23;
		}
	}
	else if (ent->weapon == 56 && ent->clientNum == cg.snap->ps.clientNum)
	{
		cg.weaponSelect = 24;
	}
	sound = weap->flashSound;
	if ((ent->event & ~EV_EVENT_BITS) == EV_FIRE_WEAPON_LASTSHOT)
	{
		for (count = 0; count < 4 && weap->lastShotSound[count]; ++count)
		{
		}
		if (count)
		{
			sound = weap->lastShotSound;
		}
	}
	if (ent->eFlags & 0x40000)
	{
		return;
	}
	CG_TCEFireSound855(cent, weap, sound);
	if (BG_CheckUTWeapon(ent->weapon))
	{
		weapon = ent->weapon;
		if (!TCE_IS_HAND_GRENADE(weapon) && weapon != 15 && weapon != 22 && // Line 5522
		    weapon != 26 && weapon != 27 && weapon != 1 && weapon != 30) // Line 5523
		{
			cent->tceFireEffectPending = 1;
		}
	}
	weapon = ent->weapon;
	if (weaponDef[weapon].bolt)
	{
		return;
	}
	if (weaponDef[weapon].singleReload && !ent->eventParm)
	{
		return;
	}
	if (!weap->ejectBrass || cg_brassTime.integer < 1)
	{
		return;
	}
	cent->tceEjectPending = 1;
}



// Ridah
/*
=================
CG_AddSparks
=================
*/
void CG_AddSparks(vec3_t origin, vec3_t dir, int speed, int duration, int count, float randScale)
{
	localEntity_t *le;
	refEntity_t   *re;
	vec3_t        velocity;
	int           i;

	for (i = 0; i < count; i++)
	{
		le = CG_AllocLocalEntity();
		re = &le->refEntity;

		VectorSet(velocity, dir[0] + crandom() * randScale, dir[1] + crandom() * randScale, dir[2] + crandom() * randScale);
		VectorScale(velocity, (float)speed, velocity);

		le->leType        = LE_SPARK;
		le->startTime     = cg.time;
		le->endTime       = le->startTime + duration - (int)(0.5 * random() * duration);
		le->lastTrailTime = cg.time;

		VectorCopy(origin, re->origin);
		AxisCopy(axisDefault, re->axis);

		le->pos.trType = TR_GRAVITY_LOW;
		VectorCopy(origin, le->pos.trBase);
		VectorMA(le->pos.trBase, 2 + random() * 4, dir, le->pos.trBase);
		VectorCopy(velocity, le->pos.trDelta);
		le->pos.trTime = cg.time;

		le->refEntity.customShader = cgs.media.sparkParticleShader;

		le->bounceFactor = 0.9;

//		le->leBounceSoundType = LEBS_BLOOD;
//		le->leMarkType = LEMT_BLOOD;
	}
}
/*
=================
CG_AddBulletParticles
=================
*/
void CG_TCEAddLocalBulletSparks(vec3_t origin, vec3_t dir, int speed, int duration, int count, float randScale)
{
	int i, j;
	for (i = 0; i < count; ++i)
	{
		localEntity_t *le = CG_AllocLocalEntity();
		vec3_t        velocity;
		for (j = 0; j < 3; ++j)
		{
			double randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5;
			velocity[j] = (float)((double)speed * (dir[j] + (randomValue + randomValue) * randScale));
		}
		le->leType        = LE_SPARK;
		le->startTime     = cg.time;
		le->endTime       = cg.time + duration - (int)((double)(rand() & 32767) * (1.0f / 32767.0f) * duration * 0.5);
		le->lastTrailTime = cg.time;
		VectorCopy(origin, le->refEntity.origin);
		AxisCopy(axisDefault, le->refEntity.axis);
		le->pos.trType = (trType_t)7; /* TC low gravity, original30077100. */
		for (j = 0; j < 3; ++j)
			le->pos.trBase[j] = (float)(origin[j] + ((double)(rand() & 32767) * (1.0f / 32767.0f) * 4 + 2) * dir[j]);
		VectorCopy(velocity, le->pos.trDelta);
		le->pos.trTime             = cg.time;
		le->refEntity.customShader = cgs.media.bulletParticleTrailShader;
		le->bounceFactor           = 0.9f;
	}
}

/* Windows30077bb0 / Linux CG_AddBulletParticles000c3e20.  This is the
 * event emitter, distinct from the local-entity wall sparks at30077100. */
void CG_AddBulletParticles(vec3_t origin, vec3_t dir, int speed, int duration, int count, float randScale)
{
	int i, j;
	(void)duration; /* Original uses a fresh300..599ms lifetime per particle. */
	for (i = 0; i < count; ++i)
	{
		vec3_t velocity, position;
#ifdef _WIN32
		double z;
#else
		long double z;
#endif
		for (j = 0; j < 2; ++j)
		{
#ifdef _WIN32
			double randomValue = (double)(rand() & 32767) * (double)(1.0f / 32767.0f) - 0.5;
#else
			long double randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
#endif
			velocity[j] = (float)(dir[j] + (randomValue + randomValue) * randScale);
		}
#ifdef _WIN32
		z = (double)(rand() & 32767) * (double)(1.0f / 32767.0f) - 0.5;
		z = dir[2] + (z + z) * randScale;
#else
		z = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
		/* Linux c3f1d stores z before scaling, just like the other axes. */
		z = (float)(dir[2] + (z + z) * randScale);
#endif
		/* Windows retains z through scaling; Linux spills all three axes. */
		velocity[0] *= (float)speed;
		velocity[1] *= (float)speed;
		velocity[2]  = (float)((float)speed * z);
		for (j = 0; j < 3; ++j)
		{
#ifdef _WIN32
			position[j] = (float)(origin[j] + ((double)(rand() & 32767) * (double)(1.0f / 32767.0f) * 4.0 + 2.0) * dir[j]);
#else
			position[j] = (float)(((long double)(rand() & 32767) * (4.0f / 32767.0f) + 2.0L) * dir[j] + origin[j]);
#endif
		}
		CG_TCEParticleBulletDebris(position, velocity, rand() % 300 + 300);
	}
}

/* Windows30077330 / Linux CG_EliteAddBulletParticles000c3042. */
void CG_EliteAddBulletParticles(vec3_t origin, vec3_t dir, int speed, int duration, int count, float randScale)
{
#ifdef _WIN32
	int i, j;
	for (i = 0; i < count; ++i)
	{
		vec3_t velocity, position;
		double length, randomValue;
		for (j = 0; j < 3; ++j)
		{
			randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5;
			velocity[j] = (float)(randomValue + randomValue);
		}
		length = sqrt((double)velocity[0] * velocity[0] + (double)velocity[1] * velocity[1] + (double)velocity[2] * velocity[2]);
		if (length)
		{
			/* Original3007e520 computes one reciprocal, then multiplies all axes. */
			double inverseLength = 1.0 / length;
			for (j = 0; j < 3; ++j)
				velocity[j] = (float)(inverseLength * (double)velocity[j]);
		}
		for (j = 0; j < 3; ++j)
			velocity[j] = (float)((double)velocity[j] * randScale + dir[j]);
		for (j = 0; j < 3; ++j)
		{
			randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f);
			velocity[j] = (float)((randomValue + 2.0f) * (float)speed * velocity[j]);
		}
		VectorCopy(origin, position);
		randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f);
		CG_ParticleBulletDebris(position, velocity, (int)((randomValue + 1.0f) * (float)duration * 0.5f));
	}
#else
	/* Linux c3042 retains scalar expressions until their native stores. */
	int i, axis;
	for (i = 0; i < count; ++i)
	{
		vec3_t velocity, position;
		long double randomValue;
		for (axis = 0; axis < 3; ++axis)
		{
			randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
			velocity[axis] = (float)(randomValue + randomValue);
		}
		VectorNormalize(velocity);
		for (axis = 0; axis < 3; ++axis)
		{
			velocity[axis] = (float)((long double)velocity[axis] * randScale + dir[axis]);
		}
		for (axis = 0; axis < 3; ++axis)
		{
			randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f);
			velocity[axis] = (float)((randomValue + 2.0L) * (float)speed * velocity[axis]);
		}
		VectorCopy(origin, position);
		randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f);
		CG_ParticleBulletDebris(position, velocity,
		                       TCE_TruncateNativeInteger((randomValue + 1.0L) * (float)duration * 0.5L));
	}
#endif
}

#ifndef _WIN32
/* Linux c325c is exported but has no internal caller in the original module. */
void CG_AddEliteSparks(vec3_t origin, int count)
{
	int i, axis;
	for (i = 0; i < count; ++i)
	{
		localEntity_t *le = CG_AllocLocalEntity();
		le->leType = LE_FUSE_SPARK;
		le->startTime = cg.time;
		le->endTime = TCE_AddInt32(cg.time, 500);
		le->lastTrailTime = cg.time;
		VectorCopy(origin, le->refEntity.origin);
		le->pos.trType = TR_GRAVITY_FLOAT;
		VectorCopy(origin, le->pos.trBase);
		for (axis = 0; axis < 3; ++axis)
		{
			long double value = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
			le->pos.trDelta[axis] = (float)(value + value);
		}
		VectorNormalize(le->pos.trDelta);
		VectorScale(le->pos.trDelta, 50.0f, le->pos.trDelta);
		le->pos.trTime = cg.time;
	}
}
#endif

void CG_AddDirtBulletParticles(vec3_t origin, vec3_t dir, int speed, int duration, int count, float randScale, float width, float height, float alpha, qhandle_t shader)
{
	vec3_t velocity, pos, color;
	int    i;
#ifdef _WIN32
	float  randomValue;
#endif
	TCE_CG_LightForParticleSimple(TCE_CG_MapLightGrid(), origin, color);
	VectorSet(velocity, 0, 0, (float)speed);
	VectorCopy(origin, pos);
	CG_ParticleDirtBulletDebris_Core(pos, velocity, duration, width, height, alpha, color, shader);
	for (i = 0; i < count; ++i)
	{
#ifdef _WIN32
		randomValue = (float)(rand() & 32767) * (1.0f / 32767.0f) - 0.5f;
		velocity[0] = (randomValue + randomValue) * dir[0] * randScale * (float)speed;
		randomValue = (float)(rand() & 32767) * (1.0f / 32767.0f) - 0.5f;
		velocity[1] = (randomValue + randomValue) * dir[1] * randScale * (float)speed;
		velocity[2] = (float)(rand() & 32767) * (1.0f / 32767.0f) * (float)speed * dir[2];
#else
		/* Native x/y keep the exact integer speed in double storage, while z
		 * reloads the float speed used by the initial vertical particle. */
		int axis;
		for (axis = 0; axis < 2; ++axis)
		{
			long double randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
			velocity[axis] = (float)((randomValue + randomValue) * dir[axis] * (double)speed * randScale);
		}
		velocity[2] = (float)((long double)(rand() & 32767) * dir[2] * (float)speed * (1.0f / 32767.0f));
#endif
		CG_ParticleDirtBulletDebris_Core(pos, velocity, duration + rand() % (duration >> 1),
		                                 width, height, alpha, color, shader);
	}
}

/*
=================
CG_AddDebris
=================
*/
void CG_AddDebris(vec3_t origin, vec3_t dir, int speed, int duration, int count)
{
#ifdef _WIN32
	int i, j, timeAdd;
	for (i = 0; i < count; ++i)
	{
		localEntity_t *le = CG_AllocLocalEntity();
		vec3_t        unitvel, velocity;
		double        randomValue;
		for (j = 0; j < 2; ++j)
		{
			randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5;
			unitvel[j]  = (float)(dir[j] + (randomValue + randomValue) * 0.9);
		}
		randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f);
		unitvel[2]  = (float)(fabs(dir[2]) > 0.5 ? (0.2 + randomValue * 0.8) * dir[2] : randomValue * 0.6);
		/* The TC binary draws a separate speed multiplier for each axis. */
		for (j = 0; j < 3; ++j)
		{
			randomValue = (double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5;
			velocity[j] = (float)(((randomValue + randomValue) * 0.5 + 1.0) * (float)speed * unitvel[j]);
		}
		le->leType        = LE_DEBRIS;
		le->startTime     = cg.time;
		randomValue       = (double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5;
		le->endTime       = le->startTime - (int)((randomValue + randomValue) * (float)duration * -0.8) + duration;
		le->lastTrailTime = cg.time;
		VectorCopy(origin, le->refEntity.origin);
		AxisCopy(axisDefault, le->refEntity.axis);
		le->pos.trType = (trType_t)7;
		VectorCopy(origin, le->pos.trBase);
		VectorCopy(velocity, le->pos.trDelta);
		le->pos.trTime = cg.time;
		timeAdd        = (int)((double)(rand() & 32767) * (1.0f / 32767.0f) * 40.0 + 10.0);
		TCE_BG_EvaluateTrajectory(&le->pos, cg.time + timeAdd, le->pos.trBase, qfalse, -1, 1.0f);
		le->bounceFactor = 0.5f;
		le->effectWidth  = (float)(((double)(rand() & 32767) * (1.0f / 32767.0f) + 1.0) * 5.0f);
		le->effectFlags |= 1;
	}
#else
	/* Linux c4268 uses exact integer speed and a stored float time offset. */
	int i, axis;
	for (i = 0; i < count; ++i)
	{
		localEntity_t *le = CG_AllocLocalEntity();
		vec3_t unitvel, velocity;
		long double randomValue;
		int timeAdd;
		for (axis = 0; axis < 2; ++axis)
		{
			randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
			unitvel[axis] = (float)((randomValue + randomValue) * (double)0.9 + dir[axis]);
		}
		randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f);
		unitvel[2] = (float)(fabs(dir[2]) > 0.5 ?
		                         (randomValue * (double)0.8 + (double)0.2) * dir[2] :
		                         randomValue * (double)0.6);
		for (axis = 0; axis < 3; ++axis)
		{
			randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
			velocity[axis] = (float)(((randomValue + randomValue) * (double)speed * 0.5L +
			                          (double)speed) * unitvel[axis]);
		}
		le->leType = LE_DEBRIS;
		le->startTime = cg.time;
		randomValue = (long double)(rand() & 32767) * (1.0f / 32767.0f) - 0.5L;
		le->endTime = TCE_AddInt32(TCE_AddInt32(le->startTime, duration),
		                         TCE_TruncateNativeInteger((randomValue + randomValue) * (float)duration * (double)0.8));
		le->lastTrailTime = cg.time;
		VectorCopy(origin, le->refEntity.origin);
		AxisCopy(axisDefault, le->refEntity.axis);
		le->pos.trType = (trType_t)7;
		VectorCopy(origin, le->pos.trBase);
		VectorCopy(velocity, le->pos.trDelta);
		le->pos.trTime = cg.time;
		timeAdd = TCE_TruncateNativeInteger((float)((long double)(rand() & 32767) *
		                                           (1.0f / 32767.0f) * 40.0f + 10.0f));
		TCE_BG_EvaluateTrajectory(&le->pos, TCE_AddInt32(cg.time, timeAdd), le->pos.trBase, qfalse, -1, 1.0f);
		le->bounceFactor = 0.5f;
		le->effectWidth = (float)((long double)(rand() & 32767) * (5.0f / 32767.0f) + 5.0f);
		le->effectFlags |= 1;
	}
#endif
}
// done.


/*
==============
CG_WaterRipple
==============
*/
void CG_WaterRipple(qhandle_t shader, vec3_t loc, vec3_t dir, int size, int lifetime)
{
	localEntity_t *le;
	refEntity_t   *re;

	le          = CG_AllocLocalEntity();
	le->leType  = LE_SCALE_FADE;
	le->leFlags = LEF_PUFF_DONT_SCALE;

	le->startTime = cg.time;
	le->endTime   = cg.time + lifetime;
	le->lifeRate  = 1.0 / (le->endTime - le->startTime);

	re = &le->refEntity;
	VectorCopy(loc, re->origin);
	/* FILD keeps integer time exact until the final float store. */
	re->shaderTime    = (float)((double)cg.time * 0.001f);
	re->reType        = RT_SPLASH;
	re->radius        = size;
	re->customShader  = shader;
	re->shaderRGBA[0] = 0xff;
	re->shaderRGBA[1] = 0xff;
	re->shaderRGBA[2] = 0xff;
	re->shaderRGBA[3] = 0xff;
	le->color[3]      = 1.0;
}

/*
=================
CG_MissileHitWall

Caused by an EV_MISSILE_MISS event, or directly by local bullet tracing

ClientNum is a dummy field used to define what sort of effect to spawn
=================
*/
void CG_MissileHitWall(int weapon, int effect, vec3_t origin, vec3_t dir, int surfaceFlags)
{
	CG_TCEMissileHitWall(weapon, effect, origin, dir, dir, (unsigned)surfaceFlags, 0, 0);
}

/*
==============
CG_MissileHitWallSmall
==============
*/
/* Entire original3007b010; unused weapon/client arguments remain ABI-compatible. */
void CG_MissileHitWallSmall(int weapon, int clientNum, vec3_t origin, vec3_t dir)
{
	vec3_t position, velocity;
	vec4_t projection = { 0, 0, -1, 80 }, color = { 1, 1, 1, 1 };
	int    sound = cgs.media.sfx_rockexp;
	int    mark  = cgs.media.burnMarkShader;
	(void)weapon; (void)clientNum;
	VectorMA(origin, 16, dir, position); VectorScale(dir, 64, velocity);
	CG_ParticleExplosion("explode1", position, velocity, 600, 6, 50, qtrue);
	CG_AddDebris(origin, dir, 280, 1400, 7 + rand() % 2);
	if (sound)
	{
		trap_S_StartSound(origin, -1, CHAN_AUTO, sound);
	}
	trap_R_ProjectDecal(mark, 1, (vec3_t *)origin, projection, color, cg_markTime.integer, cg_markTime.integer >> 4);
}

/*
=================
CG_MissileHitPlayer
=================
*/
/* Entire original3007b150 / Linux000c9116: white blood-light input. */
void CG_MissileHitPlayer(centity_t *cent, int weapon, vec3_t origin, vec3_t dir, int entityNum)
{
	(void)cent;
	CG_Bleed(origin, entityNum, tv(1.0f, 1.0f, 1.0f));
	if (weapon == 1)
	{
		CG_TCEMissileHitWall(1, 0, origin, dir, dir, 16, 0, 0);
	}
	else if (weapon == 4 || weapon == 65)
	{
		CG_TCEMissileHitWall(weapon, 0, origin, dir, dir, 0, 0, 0);
	}
}

/*
============================================================================

VENOM GUN TRACING

============================================================================
*/

//----(SA)	all changes to venom below should be mine
#define DEFAULT_VENOM_COUNT 10
//#define DEFAULT_VENOM_SPREAD 20
//#define DEFAULT_VENOM_SPREAD 400
#define DEFAULT_VENOM_SPREAD 700

/*
============================================================================

BULLETS

============================================================================
*/

/*
===============
CG_SpawnTracer
===============
*/
static localEntity_t *CG_SpawnTracer(int sourceEnt, vec3_t pstart, vec3_t pend, int tracerColor,
                                     float tracerSpeed, float tracerLength, float tracerWidth)
{
	localEntity_t *le;
	float         dist, travelTime;
	vec3_t        dir;
	vec3_t        start, end;

	VectorCopy(pstart, start);
	VectorCopy(pend, end);

	// DHM - make MG42 tracers line up
	if (sourceEnt >= 0 && sourceEnt < MAX_GENTITIES &&
	    (cg_entities[sourceEnt].currentState.eFlags & EF_MG42_ACTIVE))
	{
		start[2] -= 42;
	}

	VectorSubtract(end, start, dir);
	dist = VectorNormalize(dir);
	if (!(dist > 0) || !(tracerSpeed > 0))
	{
		return NULL;
	}
	if (!(tracerLength > 0))
	{
		tracerLength = 1.0f;
	}
	if (tracerLength >= dist)
	{
		tracerLength = dist * 0.5f;
	}

	// subtract the length of the tracer from the end point, so we dont go through the end point
	VectorMA(end, -tracerLength, dir, end);
	dist = VectorDistance(start, end);

	le            = CG_AllocLocalEntity();
	le->leType    = LE_MOVING_TRACER;
	le->startTime = cg.time - (cg.frametime ? (rand() % cg.frametime) / 2 : 0);
	travelTime    = 1000.0f * dist / tracerSpeed;
	le->endTime   = le->startTime + (travelTime < 1.0f ? 1 : (int)travelTime);
	le->tracerColor = tracerColor;
	le->tracerLength = tracerLength;
	le->tracerWidth = tracerWidth;

	le->pos.trType = TR_LINEAR;
	le->pos.trTime = le->startTime;
	VectorCopy(start, le->pos.trBase);
	VectorScale(dir, tracerSpeed, le->pos.trDelta);
	return le;
}

int CG_WeaponTracerColor(int sourceEntityNum)
{
	int weapon;

	if (sourceEntityNum < 0 || sourceEntityNum >= cgs.maxclients)
	{
		return 0;
	}
	if (developer.integer >= 2 &&
	    (cg_debugTracers.integer == 1 || cg_debugTracers.integer == 2))
	{
		return cg_debugTracers.integer;
	}
	if (cg.snap && sourceEntityNum == cg.snap->ps.clientNum)
	{
		weapon = cg.predictedPlayerState.weapon;
	}
	else
	{
		weapon = cg_entities[sourceEntityNum].currentState.weapon;
	}
	if (weapon <= 0 || weapon >= TCE_MAX_WEAPONS)
	{
		return 0;
	}
	if (weaponDef[weapon].hasTracerRed)
	{
		return 1;
	}
	if (weaponDef[weapon].hasTracerGreen)
	{
		return 2;
	}
	return 0;
}

void CG_SpawnWeaponTracer(int sourceEntityNum, vec3_t suppliedStart, vec3_t end)
{
	localEntity_t *le;
	int tracerColor;
	vec3_t start;
	orientation_t orientation;
	float tracerSpeed, tracerLength, tracerWidth;
	qboolean firstPerson;

	tracerColor = CG_WeaponTracerColor(sourceEntityNum);
	if (!tracerColor)
	{
		return;
	}
	VectorCopy(suppliedStart, start);
	firstPerson = cg.snap && sourceEntityNum == cg.snap->ps.clientNum &&
	              !cg.renderingThirdPerson;
	if (firstPerson)
	{
		tracerSpeed = cg_tracerSpeed1P.value;
		tracerLength = cg_tracerLength1P.value;
		tracerWidth = cg_tracerWidth1P.value;
	}
	else
	{
		tracerSpeed = cg_tracerSpeed.value;
		tracerLength = cg_tracerLength.value;
		tracerWidth = cg_tracerWidth.value;
	}
	if (sourceEntityNum >= 0 && sourceEntityNum < cgs.maxclients)
	{
		if (firstPerson)
		{
			if (cg.tceViewMuzzleValid)
			{
				VectorCopy(cg.tceViewMuzzleOrigin, start);
			}
			else
			{
				(void)CG_CalcMuzzlePoint(sourceEntityNum, start);
			}
		}
		else if (CG_GetWeaponTag(sourceEntityNum, "tag_flash", &orientation))
		{
			VectorCopy(orientation.origin, start);
		}
	}
	le = CG_SpawnTracer(sourceEntityNum, start, end, tracerColor, tracerSpeed,
	                    tracerLength, tracerWidth);
	if (le)
	{
		le->tracerFirstPerson = firstPerson;
	}
}

/*
===============
CG_DrawTracer
===============
*/
void CG_DrawTracer(vec3_t start, vec3_t finish, int tracerColor, float tracerWidth)
{
	vec3_t     forward, right;
	polyVert_t verts[4];
	vec3_t     line;
	qhandle_t  tracerShader;
	static const byte tracerColors[3][4] =
	{
		{ 255, 255, 255, 255 },
		{ 255, 18, 8, 255 },
		{ 18, 255, 45, 255 }
	};
	const byte *color;
	int i, component;

	if (tracerColor < 0 || tracerColor > 2)
	{
		tracerColor = 0;
	}
	color = tracerColors[tracerColor];
	tracerShader = cgs.media.tracerShader;
	if (tracerColor == 1)
	{
		tracerShader = cgs.media.tracerRedShader;
	}
	else if (tracerColor == 2)
	{
		tracerShader = cgs.media.tracerGreenShader;
	}
	if (tracerWidth <= 0.0f)
	{
		tracerWidth = cg_tracerWidth.value;
	}

	VectorSubtract(finish, start, forward);

	line[0] = DotProduct(forward, cg.refdef_current->viewaxis[1]);
	line[1] = DotProduct(forward, cg.refdef_current->viewaxis[2]);

	VectorScale(cg.refdef_current->viewaxis[1], line[1], right);
	VectorMA(right, -line[0], cg.refdef_current->viewaxis[2], right);
	VectorNormalize(right);

	VectorMA(finish, tracerWidth, right, verts[0].xyz);
	verts[0].st[0] = 1;
	verts[0].st[1] = 1;
	VectorMA(finish, -tracerWidth, right, verts[1].xyz);
	verts[1].st[0] = 1;
	verts[1].st[1] = 0;
	VectorMA(start, -tracerWidth, right, verts[2].xyz);
	verts[2].st[0] = 0;
	verts[2].st[1] = 0;
	VectorMA(start, tracerWidth, right, verts[3].xyz);
	verts[3].st[0] = 0;
	verts[3].st[1] = 1;
	for (i = 0; i < 4; ++i)
	{
		for (component = 0; component < 4; ++component)
		{
			verts[i].modulate[component] = color[component];
		}
	}

	trap_R_AddPolyToScene(tracerShader, 4, verts);
}

/*
===============
CG_Tracer
===============
*/
void CG_Tracer(vec3_t source, vec3_t dest, int sparks)
{
#if defined(__linux__)
	vec3_t forward, start, finish, midpoint;
	float len;
	long double begin, end;
	int component;

	VectorSubtract(dest, source, forward);
	len = VectorNormalize(forward);
	if (!(len >= 100.0f) && !sparks)
	{
		return;
	}
	begin = ((long double)len - 60.0f) * (rand() & 0x7fff);
	begin = begin * (1.0f / 32767.0f) + 50.0f;
	end = begin + cg_tracerLength.value;
	if (end > (long double)len)
	{
		end = len;
	}
	for (component = 0; component < 3; ++component)
	{
		start[component] = (float)((long double)forward[component] * begin + source[component]);
		finish[component] = (float)((long double)forward[component] * end + source[component]);
	}
	CG_DrawTracer(start, finish, 0, 0.0f);
	for (component = 0; component < 3; ++component)
	{
		midpoint[component] = (float)(((long double)start[component] + finish[component]) * 0.5f);
	}
#else
	float  len, begin, end;
	vec3_t start, finish;
	vec3_t midpoint;
	vec3_t forward;

	// tracer
	VectorSubtract(dest, source, forward);
	len = VectorNormalize(forward);

	// start at least a little ways from the muzzle
	if (len < 100 && !sparks)
	{
		return;
	}
	/* TC Windows3007b5e0 multiplies length before its float RNG reciprocal. */
	begin = (float)(50.0 + ((double)len - 60.0) * (rand() & 0x7fff) * (double)(1.0f / 32767.0f));
	end   = begin + cg_tracerLength.value;
	if (end > len)
	{
		end = len;
	}
	VectorMA(source, begin, forward, start);
	VectorMA(source, end, forward, finish);

	CG_DrawTracer(start, finish, 0, 0.0f);

	midpoint[0] = (start[0] + finish[0]) * 0.5;
	midpoint[1] = (start[1] + finish[1]) * 0.5;
	midpoint[2] = (start[2] + finish[2]) * 0.5;
#endif
}


/*
======================
CG_CalcMuzzlePoint
======================
*/
/* Windows3007b6f0 uses TC weapon62 and remote standing height42.
 * Named entity types retain the SDK wire translation used by this build. */
qboolean CG_CalcMuzzlePoint(int entityNum, vec3_t muzzle)
{
	vec3_t    forward, right, up;
	centity_t *cent;
//	int			anim;

	if (entityNum == cg.snap->ps.clientNum)
	{
		// Arnout: see if we're attached to a gun
		if (cg.snap->ps.eFlags & EF_MG42_ACTIVE)
		{
			centity_t *mg42 = &cg_entities[cg.snap->ps.viewlocked_entNum];
			vec3_t    forward;

			AngleVectors(cg.snap->ps.viewangles, forward, NULL, NULL);
			VectorMA(mg42->currentState.pos.trBase, 40, forward, muzzle);       // wsa -36, made 40 to be in sync with the actual muzzleflash drawing
			muzzle[2] += cg.snap->ps.viewheight;
		}
		else if (cg.snap->ps.eFlags & EF_AAGUN_ACTIVE)
		{
			centity_t *aagun = &cg_entities[cg.snap->ps.viewlocked_entNum];
			vec3_t    forward, right, up;

			AngleVectors(cg.snap->ps.viewangles, forward, right, up);
			VectorCopy(aagun->lerpOrigin, muzzle);                      // Gordon: modelindex2 will already have been incremented on the server, so work out what it WAS then
			BG_AdjustAAGunMuzzleForBarrel(muzzle, forward, right, up, (aagun->currentState.modelindex2 + 3) % 4);
		}
		else if (cg.snap->ps.eFlags & EF_MOUNTEDTANK)
		{
			if (cg.renderingThirdPerson)
			{
				centity_t *tank = &cg_entities[cg_entities[cg.snap->ps.clientNum].tagParent];

				VectorCopy(tank->mountedMG42Flash.origin, muzzle);
				AngleVectors(cg.snap->ps.viewangles, forward, NULL, NULL);
				VectorMA(muzzle, 14, forward, muzzle);
			}
			else
			{
				//bani - fix firstperson tank muzzle origin if drawgun is off
				if (!cg_drawGun.integer)
				{
					VectorCopy(cg.snap->ps.origin, muzzle);
					AngleVectors(cg.snap->ps.viewangles, forward, right, up);
					VectorMA(muzzle, 48, forward, muzzle);
					muzzle[2] += cg.snap->ps.viewheight;
					VectorMA(muzzle, 8, right, muzzle);
				}
				else
				{
					VectorCopy(cg.tankflashorg, muzzle);
				}
			}
		}
		else
		{
			VectorCopy(cg.snap->ps.origin, muzzle);
			muzzle[2] += cg.snap->ps.viewheight;
			AngleVectors(cg.snap->ps.viewangles, forward, NULL, NULL);
			if (cg.snap->ps.weapon == 62)
			{
				VectorMA(muzzle, 36, forward, muzzle);
			}
			else
			{
				VectorMA(muzzle, 14, forward, muzzle);
			}
		}
		return qtrue;
	}

	cent = &cg_entities[entityNum];
//----(SA)	removed check.  is this still necessary?  (this way works for ai's firing mg42)  should I check for mg42?
//	if ( !cent->currentValid ) {
//		return qfalse;
//	}
//----(SA)	end

	if (cent->currentState.eFlags & EF_MG42_ACTIVE)
	{
//		centity_t	*mg42;
//		int			num;
		vec3_t forward;

		// ydnar: this is silly--the entity is a mg42 barrel, so just use itself
		#if 0

		// find the mg42 we're attached to
		for ( num = 0 ; num < cg.snap->numEntities ; num++ )
		{
			mg42 = &cg_entities[cg.snap->entities[num].number];
			if (mg42->currentState.eType == ET_MG42_BARREL)
			{
				if (mg42->currentState.number == cent->currentState.number)
				{
					// found it

					VectorCopy(mg42->currentState.pos.trBase, muzzle);
					AngleVectors(cent->lerpAngles, forward, NULL, NULL);
					//VectorMA( muzzle, -36, forward, muzzle );
					VectorMA(muzzle, 40, forward, muzzle);
					muzzle[2] += 42.0f;

					break;
				}
			}
		}

		#else

		if (cent->currentState.eType == ET_MG42_BARREL)
		{
			VectorCopy(cent->currentState.pos.trBase, muzzle);
			AngleVectors(cent->lerpAngles, forward, NULL, NULL);
			VectorMA(muzzle, 40, forward, muzzle);
			muzzle[2] += 42.0f;
		}

		#endif

	}
	else if (cent->currentState.eFlags & EF_MOUNTEDTANK)
	{
		centity_t *tank = &cg_entities[cent->tagParent];

		VectorCopy(tank->mountedMG42Flash.origin, muzzle);
	}
	else if (cent->currentState.eFlags & EF_AAGUN_ACTIVE)
	{
		centity_t *aagun;
		int       num;

		// find the mg42 we're attached to
		for ( num = 0; num < cg.snap->numEntities; num++ )
		{
			aagun = &cg_entities[cg.snap->entities[num].number];
			if (aagun->currentState.eType == ET_AAGUN && aagun->currentState.otherEntityNum == cent->currentState.number)
			{
				// found it
				vec3_t forward, right, up;

				AngleVectors(cg.snap->ps.viewangles, forward, right, up);
				VectorCopy(aagun->lerpOrigin, muzzle);                      // Gordon: modelindex2 will already have been incremented on the server, so work out what it WAS then
				BG_AdjustAAGunMuzzleForBarrel(muzzle, forward, right, up, (aagun->currentState.modelindex2 + 3) % 4);
			}
		}
	}
	else
	{
		VectorCopy(cent->currentState.pos.trBase, muzzle);

		AngleVectors(cent->currentState.apos.trBase, forward, right, up);
		if (cent->currentState.eFlags & EF_PRONE)
		{
			muzzle[2] += PRONE_VIEWHEIGHT;
			if (cent->currentState.weapon == 62)
			{
				VectorMA(muzzle, 36, forward, muzzle);
			}
			else
			{
				VectorMA(muzzle, 14, forward, muzzle);
			}
		}
		else
		{
			muzzle[2] += 42.0f;
			VectorMA(muzzle, 14, forward, muzzle);
		}
	}

	return qtrue;

}

void SnapVectorTowards(vec3_t v, vec3_t to)
{
	int i;

	for ( i = 0 ; i < 3 ; i++ )
	{
		if (to[i] <= v[i])
		{
//			v[i] = (int)v[i];
			v[i] = floor(v[i]);
		}
		else
		{
//			v[i] = (int)v[i] + 1;
			v[i] = ceil(v[i]);
		}
	}
}

/*
======================
CG_Bullet

Renders bullet effects.
======================
*/
void CG_Bullet(vec3_t end, int sourceEntityNum, vec3_t normal, qboolean flesh, int fleshEntityNum, int otherEntNum2, float waterfraction, int seed)
{
	trace_t    trace, trace2;
	int        sourceContentType, destContentType;
	vec3_t     dir;
	vec3_t     start, trend;  // JPW
	vec4_t     projection;
	static int lastBloodSpat;
	centity_t  *cent;

	cent = &cg_entities[fleshEntityNum];

	// JPW NERVE -- don't ever shoot if we're binoced in
	if (cg_entities[sourceEntityNum].currentState.eFlags & EF_ZOOMING)
	{
		return;
	}

	// Arnout: snap tracers for MG42 to viewangle of client when antilag is enabled
	if (cgs.antilag && otherEntNum2 == cg.snap->ps.clientNum && cg_entities[otherEntNum2].currentState.eFlags & EF_MG42_ACTIVE)
	{
		vec3_t  muzzle, forward, right, up;
		float   r, u;
		trace_t tr;

		AngleVectors(cg.predictedPlayerState.viewangles, forward, right, up);
		VectorCopy(cg_entities[cg.snap->ps.viewlocked_entNum].currentState.pos.trBase, muzzle);
		if (cg_entities[cg.snap->ps.viewlocked_entNum].currentState.onFireStart)
		{
			VectorMA(muzzle, 16, up, muzzle);
		}

		r = Q_crandom(&seed) * MG42_SPREAD_MP;
		u = Q_crandom(&seed) * MG42_SPREAD_MP;

		VectorMA(muzzle, 8192, forward, end);
		VectorMA(end, r, right, end);
		VectorMA(end, u, up, end);

		CG_Trace(&tr, muzzle, NULL, NULL, end, otherEntNum2, MASK_SHOT);

		SnapVectorTowards(tr.endpos, muzzle);
		VectorCopy(tr.endpos, end);
	}

	// if the shooter is currently valid, calc a source point and possibly
	// do trail effects
	if (sourceEntityNum >= 0 && cg_tracerChance.value > 0)
	{
		if (CG_CalcMuzzlePoint(sourceEntityNum, start))
		{
			sourceContentType = CG_PointContents(start, 0);
			destContentType   = CG_PointContents(end, 0);

			// do a complete bubble trail if necessary
			if ((sourceContentType == destContentType) && (sourceContentType & CONTENTS_WATER))
			{
				CG_BubbleTrail(start, end, .5, 8);
			}
			else if ((sourceContentType & CONTENTS_WATER))         // bubble trail from water into air
			{
				trap_CM_BoxTrace(&trace, end, start, NULL, NULL, 0, CONTENTS_WATER);
				CG_BubbleTrail(start, trace.endpos, .5, 8);
			}
			else if ((destContentType & CONTENTS_WATER))         // bubble trail from air into water
			// only add bubbles if effect is close to viewer
			{
				if (Distance(cg.snap->ps.origin, end) < 1024)
				{
					trap_CM_BoxTrace(&trace, start, end, NULL, NULL, 0, CONTENTS_WATER);
					CG_BubbleTrail(end, trace.endpos, .5, 8);
				}
			}

		}
	}
	if (sourceEntityNum >= 0 && sourceEntityNum < cgs.maxclients &&
	    CG_CalcMuzzlePoint(sourceEntityNum, start))
	{
		CG_SpawnWeaponTracer(sourceEntityNum, start, end);
	}

	// impact splash and mark
	if (flesh)
	{
		vec3_t        origin;
		localEntity_t *le; // JPW NERVE
		float         rnd, tmpf; // JPW NERVE
		vec3_t        smokedir, tmpv, tmpv2; // JPW NERVE
		int           i, headshot; // JPW NERVE

		if (fleshEntityNum < MAX_CLIENTS)
		{
			{
				vec3_t color;
				TCE_CG_LightForParticleSimple(TCE_CG_MapLightGrid(), end, color);
				CG_Bleed(end, fleshEntityNum, color);
			}
		}

		// JPW NERVE smoke puffs (sometimes with some blood)
		VectorSubtract(end, start, smokedir); // get a nice "through the body" vector
		VectorNormalize(smokedir);
		// all this to come up with a decent center-body displacement of bullet impact point
		VectorSubtract(cent->currentState.pos.trBase, end, tmpv);
		tmpv[2] = 0;
		tmpf    = VectorLength(tmpv);
		VectorScale(smokedir, tmpf, tmpv);
		VectorAdd(end, tmpv, origin);
		// whee, got a bullet impact point projected to center body
		CG_GetOriginForTag(cent, &cent->pe.headRefEnt, "tag_mouth", 0, tmpv, NULL);
		tmpv[2] += 5;
		VectorSubtract(tmpv, origin, tmpv2);
		headshot = (VectorLength(tmpv2) < 10);

		if (headshot && cg_blood.integer)
		{
			for (i = 0; i < 5; i++)
			{
				rnd = random();
				VectorScale(smokedir, 25.0 + random() * 25, tmpv);
				tmpv[0] += crandom() * 25.0f;
				tmpv[1] += crandom() * 25.0f;
				tmpv[2] += crandom() * 25.0f;
				CG_GetWindVector(tmpv2);
				VectorScale(tmpv2, 35, tmpv2); // was 75, before that 55
				tmpv2[2] = 0;
				VectorAdd(tmpv, tmpv2, tmpv);
				le = CG_SmokePuff(origin, tmpv, 5 + rnd * 10, 1, rnd * 0.8, rnd * 0.8, 0.5, 500 + (rand() % 800), cg.time, 0, 0, cgs.media.fleshSmokePuffShader);
			}
		}
		else
		{
			// puff out the front (more dust no blood)
			for (i = 0; i < 10; i++)
			{
				rnd = random();
				VectorScale(smokedir, -35.0 + random() * 25, tmpv);
				tmpv[0] += crandom() * 25.0f;
				tmpv[1] += crandom() * 25.0f;
				tmpv[2] += crandom() * 25.0f;
				CG_GetWindVector(tmpv2);
				VectorScale(tmpv2, 35, tmpv2); // was 75, before that 55
				tmpv2[2] = 0;
				VectorAdd(tmpv, tmpv2, tmpv);
				le = CG_SmokePuff(origin, tmpv, 5 + rnd * 10, rnd * 0.3f + 0.5f, rnd * 0.3f + 0.5f, rnd * 0.3f + 0.5f, 0.125f, 500 + (rand() % 300), cg.time, 0, 0, cgs.media.smokePuffShader);
			}
		}
// jpw

		// play the bullet hit flesh sound
		// HACK, if this is not us getting hit, make it quieter // JPW NERVE pulled hack, we like loud impact sounds for MP
		if (fleshEntityNum == cg.snap->ps.clientNum)
		{
			//CG_SoundPlayIndexedScript( cgs.media.bulletHitFleshScript, NULL, fleshEntityNum );
			trap_S_StartSound(NULL, fleshEntityNum, CHAN_BODY, cgs.media.sfx_bullet_stonehit[rand() % (sizeof(cgs.media.sfx_bullet_stonehit) / sizeof(cgs.media.sfx_bullet_stonehit[0]))]);
		}
		else
		{
			//CG_SoundPlayIndexedScript( cgs.media.bulletHitFleshScript, cg_entities[fleshEntityNum].currentState.origin, ENTITYNUM_WORLD ); // JPW NERVE changed from ,origin, to this
			trap_S_StartSound(cg_entities[fleshEntityNum].currentState.origin, ENTITYNUM_WORLD, CHAN_BODY, cgs.media.sfx_bullet_stonehit[rand() % (sizeof(cgs.media.sfx_bullet_stonehit) / sizeof(cgs.media.sfx_bullet_stonehit[0]))]);
		}

		// if we haven't dropped a blood spat in a while, check if this is a good scenario
		if (cg_blood.integer && (lastBloodSpat > cg.time || lastBloodSpat < cg.time - 500))
		{
			vec4_t color;


			if (CG_CalcMuzzlePoint(sourceEntityNum, start))
			{
				VectorSubtract(end, start, dir);
				VectorNormalize(dir);
				VectorMA(end, 128, dir, trend);
				trap_CM_BoxTrace(&trace, end, trend, NULL, NULL, 0, MASK_SHOT & ~CONTENTS_BODY);

				if (trace.fraction < 1)
				{
					//%	CG_ImpactMark( cgs.media.bloodDotShaders[rand()%5], trace.endpos, trace.plane.normal, random()*360,
					//%		1,1,1,1, qtrue, 15+random()*20, qfalse, cg_bloodTime.integer * 1000 );
					#if 0
					VectorSubtract(vec3_origin, dir, projection);
					projection[3] = 64;
					VectorMA(trace.endpos, -8.0f, projection, markOrigin);
					CG_ImpactMark(cgs.media.bloodDotShaders[rand() % 5], markOrigin, projection, 15.0f + random() * 20.0f, 360.0f * random(),
					              1.0f, 1.0f, 1.0f, 1.0f, cg_bloodTime.integer * 1000);
					#else
					VectorSet(projection, 0, 0, -1);
					projection[3] = 15.0f + random() * 20.0f;
					Vector4Set(color, 1.0f, 1.0f, 1.0f, 1.0f);
					trap_R_ProjectDecal(cgs.media.bloodDotShaders[rand() % 5], 1, (vec3_t *) origin, projection, color,
					                    cg_bloodTime.integer * 1000, (cg_bloodTime.integer * 1000) >> 4);
					#endif
					lastBloodSpat = cg.time;
				}
				else if (lastBloodSpat < cg.time - 1000)
				{
					// drop one on the ground?
					VectorCopy(end, trend);
					trend[2] -= 64;
					trap_CM_BoxTrace(&trace, end, trend, NULL, NULL, 0, MASK_SHOT & ~CONTENTS_BODY);

					if (trace.fraction < 1)
					{
						//%	CG_ImpactMark( cgs.media.bloodDotShaders[rand()%5], trace.endpos, trace.plane.normal, random()*360,
						//%		1,1,1,1, qtrue, 15+random()*10, qfalse, cg_bloodTime.integer * 1000 );
						#if 0
						VectorSubtract(vec3_origin, dir, projection);
						projection[3] = 64;
						VectorMA(trace.endpos, -8.0f, projection, markOrigin);
						CG_ImpactMark(cgs.media.bloodDotShaders[rand() % 5], markOrigin, projection, 15.0f + random() * 10.0f, 360.0f * random(),
						              1.0f, 1.0f, 1.0f, 1.0f, cg_bloodTime.integer * 1000);
						#else
						VectorSet(projection, 0, 0, -1);
						projection[3] = 15.0f + random() * 20.0f;
						Vector4Set(color, 1.0f, 1.0f, 1.0f, 1.0f);
						trap_R_ProjectDecal(cgs.media.bloodDotShaders[rand() % 5], 1, (vec3_t *) origin, projection, color,
						                    cg_bloodTime.integer * 1000, (cg_bloodTime.integer * 1000) >> 4);
						#endif
						lastBloodSpat = cg.time;
					}
				}
			}
		}

	}
	else        // (not flesh)
	// Gordon: all bullet weapons have the same fx, and this stops pvs issues causing grenade explosions
	{
		int fromweap = WP_MP40; // cg_entities[sourceEntityNum].currentState.weapon;

		if (!fromweap ||
		    cg_entities[sourceEntityNum].currentState.eFlags & EF_MG42_ACTIVE ||
		    cg_entities[sourceEntityNum].currentState.eFlags & EF_MOUNTEDTANK)  // mounted
		{
			fromweap = WP_MP40;
		}

		if (CG_CalcMuzzlePoint(sourceEntityNum, start) || cg.snap->ps.persistant[PERS_HWEAPON_USE])
		{
			if (waterfraction)
			{
				vec3_t dist;
				vec3_t end2;
				vec3_t dir = { 0, 0, 1 };

				VectorSubtract(end, start, dist);
				VectorMA(start, waterfraction, dist, end2);

				trap_S_StartSound(end, -1, CHAN_AUTO, cgs.media.sfx_bullet_waterhit[rand() % 5]);

				CG_MissileHitWall(fromweap, 2, end2, dir, 0);
				//CG_MissileHitWall( fromweap, 1, end, normal, trace.surfaceFlags);
				CG_MissileHitWall(fromweap, 1, end, trace.plane.normal, 0);
			}
			else
			{

				// Gordon: um.... WTF? this doenst even make sense...
				/*			vec3_t	start2;
				        VectorSubtract( end, start, dir );
				            VectorNormalize( dir );*/
				/*			VectorMA( end, -4, dir, start2 );	// back off a little so it doesn't start in solid
				            VectorMA( end, 64, dir, dir );*/

				// Arnout: but this does!
				VectorSubtract(end, start, dir);
				VectorNormalizeFast(dir);
				VectorMA(end, 4, dir, end);

				//CG_RailTrail2( NULL, start, end );

				CG_Trace(&trace, start, NULL, NULL, end, 0, MASK_SHOT);
				// JPW NERVE -- water check
				CG_Trace(&trace2, start, NULL, NULL, end, 0, MASK_WATER | MASK_SHOT);
				if (trace.fraction != trace2.fraction)
				{
					//trap_CM_BoxTrace( &trace2, start, end, NULL, NULL, -1, MASK_WATER );

					trap_S_StartSound(end, -1, CHAN_AUTO, cgs.media.sfx_bullet_waterhit[rand() % 5]);

					CG_Trace(&trace2, start, NULL, NULL, end, -1, MASK_WATER);
					CG_MissileHitWall(fromweap, 2, trace2.endpos, trace2.plane.normal, trace2.surfaceFlags);
					return;
				}

				//CG_MissileHitWall( fromweap, 1, end, normal, trace.surfaceFlags);	// smoke puff	//	(SA) modified to send missilehitwall surface parameters


				//%	CG_MissileHitWall( fromweap, 1, trace.endpos, trace.plane.normal, trace.surfaceFlags);	// smoke puff	//	(SA) modified to send missilehitwall surface parameters

				// ydnar: better bullet marks
				VectorSubtract(vec3_origin, dir, dir);
				CG_MissileHitWall(fromweap, 1, trace.endpos, dir, trace.surfaceFlags);

				//CG_RailTrail2( NULL, start, trace.endpos );
			}
		}
	}
}
