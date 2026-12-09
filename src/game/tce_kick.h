#pragma once

#include "q_shared.h"

/* 1 PushLeft, 2 PushRight, 3 PullLeft, 4 PullRight. `angle` carries the REVERSE sign. */
int TCE_KickDoorHintDirection(const vec3_t hinge, const vec3_t center, const vec3_t rotate,
                              float angle, const vec3_t playerPos);

/* Objective explosives (ET_BOMB, dynamite, C4) must never be moved by a kick. */
qboolean TCE_KickIsObjectiveBomb(int entityType, int weapon);

enum
{
	TCE_KICK_GATE_IGNORE = 0,
	TCE_KICK_GATE_START,
	TCE_KICK_GATE_STAND_FIRST
};

/* Kicks only start from a full stand; a ducked stand stands up first when clear. */
int TCE_KickStanceGate(int stance, qboolean standClear);
