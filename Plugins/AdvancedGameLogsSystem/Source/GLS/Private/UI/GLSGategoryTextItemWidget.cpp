// Copyright (c) 2024 Fergius Engineering.

#include "GLSGategoryTextItemWidget.h"

#include <Components/Button.h>
#include <Components/TextBlock.h>
#include <Engine/Engine.h>

#include "GLSCustomCategoryModel.h"
#include "GLSSettings.h"

FName UGLSGategoryTextItemWidget::GetCategoryName() const
{
    if (IsValid(ModelObject))
    {
        return ModelObject->GetCategoryName();
    }

    return NAME_None;
}

bool UGLSGategoryTextItemWidget::GetGategoryButtonEnabled() const
{
    return IsValid(ModelObject) && ModelObject->GetCategoryEnable();
}

void UGLSGategoryTextItemWidget::NativeOnEntryReleased()
{
    if (IsValid(ModelObject))
    {
        ModelObject->OnCategoryAvailableChanged.RemoveAll(this);
    }

    ModelObject = nullptr;

    IUserObjectListEntry::NativeOnEntryReleased();
}

void UGLSGategoryTextItemWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    if (!IsValid(CategoryNameText) || !UGLSSettings::Get())
    {
        return;
    }

    ModelObject = Cast<UGLSCustomCategoryModel>(ListItemObject);

    //const FText _CategoryName = FText::FromString(ModelObject->GetCategoryName().ToString() + " " + FString::FromInt(ModelObject->Number));
    const FText _CategoryName = FText::FromName(ModelObject->GetCategoryName());
    CategoryNameText->SetText(_CategoryName);
    CategoryNameText->SetToolTipText(_CategoryName);

    if (CategoryNameText->GetFont().Size != UGLSSettings::Get()->CetegoryFontSize)
    {
        FSlateFontInfo Info = CategoryNameText->GetFont();
        Info.Size = UGLSSettings::Get()->CetegoryFontSize;
        CategoryNameText->SetFont(Info);
    }

    if (UGLSSettings::Get()->bEnableNotificationEntries)
    {
        ModelObject->OnCategoryAvailableChanged.AddUniqueDynamic(this, &UGLSGategoryTextItemWidget::OnCategoryAvailableChanged);
    }

    IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
}