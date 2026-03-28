// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/UCNUnitDefinition.h"

FPrimaryAssetId UCNUnitDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId("CNUnit", UnitID);
}