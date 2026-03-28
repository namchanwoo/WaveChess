// Copyright (c) 2024 Fergius Engineering.

#include "GLSOutputDevice.h"

#include <Async/Async.h>
#include <CoreGlobals.h>
#include <Misc/CoreDelegates.h>
#include <Misc/OutputDeviceHelper.h>
#include <Runtime/Launch/Resources/Version.h>
#include <Misc/Paths.h>
#include <HAL/FileManager.h>
#include <Misc/DateTime.h>
#include <Misc/OutputDeviceFile.h>

#include "GLSSettings.h"
#include "GLSSubsystem.h"
#include "GLSUtils.h"

DECLARE_CYCLE_STAT(TEXT("GLS Subsystem ExtractReceivedLogs"), STAT_GLSOutputDeviceExtractReceivedLogs, STATGROUP_GLS);

bool FGLSOutputDevice::bDestructed = false;
TUniquePtr<FGLSOutputDevice> FGLSOutputDevice::OutputDevice;

// Session file logging statics
TUniquePtr<FArchive> FGLSOutputDevice::SessionFileWriter;
bool FGLSOutputDevice::bSessionFileInitialized = false;
int64 FGLSOutputDevice::SessionFileBytesWritten = 0;

FGLSOutputDevice::FGLSOutputDevice()
    : FOutputDevice()
{
    if (GLog)
    {
        GLog->AddOutputDevice(this);
    }
}

FGLSOutputDevice::~FGLSOutputDevice()
{
    bDestructed = true;
}

FGLSOutputDevice* FGLSOutputDevice::Get()
{
    if (bDestructed)
        return nullptr;

    if (OutputDevice == nullptr)
    {
        OutputDevice = MakeUnique<FGLSOutputDevice>();
    }

    return OutputDevice.Get();
}

TArray<TUniquePtr<FGLSLogInfo>> FGLSOutputDevice::ExtractReceivedLogs(const int32 MaxEntries)
{
    SCOPE_CYCLE_COUNTER(STAT_GLSOutputDeviceExtractReceivedLogs);
    if (MaxEntries <= 0)
        return {};

    FScopeLock ScopeLock(&Sync);

    if (ReceivedLogs.Num() <= MaxEntries) // best case scenario
    {
        return MoveTemp(ReceivedLogs);
    }

    // move logs to the new array without invoking move constructors and destuctors
    TArray<TUniquePtr<FGLSLogInfo>> ExtractedLogs;
#if (ENGINE_MAJOR_VERSION > 5) || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5)
    ExtractedLogs.SetNumUninitialized(MaxEntries, EAllowShrinking::No);
#else
    ExtractedLogs.SetNumUninitialized(MaxEntries, false);
#endif

    FMemory::Memcpy(ExtractedLogs.GetData(), ReceivedLogs.GetData(), MaxEntries * sizeof(TUniquePtr<FGLSLogInfo>));
    FMemory::Memzero(ReceivedLogs.GetData(), MaxEntries * sizeof(TUniquePtr<FGLSLogInfo>));

#if (ENGINE_MAJOR_VERSION > 5) || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5)
    ReceivedLogs.RemoveAt(0, MaxEntries, EAllowShrinking::No);
#else
    ReceivedLogs.RemoveAt(0, MaxEntries, false);
#endif

    return MoveTemp(ExtractedLogs);
}

void FGLSOutputDevice::Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category)
{
    FScopeLock ScopeLock(&Sync);

    if (IsEngineExitRequested())
    {
        return;
    }

    if (ExcludeEntries.Contains(V))
    {
        ExcludeEntries.Remove(V);
    }
    else
    {
        AddSharedLogInfo(nullptr, V, Verbosity, Category, {});
    }
}

void FGLSOutputDevice::SerializeForGLS(UObject* Context, const TArray<FString>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color, bool bPrintToLog)
{
    if (Get() != nullptr)
    {
        TArray<FName> TagsName;
        for (const FString& Tag : Tags)
        {
            TagsName.Add(*Tag);
        }

        Get()->SerializeForGLS_Internal(Context, TagsName, Message, Verbosity, Category, Color, bPrintToLog);
    }
}

void FGLSOutputDevice::SerializeForGLS(const UObject* Context, const TArray<FString>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color, bool bPrintToLog)
{
    FGLSOutputDevice::SerializeForGLS(const_cast<UObject*>(Context), Tags, Message, Verbosity, Category, Color, bPrintToLog);
}

void FGLSOutputDevice::AddExcludeEntry(const FString& LogEntry)
{
    FScopeLock ScopeLock(&Sync);
    ExcludeEntries.Add(LogEntry);
}

void FGLSOutputDevice::SerializeForGLS_Internal(UObject* Context, const TArray<FName>& Tags, const FString& Message, ELogVerbosity::Type Verbosity, const FString& Category, const FLinearColor& Color, bool bPrintToLog)
{
    FScopeLock ScopeLock(&Sync);
    AddSharedLogInfo(Context, *Message, Verbosity, *Category, Tags, Color);
}

void FGLSOutputDevice::AddSharedLogInfo(UObject* Context, const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category, const TArray<FName>& Tags, const FLinearColor& Color)
{
    if (auto Settings = UGLSSettings::Get())
    {
        EGLSLogType LogVerbosity;
        if (Verbosity == ELogVerbosity::All)
        {
            LogVerbosity = EGLSLogType::VeryVerbose;
        }
        else if (Verbosity > ELogVerbosity::NoLogging && Verbosity < ELogVerbosity::Type::All)
        {
            LogVerbosity = StaticCast<EGLSLogType>(Verbosity);
        }
        else
        {
            //NOTE: skip other verbosity
            return;
        }

        if (Settings->ExcludedLogsByCategory.ContainsByPredicate([&](const FGLSCategoryWithVerbosities& It)
        {
            const bool bCategoriesCompare = It.Category == Category;
            if (bCategoriesCompare && It.Verbosities.IsEmpty())
                return true;

            if (bCategoriesCompare && It.Verbosities.Contains(StaticCast<EGLSLogType>(Verbosity)))
                return true;

            return false;
        }))
            return;

        if (Settings->ExcludedLogsByVerbosity.Contains(StaticCast<EGLSLogType>(Verbosity)))
            return;

        TUniquePtr<FGLSLogInfo> LogPtr = MakeUnique<FGLSLogInfo>(Context);
        LogPtr->Verbosity = LogVerbosity;
        LogPtr->Category = Category;
        LogPtr->LogText = Text;
        LogPtr->LogNum = ++LogsNum;
        LogPtr->FrameNumber = GFrameNumber;
        LogPtr->Tags.Append(Tags);
        LogPtr->Color = Color;
        LogPtr->bOverrideColor = Color != FLinearColor(0.f, 0.66f, 1.f);
        
        FScopeLock ScopeLock(&Sync);

        FGLSLogInfo& LogRef = *LogPtr;

        ReceivedLogs.Add(MoveTemp(LogPtr));

        InitializeSessionLogFileIfNeeded();
        if (SessionFileWriter.IsValid())
        {
            WriteLogToSessionFile(LogRef);
        }
    }
}

bool FGLSOutputDevice::CanWriteSessionLogFile()
{
    if (bSessionFileInitialized)
    {
        return SessionFileWriter.IsValid();
    }

    bSessionFileInitialized = true;

    const UGLSSettings* Settings = UGLSSettings::Get();
    if (!Settings)
    {
        return false;
    }

#if WITH_EDITOR
    if (!Settings->bEnableSessionFileLoggingInEditor)
    {
        return false;
    }
#endif

    if (!Settings->bEnableSessionFileLogging)
    {
        return false;
    }

    return true;
}

FString FGLSOutputDevice::BuildSessionLogDirectory()
{
    if (const UGLSSettings* Settings = UGLSSettings::Get())
    {
        if (!Settings->SessionLogDirectory.Path.IsEmpty())
        {
            return Settings->SessionLogDirectory.Path;
        }
    }

    // Default: Saved/Logs/GLS
    return FPaths::Combine(FPaths::ProjectLogDir(), TEXT("GLS"));
}

FString FGLSOutputDevice::BuildSessionLogFilePath()
{
    const FString Directory = BuildSessionLogDirectory();
    IFileManager::Get().MakeDirectory(*Directory, true);

    const FDateTime Now = FDateTime::Now();

    const FString Timestamp = FString::Printf(
        TEXT("%04d.%02d.%02d-%02d.%02d.%02d"),
        Now.GetYear(),
        Now.GetMonth(),
        Now.GetDay(),
        Now.GetHour(),
        Now.GetMinute(),
        Now.GetSecond()
    );

    const int32 ProcessId = FPlatformProcess::GetCurrentProcessId();

    const FString FileName = FString::Printf(
        TEXT("GLS_Session-%s-%d.log"),
        *Timestamp,
        ProcessId
    );

    return FPaths::Combine(Directory, FileName);
}

void FGLSOutputDevice::InitializeSessionLogFileIfNeeded()
{
    if (bSessionFileInitialized)
    {
        return;
    }

    if (!CanWriteSessionLogFile())
    {
        return;
    }

    const FString FilePath = BuildSessionLogFilePath();

    SessionFileWriter.Reset(IFileManager::Get().CreateFileWriter(*FilePath, FILEWRITE_AllowRead));
    if (!SessionFileWriter.IsValid())
    {
        bSessionFileInitialized = true;
        return;
    }

    bSessionFileInitialized = true;
}

void FGLSOutputDevice::WriteLogToSessionFile(const FGLSLogInfo& LogInfo)
{
    if (!SessionFileWriter.IsValid())
    {
        return;
    }

    const UGLSSettings* Settings = UGLSSettings::Get();
    if (!Settings)
    {
        return;
    }

    const FString Line = FGLSUtils::GetFormattedStringByLogDataAndSettings(LogInfo, Settings->FormatFileLogSettings, 1);
    if (Line.IsEmpty())
    {
        return;
    }

    FString LineWithNewline = Line;
    if (!LineWithNewline.EndsWith(TEXT("\n")))
    {
        LineWithNewline.Append(TEXT("\n"));
    }

    const TCHAR* Data = *LineWithNewline;
    const int32 CharCount = LineWithNewline.Len();

    FTCHARToUTF8 Converter(Data, CharCount);
    SessionFileWriter->Serialize(const_cast<ANSICHAR*>(Converter.Get()), Converter.Length());
    SessionFileWriter->Flush();

    SessionFileBytesWritten += Converter.Length();

    if (Settings->MaxSessionLogFileSizeMb > 0)
    {
        const int64 MaxBytes = static_cast<int64>(Settings->MaxSessionLogFileSizeMb) * 1024 * 1024;
        if (SessionFileBytesWritten > MaxBytes)
        {
            SessionFileWriter.Reset();
        }
    }
}