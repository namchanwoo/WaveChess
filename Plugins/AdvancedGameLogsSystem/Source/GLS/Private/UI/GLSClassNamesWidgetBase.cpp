// Copyright (c) 2024 Fergius Engineering.

#include "GLSClassNamesWidgetBase.h"

#include "GLSCustomCategoryModel.h"
#include "GLSSettings.h"
#include "GLSSubsystem.h"
#include "GLSWidgetBase.h"

UGLSClassNamesWidgetBase::UGLSClassNamesWidgetBase()
    : Super()
{
    CategoryTpe = EGLSCustomCategoriesTypes::Classes;
}

void UGLSClassNamesWidgetBase::ApplyFiltersByModel(const UGLSCustomCategoryModel* Model)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->ApplyFilterByClassName(Model->GetCategoryName(), Model->GetCategoryEnable());
    }
}

void UGLSClassNamesWidgetBase::EnableCategoryTextOnLogs(const bool bEnable)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->SetLogsWithClassNames(bEnable);
    }
}

bool UGLSClassNamesWidgetBase::IsCategoryAvailable(const FName& InCategoryName) const
{
    if (IsValid(MainLogsWidget))
    {
        return MainLogsWidget->GetAvailableFilters().ClassNames.Contains(InCategoryName);
    }

    return true;
}

void UGLSClassNamesWidgetBase::OnHiddenLogGategory(const FName& InCategoryName, const bool bHidden)
{
    if (IsValid(MainLogsWidget))
    {
        if (bHidden)
        {
            MainLogsWidget->GetHiddenFilters().ClassNames.Add(InCategoryName);
        }
        else
        {
            MainLogsWidget->GetHiddenFilters().ClassNames.Remove(InCategoryName);
        }
    }
}
