#ifndef TCE_WEAPON_MEDIA_H
#define TCE_WEAPON_MEDIA_H
#include <stddef.h>
#include "../game/tce_bg.h"
/* Windows TC:E media ABI. Unknown regions remain explicit until recovered. */
typedef struct
{
	char tagName[64];
	int model, skin[3];
	int portalScope, noPortalScope, tacView, noTacView, modFlags;
} tce_partModel_t;
typedef struct { int model, skin[3]; } tce_weaponModel_t;
#ifdef CGAMEDLL
/* Identical, checked cgame animation ABI; no incompatible pointer casts. */
typedef animation_t tce_weaponAnimation_t;
#else
typedef struct
{
	int mdxFile;
	char name[64];
	int firstFrame, numFrames, loopFrames, frameLerp, initialLerp, moveSpeed;
	int animBlend, duration, nameHash, flags, movetype;
} tce_weaponAnimation_t;
#endif
typedef struct
{
	int registered;
	tce_weaponAnimation_t animations[13];
	int handsModel, standModel, droppedAnglesHack;
	tce_weaponModel_t weaponModel[3];
	tce_partModel_t partModels[3][7];
	int flashModel[3], modModels[6];
	vec3_t flashDlightColor;
	int flashSound[4], flashEchoSound[4], lastShotSound[4];
	int weaponIcon, weaponSelectedIcon, unknown_e8c;
	int missileModel, missileAlliedSkin, missileAxisSkin, missileSound;
	int missileTrail; /* semantic callback ID; original stores a code pointer */
	float missileDlight;
	vec3_t missileDlightColor;
	int missileRenderfx;
	vec3_t gunViewOffset, gunViewAimOffset, gunViewAngles;
	float foreShorten;
	int tagsInMain, portalScopeWidth, flashReverbVolume;
	char deployMenuShortName[64], deployMenuDescription[64], deployMenuType[64];
	int ejectBrass; /* semantic callback ID; original stores a code pointer */
	int readySound, firingSound, overheatSound, reloadSound, reloadFastSound;
	int spinupSound, spindownSound, switchSound;
	qhandle_t collisionModel;
	float foreshortenCollisionMax;
	vec3_t standRotationCollisionOffset;
	qboolean hasStandRotationCollisionOffset;
	vec3_t standRotationCollisionOffsetAngle;
	qboolean hasStandRotationCollisionOffsetAngle;
	vec3_t crouchRotationCollisionOffset;
	qboolean hasCrouchRotationCollisionOffset;
	vec3_t crouchRotationCollisionOffsetAngle;
	qboolean hasCrouchRotationCollisionOffsetAngle;
	vec3_t proneRotationCollisionOffset;
	qboolean hasProneRotationCollisionOffset;
	vec3_t proneRotationCollisionOffsetAngle;
	qboolean hasProneRotationCollisionOffsetAngle;
	vec3_t standCollisionReloadOffset;
	qboolean hasStandCollisionReloadOffset;
	vec3_t crouchCollisionReloadOffset;
	qboolean hasCrouchCollisionReloadOffset;
	vec3_t proneCollisionReloadOffset;
	qboolean hasProneCollisionReloadOffset;
	vec3_t standCollisionReloadOffsetAngle;
	qboolean hasStandCollisionReloadOffsetAngle;
	vec3_t crouchCollisionReloadOffsetAngle;
	qboolean hasCrouchCollisionReloadOffsetAngle;
	vec3_t proneCollisionReloadOffsetAngle;
	qboolean hasProneCollisionReloadOffsetAngle;
	float standCollisionScale;
	float crouchCollisionScale;
	float proneCollisionScale;
	int triggerPressSound[4];
	int triggerDepressSound[4];
	int equipSound[4];
	int unEquipSound[4];
	int dropSound[4];
	int weaponSwitchSound[4];
	char deployMenuName[64];
} tce_weaponInfo_t;
typedef char tce_animation_size_check[sizeof(tce_weaponAnimation_t) == 0x70 ? 1 : -1];
typedef char tce_firstframe_offset_check[(offsetof(tce_weaponInfo_t, animations) + offsetof(tce_weaponAnimation_t, firstFrame)) == 0x48 ? 1 : -1];
typedef char tce_media_size_check[sizeof(tce_weaponInfo_t) == 0x1144 ? 1 : -1];
typedef char tce_deploy_name_offset_check[offsetof(tce_weaponInfo_t, deployMenuShortName) == 0xeec ? 1 : -1];
typedef char tce_part_size_check[sizeof(tce_partModel_t) == 100 ? 1 : -1];
typedef char tce_parts_offset_check[offsetof(tce_weaponInfo_t, partModels) == 0x5f0 ? 1 : -1];
typedef char tce_mod_offset_check[offsetof(tce_weaponInfo_t, modModels) == 0xe30 ? 1 : -1];
typedef struct
{
	vec3_t rotationCollisionOffset;
	qboolean hasRotationCollisionOffset;
	vec3_t rotationCollisionOffsetAngle;
	qboolean hasRotationCollisionOffsetAngle;
	float collisionScale;
	qboolean hasCollisionScale;
} tce_weaponCollisionPose_t;
enum { TCE_TRAIL_NONE, TCE_TRAIL_GRENADE, TCE_TRAIL_ROCKET, TCE_TRAIL_PYROSMOKE, TCE_TRAIL_DYNAMITE };
enum { TCE_BRASS_NONE, TCE_BRASS_MACHINEGUN, TCE_BRASS_PANZERFAUST };
extern tce_weaponInfo_t tce_cg_weapons[64];
extern tce_weaponInfo_t tce_cg_altWeapons[64];
extern tce_weaponCollisionPose_t tce_cg_standDuckCollisionPose[64];
extern tce_weaponCollisionPose_t tce_cg_crouchDuckCollisionPose[64];
extern tce_weaponCollisionPose_t tce_cg_altStandDuckCollisionPose[64];
extern tce_weaponCollisionPose_t tce_cg_altCrouchDuckCollisionPose[64];
extern int tce_customWeaponIcons[64];
extern qhandle_t tce_cg_customReticleShader[TCE_MAX_WEAPONS];
extern qhandle_t tce_cg_altCustomReticleShader[TCE_MAX_WEAPONS];
extern vec3_t tce_cg_gunViewOffsetDuck[64];
extern qboolean tce_cg_hasGunViewOffsetDuck[64];
extern vec3_t tce_cg_altGunViewOffsetDuck[64];
extern qboolean tce_cg_hasAltGunViewOffsetDuck[64];
void TCE_CG_GetGunViewOffsetDuck(int weapon, const vec3_t fallback, vec3_t offset);
int TCE_CG_PickWeaponSound(const int sounds[4]);
void TCE_CG_Missile(centity_t *cent);
void TCE_CG_RegisterWeapon(int weaponNum, int force);
void TCE_CG_ProjectWeaponMedia(weaponInfo_t *weapon, const tce_weaponInfo_t *media);
const char *CG_TCEWeaponShortName(int weapon);
void CG_TCEPredictedWeaponForm(entityState_t *state);
int TCE_CG_RW_ParseClient(int handle, tce_weaponInfo_t *info);
int TCE_CG_RegisterWeaponFromWeaponFile(const char *filename, tce_weaponInfo_t *info);
int TCE_CG_ParseWeaponConfig(const char *filename, tce_weaponInfo_t *info);
int TCE_CG_RW_ParseError(int handle, const char *format, ...);
int TCE_CG_RW_ParseWeaponLinkPart(int handle, tce_weaponInfo_t *info, int view);
int TCE_CG_RW_ParseWeaponLink(int handle, tce_weaponInfo_t *info, int view);
int TCE_CG_RW_ParseViewType(int handle, tce_weaponInfo_t *info, int view);
int TCE_CG_RW_ParseModModel(int handle, tce_weaponInfo_t *info);
#endif
