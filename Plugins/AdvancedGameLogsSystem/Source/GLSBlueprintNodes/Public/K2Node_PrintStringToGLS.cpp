// Copyright (c) 2024 Fergius Engineering.

#include "K2Node_PrintStringToGLS.h"

#include "GLSSubsystem.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"

#define LOCTEXT_NAMESPACE "K2Node_PrintStringToGLS"

UK2Node_PrintStringToGLS::UK2Node_PrintStringToGLS()
{
    FunctionReference.SetExternalMember(
        GET_FUNCTION_NAME_CHECKED(UGLSSubsystem, PrintStringToGLS),
        UGLSSubsystem::StaticClass());
}

void UK2Node_PrintStringToGLS::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
    UClass* ActionKey = GetClass();
    if (ActionRegistrar.IsOpenForRegistration(ActionKey))
    {
        UBlueprintNodeSpawner* Spawner = UBlueprintNodeSpawner::Create(GetClass());
        ActionRegistrar.AddBlueprintAction(ActionKey, Spawner);
    }
}

FText UK2Node_PrintStringToGLS::GetMenuCategory() const
{
    return LOCTEXT("GLSCategory", "GLS");
}

FText UK2Node_PrintStringToGLS::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
    return LOCTEXT("PrintStringToGLSTitle", "Print String to GLS");
}

#undef LOCTEXT_NAMESPACE