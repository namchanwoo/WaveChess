// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "CoreMinimal.h"
#include "K2Node_GLSPrintStringBase.h"
#include "K2Node_PrintStringToGLSWithTags.generated.h"

/**
 * GLS PrintString node with Tags array.
 */
UCLASS()
class GLSBLUEPRINTNODES_API UK2Node_PrintStringToGLSWithTags : public UK2Node_GLSPrintStringBase
{
    GENERATED_BODY()

public:
    UK2Node_PrintStringToGLSWithTags();

    virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;
    virtual FText GetMenuCategory() const override;
    virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
};