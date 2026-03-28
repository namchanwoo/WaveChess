// Copyright (c) 2024 Fergius Engineering.

#include "GLSObjectNamesWidgetBase.h"

#include "GLSCustomCategoryModel.h"
#include "GLSSettings.h"
#include "GLSSubsystem.h"
#include "GLSWidgetBase.h"

 UGLSObjectNamesWidgetBase::UGLSObjectNamesWidgetBase()
    : Super()
{
     CategoryTpe = EGLSCustomCategoriesTypes::Objects;
 }

void UGLSObjectNamesWidgetBase::ApplyFiltersByModel(const UGLSCustomCategoryModel* Model)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->ApplyFilterByObjectName(Model->GetCategoryName(), Model->GetCategoryEnable());
    }
}

void UGLSObjectNamesWidgetBase::EnableCategoryTextOnLogs(const bool bEnable)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->SetLogsWithObjectNames(bEnable);
    }
}

bool UGLSObjectNamesWidgetBase::IsCategoryAvailable(const FName& InCategoryName) const
{
    if (IsValid(MainLogsWidget))
    {
        return MainLogsWidget->GetAvailableFilters().ObjectNames.Contains(InCategoryName);
    }

    return true;
}

void UGLSObjectNamesWidgetBase::OnHiddenLogGategory(const FName& InCategoryName, const bool bHidden)
{
    if (IsValid(MainLogsWidget))
    {
        if (bHidden)
        {
            MainLogsWidget->GetHiddenFilters().ObjectNames.Add(InCategoryName);
        }
        else
        {
            MainLogsWidget->GetHiddenFilters().ObjectNames.Remove(InCategoryName);
        }
    }
}
