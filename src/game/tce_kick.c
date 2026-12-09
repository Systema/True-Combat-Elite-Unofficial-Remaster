#include "tce_kick.h"
#include "bg_public.h"
#include "tce_weapon_ids.h"

int TCE_KickDoorHintDirection(const vec3_t hinge, const vec3_t center, const vec3_t rotate,
                              float angle, const vec3_t playerPos)
{
	vec3_t hingeToCenter, tangent, toDoor, toHinge;
	float  sign = angle < 0 ? -1.0f : 1.0f;
	float  side;

	VectorSubtract(center, hinge, hingeToCenter);
	CrossProduct(rotate, hingeToCenter, tangent);
	VectorScale(tangent, sign, tangent);

	VectorSubtract(playerPos, center, toDoor);
	if (DotProduct(toDoor, tangent) > 0)
	{
		/* pull side */
		VectorSubtract(center, playerPos, toDoor);
		VectorSubtract(hinge, center, toHinge);
		side = toDoor[0] * toHinge[1] - toDoor[1] * toHinge[0];
		return side > 0 ? 3 : 4;
	}
	VectorSubtract(center, playerPos, toDoor);
	VectorSubtract(hinge, center, toHinge);
	side = toDoor[0] * toHinge[1] - toDoor[1] * toHinge[0];
	return side > 0 ? 1 : 2;
}

qboolean TCE_KickIsObjectiveBomb(int entityType, int weapon)
{
	return (qboolean)(entityType == ET_BOMB || weapon == WP_DYNAMITE || weapon == TCE_WP_DC1);
}

int TCE_KickStanceGate(int stance, qboolean standClear)
{
	if (stance == STANCE_STAND)
	{
		return TCE_KICK_GATE_START;
	}
	if (stance == STANCE_DUCK_STAND && standClear)
	{
		return TCE_KICK_GATE_STAND_FIRST;
	}
	return TCE_KICK_GATE_IGNORE;
}
