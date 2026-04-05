// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/UCNCombatSettings.h"

const UCNCombatSettings* UCNCombatSettings::Get()
{
	return GetDefault<UCNCombatSettings>();
}