#include "gls_ExampleGameMode.h"

#include <GLSMacroses.h>
#include <GLSSubsystem.h>
#include <GLSOverlaySubsystem.h>
#include "Logging/StructuredLog.h"

DEFINE_LOG_CATEGORY_STATIC(GLS_LOG_CATEGORY, Log, All);

class FNonUObjectClass
{
public:
    void PrintToGLS()
    {
        // printing to GLS without UObject context from non const function
        // doesn't make sense, but it will compile, use it UE_LOG instead
        GLS_LOG(GLS_LOG_CATEGORY, Log, TEXT("GLS_LOG - Test message without param and without UObject context from non const function"));
        GLS_LOG(GLS_LOG_CATEGORY, Log, TEXT("GLS_LOG - Test message with param %d and without UObject context from non const function"), 12345);
    }

    void PrintToGLSConst() const
    {
        // printing to GLS without UObject context from const function
        // doesn't make sense, but it will compile, use it UE_LOG instead
        GLS_LOG(GLS_LOG_CATEGORY, Log, TEXT("GLS_LOG - Test message standart without param and without UObject context from const function"));
        GLS_LOG(GLS_LOG_CATEGORY, Log, TEXT("GLS_LOG - Test message standart with param %d and without UObject context from const function"), 12345);
    }

    static void PrintToGLSStatic()
    {
        // printing to GLS without UObject context from static function
        // doesn't make sense, use it UE_LOG instead
        //GLS_LOG(GLS_LOG_CATEGORY, Log, TEXT("GLS test log '%d' using GLS_LOG - FNonUObjectClass::PrintToGLSStatic() const macros"), 12345);
    }
};

Agls_ExampleGameMode::Agls_ExampleGameMode()
    : Super()
{
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.bCanEverTick = true;
}

void Agls_ExampleGameMode::BeginPlay()
{
    Super::BeginPlay();

    PrintToGLS();

    // TIMER for correct getting PIE instances to add to log tags
    FTimerHandle Handle;
    GetWorld()->GetTimerManager().SetTimer(
        Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
        {
            FNonUObjectClass TestObject{};
            TestObject.PrintToGLS();
            TestObject.PrintToGLSConst();
            TestObject.PrintToGLSStatic();

            PrintToGLS();
            PrintToGLSConst();
        }), 1.f, true, 1.5); // FOR DEBUGING

    FTimerHandle Handle2;
    GetWorld()->GetTimerManager().SetTimer(Handle2, [this]()
        {
            if (auto Subsystem = UGLSOverlaySubsystem::Get(this))
            {
                //auto display GLS overlay on start up or press ALT + SHIFT + G
                //Subsystem->DisplayOverlay();
            }
        }, 1.5f, false);
}

void Agls_ExampleGameMode::PrintToGLSConst() const
{
    GLS_LOG(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG - Test message without param and with UObject context from const function"));
    GLS_LOG(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG - Test message with param %d and with UObject context from const function"), 12345);

    UGLSSubsystem::PrintStringToGLS(this, FString("BP PrintStringToGLS - FString - Test message without param with UObject context from const function"), TEXT("GLS_CUSTOM_BLUEPRINT_CATEGORY"), EGLSLogType::Display, false);
}

void Agls_ExampleGameMode::PrintToGLS()
{
    const int32 LogCreateNum = 3;

    // EXAMPLES FOR TESTING WORK WITH GLS
    // printing to gls overlay and to console output

    FString PackageName = TEXT("MyPackage");
    int32 ErrorCode = -1;
    float SomeFloat = 0.1f;

    // for C++
    {
        for (int32 i = 0; i < LogCreateNum; i++)
        {
            // testing duplicates by standard UE LOG
            // in the GLS overlay panel they will be displayed in the wrong order mixed with GLS logs
            UE_LOG(GLS_LOG_CATEGORY, Error, TEXT("UE_LOG - Test message standart without param"));
            UE_LOG(GLS_LOG_CATEGORY, Warning, TEXT("UE_LOG - Test message standart with param %d"), i);
            
            // testing GLS_LOG
            GLS_LOG(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG - Test message without param"));
            GLS_LOG(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG - Test message with param %d"), i);
            GLS_LOG_CONTEXT(this, GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG_CONTEXT - Test message without param"));
            GLS_LOG_CONTEXT(this, GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG_CONTEXT - Test message with param %d"), i);
            
            // testing GLS_LOG_TAGS
            GLS_LOG_TAGS(GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), TEXT("GLS_LOG_TAGS - Test message with param %d"), i);
            GLS_LOG_CONTEXT_TAGS(this, GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), TEXT("GLS_LOG_CONTEXT_TAGS - Test message with param %d"), i);
            
            // testing GLS_LOG_STRING
            GLS_LOG_STRING(GLS_LOG_CATEGORY, Display, FString("GLS_LOG_STRING - FString - Test message without param"));
            GLS_LOG_STRING(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG_STRING - Test message without param"));
            GLS_LOG_STRING_TAGS(GLS_LOG_CATEGORY, Display, FString("GLS_LOG_STRING_TAGS - FString - Test message without param"), TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}));
            GLS_LOG_STRING_TAGS(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG_STRING_TAGS - Test message without param"), TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}));
            GLS_LOG_CONTEXT_STRING(this, GLS_LOG_CATEGORY, Display, FString("GLS_LOG_CONTEXT_STRING - FString - Test message without param"));
            GLS_LOG_CONTEXT_STRING(this, GLS_LOG_CATEGORY, Display, TEXT("GLS_LOG_CONTEXT_STRING - Test message without param"));
            
            // testing LOG_FMT
            GLS_LOGFMT(GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT - FString - Test message with format params {0} {1} {2}"), SomeFloat, TEXT("String Param"), 0.12345f);
            GLS_LOGFMT(GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT - TCHAR* - Test message with format params {0} as ObjectName with pointer to TCHAR*"), *GetNameSafe(this));
            GLS_LOGFMT(GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT - FString - Test message with format params {0} as ObjectName as FString"), *GetNameSafe(this));
            GLS_LOGFMT(GLS_LOG_CATEGORY, Display, TEXT("GLS_LOGFMT - Test message with format params {0} {1} {2}"), SomeFloat, PackageName, ErrorCode);
            GLS_LOGFMT_CONTEXT(this, GLS_LOG_CATEGORY, Display, TEXT("GLS_LOGFMT_CONTEXT - Test message with format params {0} {1} {2}"), SomeFloat, PackageName, ErrorCode);
            GLS_LOGFMT_CONTEXT(this, GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT_CONTEXT - FString - Test message with format params {0} {1} {2}"), SomeFloat, PackageName, ErrorCode);
            GLS_LOGFMT_CONTEXT(this, GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT_CONTEXT - FString - Test message with format params {0} {1} {2} {3}"), SomeFloat, PackageName, ErrorCode, *GetNameSafe(this));
            GLS_LOGFMT_CONTEXT(this, GLS_LOG_CATEGORY, Display, FString("GLS_LOGFMT_CONTEXT - FString - Test message with format params {0} {1} {2} {3}"), SomeFloat, PackageName, ErrorCode, GetNameSafe(this));
            GLS_LOGFMT_CONTEXT_TAGS(this, GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), TEXT("GLS_LOGFMT_CONTEXT_TAGS - Test message with format params {0} {1} {2}"), SomeFloat, PackageName, ErrorCode);
            GLS_LOGFMT_CONTEXT_TAGS(this, GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), FString("GLS_LOGFMT_CONTEXT_TAGS - FString - Test message with format params {0} {1} {2}"), SomeFloat, PackageName, ErrorCode);
            GLS_LOGFMT_CONTEXT_TAGS(this, GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), FString("GLS_LOGFMT_CONTEXT_TAGS - FString - Test message with format params {0} {1} {2} {3}"), SomeFloat, PackageName, ErrorCode, *GetNameSafe(this));
            GLS_LOGFMT_CONTEXT_TAGS(this, GLS_LOG_CATEGORY, Display, TArray<FString>({TEXT("gls-tag-1"), TEXT("gls-tag-2")}), FString("GLS_LOGFMT_CONTEXT_TAGS - FString - Test message with format params {0} {1} {2} {3}"), SomeFloat, PackageName, ErrorCode, GetNameSafe(this));
        }
    }

    // for BP
    {
        for (int32 i = 0; i < LogCreateNum; i++)
        {
            UGLSSubsystem::PrintStringToGLS(this, FString("BP PrintStringToGLS - FString - Test message without param"), TEXT("GLS_CUSTOM_BLUEPRINT_CATEGORY"), EGLSLogType::Display, false);
        }

        for (int32 i = 0; i < LogCreateNum; i++)
        {
            UGLSSubsystem::PrintStringToGLSWithTags(this, {TEXT("gls-bp-tag-1"), TEXT("gls-bp-tag-2")}, FString("BP PrintStringToGLS - FString - Test message without param"), TEXT("GLS_CUSTOM_BLUEPRINT_CATEGORY"), EGLSLogType::Log, false);
        }
    }
}

void Agls_ExampleGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    
	// Crazy printing for test perfomance
	
    //PrintToGLS();
    //PrintWithoutContextConst();
}
