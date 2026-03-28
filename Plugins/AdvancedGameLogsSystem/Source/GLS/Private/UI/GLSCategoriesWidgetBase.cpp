// Copyright (c) 2024 Fergius Engineering.

#include "GLSCategoriesWidgetBase.h"

#include <Kismet/GameplayStatics.h>
#include <Misc/AssertionMacros.h>

#include "GLSCustomCategoryModel.h"
#include "GLSListView.h"
#include "GLSSettings.h"
#include "GLSSubsystem.h"
#include "GLSWidgetBase.h"

UGLSCategoriesWidgetBase::UGLSCategoriesWidgetBase()
    : Super()
{
    CategoryTpe = EGLSCustomCategoriesTypes::Categories;
}

void UGLSCategoriesWidgetBase::ApplyFiltersByModel(const UGLSCustomCategoryModel* Model)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->ApplyFilterByCategory(Model->GetCategoryName(), Model->GetCategoryEnable());
    }
}

void UGLSCategoriesWidgetBase::EnableCategoryTextOnLogs(const bool bEnable)
{
    if (IsValid(MainLogsWidget))
    {
        MainLogsWidget->SetLogsWithCategory(bEnable);
    }
}

bool UGLSCategoriesWidgetBase::IsCategoryAvailable(const FName& InCategoryName) const
{
    if (IsValid(MainLogsWidget))
    {
        return MainLogsWidget->GetAvailableFilters().Categories.Contains(InCategoryName);
    }

    return true;
}

void UGLSCategoriesWidgetBase::OnHiddenLogGategory(const FName& InCategoryName, const bool bHidden)
{
    if (IsValid(MainLogsWidget))
    {
        if (bHidden)
        {
            MainLogsWidget->GetHiddenFilters().Categories.Add(InCategoryName);
        }
        else
        {
            MainLogsWidget->GetHiddenFilters().Categories.Remove(InCategoryName);
        }
    }
}
