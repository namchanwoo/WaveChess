// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "CoreMinimal.h"
#include "K2Node_GLSPrintStringBase.h"
#include "K2Node_PrintStringToGLS.generated.h"

/**
 * GLS PrintString node (no tags).
 */
UCLASS()
class GLSBLUEPRINTNODES_API UK2Node_PrintStringToGLS : public UK2Node_GLSPrintStringBase
{
    GENERATED_BODY()

public:
    UK2Node_PrintStringToGLS();

    virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;
    virtual FText GetMenuCategory() const override;
    virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
};