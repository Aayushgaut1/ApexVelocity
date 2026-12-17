#include "ApexVelocity.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogApexVelocity);

class FApexVelocityModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogApexVelocity, Log, TEXT("ApexVelocity module started."));
	}

	virtual void ShutdownModule() override
	{
		UE_LOG(LogApexVelocity, Log, TEXT("ApexVelocity module shut down."));
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FApexVelocityModule, ApexVelocity, "ApexVelocity");
