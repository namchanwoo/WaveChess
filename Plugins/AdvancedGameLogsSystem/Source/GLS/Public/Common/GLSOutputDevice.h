// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include "Misc/OutputDeviceRedirector.h"

#include "CoreMinimal.h"
#include "GLS.h"
#include "GLSTypes.h"

class GLS_API FGLSOutputDevice : public FOutputDevice
{
public:
    FGLSOutputDevice();

    virtual ~FGLSOutputDevice();

    static FGLSOutputDevice* Get();

    [[nodiscard]] TArray<TUniquePtr<FGLSLogInfo>> ExtractReceivedLogs(const int32 MaxEntries);

    static void SerializeForGLS(UObject* Context, const TArray<FString>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color = FLinearColor(0.f, 0.66f, 1.f), bool bPrintToLog = true);

    static void SerializeForGLS(const UObject* Context, const TArray<FString>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color = FLinearColor(0.f, 0.66f, 1.f), bool bPrintToLog = true);

    void AddExcludeEntry(const FString& LogEntry);

private:
    FCriticalSection Sync;

    TArray<TUniquePtr<FGLSLogInfo>> ReceivedLogs;

    static TUniquePtr<FGLSOutputDevice> OutputDevice;

    static bool bDestructed;

    uint64 LogsNum = 0;

    TSet<FString> ExcludeEntries;

private:
    virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const class FName& Category) override;

    virtual bool CanBeUsedOnAnyThread() const { return true; }

    void SerializeForGLS_Internal(UObject* Context, const TArray<FName>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color = FLinearColor(0.f, 0.66f, 1.f), bool bPrintToLog = true);

    void AddSharedLogInfo(UObject* Context, const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category, const TArray<FName>& Tags, const FLinearColor& Color = FLinearColor(0.f, 0.66f, 1.f));

private:
    // Session file logging
    static TUniquePtr<FArchive> SessionFileWriter;
    
    static bool bSessionFileInitialized;
    
    static int64 SessionFileBytesWritten;

    static bool CanWriteSessionLogFile();
    
    static void InitializeSessionLogFileIfNeeded();
    
    static FString BuildSessionLogDirectory();
    
    static FString BuildSessionLogFilePath();
    
    static void WriteLogToSessionFile(const FGLSLogInfo& LogInfo);
};
