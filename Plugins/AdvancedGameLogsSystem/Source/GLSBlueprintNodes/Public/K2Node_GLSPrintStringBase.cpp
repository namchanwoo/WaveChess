// Copyright (c) 2024 Fergius Engineering.

#include "K2Node_GLSPrintStringBase.h"

#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"

#include "GLSSubsystem.h"      // for EGLSLogType enum

UK2Node_GLSPrintStringBase::UK2Node_GLSPrintStringBase()
{
}

void UK2Node_GLSPrintStringBase::AllocateDefaultPins()
{
    Super::AllocateDefaultPins();

    if (bUseAutoColor && !bUserSetColor)
    {
        UpdateColorFromVerbosity();
    }
}

void UK2Node_GLSPrintStringBase::PinDefaultValueChanged(UEdGraphPin* Pin)
{
    Super::PinDefaultValueChanged(Pin);

    if (!Pin)
    {
        return;
    }

    const FName VerbosityPinName = GetVerbosityPinName();
    const FName ColorPinName = GetColorPinName();

    if (Pin->PinName == VerbosityPinName)
    {
        if (bUseAutoColor && !bUserSetColor)
        {
            UpdateColorFromVerbosity();
        }
    }
    else if (Pin->PinName == ColorPinName)
    {
        // User changed the color manually, stop auto updates
        bUserSetColor = true;
    }
}

void UK2Node_GLSPrintStringBase::UpdateColorFromVerbosity()
{
    const FName VerbosityPinName = GetVerbosityPinName();
    const FName ColorPinName = GetColorPinName();

    UEdGraphPin* VerbosityPin = FindPin(VerbosityPinName);
    UEdGraphPin* ColorPin = FindPin(ColorPinName);

    if (!VerbosityPin || !ColorPin)
    {
        return;
    }

    // Do not override color when it is driven by a link
    if (ColorPin->LinkedTo.Num() > 0)
    {
        return;
    }

    UEnum* EnumObj = StaticEnum<EGLSLogType>();
    if (!EnumObj)
    {
        return;
    }

    // DefaultValue stores enum name (for example "Error")
    const int64 EnumValue = EnumObj->GetValueByNameString(VerbosityPin->DefaultValue);
    if (EnumValue == INDEX_NONE)
    {
        return;
    }

    const EGLSLogType Verbosity = static_cast<EGLSLogType>(EnumValue);

    FLinearColor FinalColor; // default cyan

    switch (Verbosity)
    {
    case EGLSLogType::Error:
        FinalColor = FLinearColor(0.863157f, 0.035601f, 0.035601f);
        break;

    case EGLSLogType::Warning:
        FinalColor = FLinearColor(0.865271f, 0.440612f, 0.f);
        break;
    default:
        FinalColor = FLinearColor(0.f, 0.66f, 1.f);
    }

    const FString NewDefault = FinalColor.ToString();

    if (ColorPin->DefaultValue != NewDefault)
    {
        ColorPin->DefaultValue = NewDefault;

        if (UBlueprint* BP = GetBlueprint())
        {
            FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
        }

        if (UEdGraph* Graph = GetGraph())
        {
            Graph->NotifyGraphChanged();
        }
    }
}