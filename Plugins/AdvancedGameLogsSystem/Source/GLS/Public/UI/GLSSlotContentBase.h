// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include <Blueprint/UserWidget.h>
#include <CoreMinimal.h>

#include "GLSSaveSystemTypes.h"

#include "GLSSlotContentBase.generated.h"

UCLASS(Abstract)
class GLS_API UGLSSlotContentBase : public UUserWidget, public IGLSSaveSystemInterface
{
    GENERATED_BODY()

public:
};