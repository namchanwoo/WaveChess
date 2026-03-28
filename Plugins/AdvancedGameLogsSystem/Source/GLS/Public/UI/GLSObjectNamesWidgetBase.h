// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "GLSCustomCategoriesWidgetBase.h"

#include "GLSObjectNamesWidgetBase.generated.h"

UCLASS(Abstract)
class GLS_API UGLSObjectNamesWidgetBase : public UGLSCustomCategoriesWidgetBase
{
    GENERATED_BODY()

public:
    UGLSObjectNamesWidgetBase();

protected:
    virtual void ApplyFiltersByModel(const UGLSCustomCategoryModel* Model) override;

    virtual void EnableCategoryTextOnLogs(const bool bEnable) override;

    virtual bool IsCategoryAvailable(const FName& InCategoryName) const override;

    virtual void OnHiddenLogGategory(const FName& CategoryName, const bool bHidden) override;
};