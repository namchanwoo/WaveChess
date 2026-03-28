// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FGLSBlueprintNodesModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};
