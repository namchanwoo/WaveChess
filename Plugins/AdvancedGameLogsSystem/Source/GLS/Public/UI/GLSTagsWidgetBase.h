// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "GLSCustomCategoriesWidgetBase.h"

#include "GLSTagsWidgetBase.generated.h"

UCLASS(Abstract)
class GLS_API UGLSTagsWidgetBase : public UGLSCustomCategoriesWidgetBase
{
    GENERATED_BODY()

public:
    UGLSTagsWidgetBase();

protected:
    virtual void ApplyFiltersByModel(const UGLSCustomCategoryModel* Model) override;

    virtual void EnableCategoryTextOnLogs(const bool bEnable) override;

    virtual bool IsCategoryAvailable(const FName& InCategoryName) const override;

    virtual void OnHiddenLogGategory(const FName& CategoryName, const bool bHidden) override;
};