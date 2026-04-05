// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/UCNUnitDefinition.h"

const FPrimaryAssetType UCNUnitDefinition::CNUnitAssetType = TEXT("CNUnit");

FPrimaryAssetId UCNUnitDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(CNUnitAssetType, UnitID);
}