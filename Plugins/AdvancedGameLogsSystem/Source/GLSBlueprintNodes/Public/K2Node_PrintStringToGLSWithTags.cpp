// Copyright (c) 2024 Fergius Engineering.

#include "K2Node_PrintStringToGLSWithTags.h"

#include "GLSSubsystem.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"

#define LOCTEXT_NAMESPACE "K2Node_PrintStringToGLSWithTags"

UK2Node_PrintStringToGLSWithTags::UK2Node_PrintStringToGLSWithTags()
{
    FunctionReference.SetExternalMember(GET_FUNCTION_NAME_CHECKED(UGLSSubsystem, PrintStringToGLSWithTags), UGLSSubsystem::StaticClass());
}

void UK2Node_PrintStringToGLSWithTags::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
    UClass* ActionKey = GetClass();
    if (ActionRegistrar.IsOpenForRegistration(ActionKey))
    {
        UBlueprintNodeSpawner* Spawner = UBlueprintNodeSpawner::Create(GetClass());
        ActionRegistrar.AddBlueprintAction(ActionKey, Spawner);
    }
}

FText UK2Node_PrintStringToGLSWithTags::GetMenuCategory() const
{
    return LOCTEXT("GLSCategory", "GLS");
}

FText UK2Node_PrintStringToGLSWithTags::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
    return LOCTEXT("PrintStringToGLSWithTagsTitle", "Print String to GLS (With Tags)");
}

#undef LOCTEXT_NAMESPACE