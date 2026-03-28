// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "CoreMinimal.h"
#include "K2Node_CallFunction.h"
#include "K2Node_GLSPrintStringBase.generated.h"

/**
 * Base K2 node for GLS PrintString calls with auto color logic.
 */
UCLASS(Abstract)
class GLSBLUEPRINTNODES_API UK2Node_GLSPrintStringBase : public UK2Node_CallFunction
{
    GENERATED_BODY()

public:
    UK2Node_GLSPrintStringBase();

protected:
    // UK2Node interface
    virtual void AllocateDefaultPins() override;
    virtual void PinDefaultValueChanged(UEdGraphPin* Pin) override;

    // Helpers
    virtual FName GetVerbosityPinName() const { return TEXT("Verbosity"); }
    virtual FName GetColorPinName() const { return TEXT("TextColor"); }

    void UpdateColorFromVerbosity();

protected:
    // If true, node updates TextColor automatically when Verbosity changes
    UPROPERTY()
    bool bUseAutoColor = true;

    // If true, user changed TextColor manually and we should not update it anymore
    UPROPERTY()
    bool bUserSetColor = false;
};