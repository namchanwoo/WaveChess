// Copyright CN Project. All Rights Reserved.

#include "CN.h"
#include "Modules/ModuleManager.h"
#include "AbilitySystemGlobals.h"

class FCNGameModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
		UAbilitySystemGlobals::Get().InitGlobalData();
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FCNGameModule, CN, "CN");
