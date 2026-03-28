// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include <Engine/Engine.h>

#include "GLSOutputDevice.h"
#include "GLSSettings.h"
#include "GLSSubsystem.h"
#include "GLSTypes.h"
#include "GLSUtils.h"

#if defined(GLS_ENABLED) && GLS_ENABLED

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOG_CONTEXT_TAGS(WorldContext, LogTemp, Display, TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}), TEXT("Test log message with param %d"), 12345);
 */
#define GLS_LOG_CONTEXT_TAGS(_Context, _Category, _Verbosity, _Tags, _Format, ...)                                                  \
    {                                                                                                                               \
        const FString _gls_String = FString::Printf(_Format, ##__VA_ARGS__);                                                        \
        const auto* _gls_Settings = UGLSSettings::Get();                                                                            \
        if (FGLSUtils::IsGLSEnabled() && _gls_Settings)                                                                             \
        {                                                                                                                           \
            static const FString _gls_Category(#_Category);                                                                         \
            static const FString _gls_FunctionName(__FUNCTION__);                                                                   \
            TArray<FString> _gls_LogTags = _Tags;                                                                                   \
            if (_gls_Settings->DefaultLoggingTagTypes & (uint8)EGLSTagsDefaultTypes::Function && !_gls_FunctionName.IsEmpty())      \
                _gls_LogTags.Add(FString::Format(TEXT("{0}"), {_gls_FunctionName}));                                                \
            FGLSOutputDevice::SerializeForGLS(_Context, _gls_LogTags, _gls_String, ELogVerbosity::Type::_Verbosity, _gls_Category); \
        }                                                                                                                           \
        if (auto Device = FGLSOutputDevice::Get())                                                                                  \
        {                                                                                                                           \
            Device->AddExcludeEntry(_gls_String);                                                                                   \
        }                                                                                                                           \
        UE_LOG(_Category, _Verbosity, TEXT("%s"), *_gls_String);                                                                    \
        if (auto Subsystem = UGLSSubsystem::Get())                                                                                  \
        {                                                                                                                           \
            Subsystem->ForceProcessNewLogEntries();                                                                                 \
        }                                                                                                                           \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOG_TAGS(LogTemp, Display, TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}), TEXT("Test log message with param %d"), 12345);
 */
#define GLS_LOG_TAGS(_Category, _Verbosity, _Tags, _Format, ...)                                  \
    {                                                                                             \
        const UObject* _gls_Context = nullptr;                                                    \
        if (TIsDerivedFrom<std::remove_pointer_t<decltype(this)>, UObject>::Value)                \
        {                                                                                         \
            _gls_Context = reinterpret_cast<const UObject*>(this);                                \
        }                                                                                         \
        GLS_LOG_CONTEXT_TAGS(_gls_Context, _Category, _Verbosity, _Tags, _Format, ##__VA_ARGS__); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example:  GLS_LOG_CONTEXT(WorldContext, LogTemp, LogTemp, Display, TEXT("Test log message with param %d"), 12345);
 */
#define GLS_LOG_CONTEXT(_Context, _Category, _Verbosity, _Format, ...)                                    \
    {                                                                                                     \
        GLS_LOG_CONTEXT_TAGS(_Context, _Category, _Verbosity, TArray<FString>{}, _Format, ##__VA_ARGS__); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * The log automatically associates the current world context for proper context management, ensuring the log is displayed in the correct game world and context.
 * NOTE: This macro utilizes functions from UObject, ensuring proper context and object validation.
 * NOTE: This macro will not work within non-object functions or static functions, as it requires a valid UObject context for proper operation.
 * NOTE: If you are unable to use the macro due to the limitations mentioned above, please use the standard UE_LOG macro as an alternative for logging messages.
 * Example: GLS_LOG(LogTemp, Display, TEXT("Test log message with param %d"), 12345);
 */
#define GLS_LOG(_Category, _Verbosity, _Format, ...)                                  \
    {                                                                                 \
        const UObject* _gls_Context = nullptr;                                        \
        if (TIsDerivedFrom<std::remove_pointer_t<decltype(this)>, UObject>::Value)    \
        {                                                                             \
            _gls_Context = reinterpret_cast<const UObject*>(this);                    \
        }                                                                             \
        GLS_LOG_CONTEXT(_gls_Context, _Category, _Verbosity, _Format, ##__VA_ARGS__); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * The log automatically associates the current world context for proper context management, ensuring the log is displayed in the correct game world and context.
 * NOTE: This macro utilizes functions from UObject, ensuring proper context and object validation.
 * NOTE: This macro will not work within non-object functions or static functions, as it requires a valid UObject context for proper operation.
 * NOTE: If you are unable to use the macro due to the limitations mentioned above, please use the standard UE_LOG macro as an alternative for logging messages.
 * Example: GLS_LOG_STRING(LogTemp, Display, TEXT("Test log message"));
 * Example: GLS_LOG_STRING(LogTemp, Display, FString("Test log message"));
 * Example: GLS_LOG_STRING(LogTemp, Display, FString::Printf(TEXT("Test log message with param %d"), 12345));
 */
#define GLS_LOG_STRING(_Category, _Verbosity, _String)                 \
    {                                                                  \
        GLS_LOG(_Category, _Verbosity, TEXT("%s"), *FString(_String)); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOG_STRING_TAGS(LogTemp, Display, TEXT("Test log message"), TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}));
 * Example: GLS_LOG_STRING_TAGS(LogTemp, Display, FString("Test log message"), TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}));
 */
#define GLS_LOG_STRING_TAGS(_Category, _Verbosity, _String, _Tags)                 \
    {                                                                              \
        GLS_LOG_TAGS(_Category, _Verbosity, _Tags, TEXT("%s"), *FString(_String)); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOG_CONTEXT_STRING(WorldContext, LogTemp, Display, TEXT("Test log message"));
 * Example: GLS_LOG_CONTEXT_STRING(WorldContext, LogTemp, Display, FString("Test log message"));
 */
#define GLS_LOG_CONTEXT_STRING(_Context, _Category, _Verbosity, _String)                 \
    {                                                                                    \
        GLS_LOG_CONTEXT(_Context, _Category, _Verbosity, TEXT("%s"), *FString(_String)); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOG_CONTEXT_STRING_TAGS(WorldContext, LogTemp, Display, TEXT("Test log message"), TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}));
 * Example: GLS_LOG_CONTEXT_STRING_TAGS(WorldContext, LogTemp, Display, FString("Test log message"), TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}));
 */
#define GLS_LOG_CONTEXT_STRING_TAGS(_Context, _Category, _Verbosity, _String, _Tags)                 \
    {                                                                                                \
        GLS_LOG_CONTEXT_TAGS(_Context, _Category, _Verbosity, _Tags, TEXT("%s"), *FString(_String)); \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOGFMT_CONTEXT_TAGS(WorldContext, LogTemp, TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}), TEXT("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 * Example: GLS_LOGFMT_CONTEXT_TAGS(WorldContext, LogTemp, TArray<FString>({TEXT("test-tag-1"), TEXT("test-tag-2")}), FString("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 */
#define GLS_LOGFMT_CONTEXT_TAGS(_Context, _Category, _Verbosity, _Tags, _Format, ...)                     \
    {                                                                                                     \
        const FString _gls_FormattedMessage = FString::Format(*FString(_Format), TArray<FStringFormatArg>{__VA_ARGS__}); \
        GLS_LOG_CONTEXT_TAGS(_Context, _Category, _Verbosity, _Tags, TEXT("%s"), *_gls_FormattedMessage);   \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * Example: GLS_LOGFMT_CONTEXT(WorldContext, LogTemp, TEXT("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 * Example: GLS_LOGFMT_CONTEXT(WorldContext, LogTemp, FString("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 */
#define GLS_LOGFMT_CONTEXT(_Context, _Category, _Verbosity, _Format, ...)                     \
    {                                                                                         \
        const FString _gls_FormattedMessage = FString::Format(*FString(_Format), TArray<FStringFormatArg>{__VA_ARGS__}); \
        GLS_LOG_CONTEXT(_Context, _Category, _Verbosity, TEXT("%s"), *_gls_FormattedMessage);               \
    }

/*
 * Logs a message with the specified category and verbosity level to both the console output and the GLS overlay.
 * The log automatically associates the current world context for proper context management, ensuring the log is displayed in the correct game world and context.
 * NOTE: This macro utilizes functions from UObject, ensuring proper context and object validation.
 * NOTE: This macro will not work within non-object functions or static functions, as it requires a valid UObject context for proper operation.
 * NOTE: If you are unable to use the macro due to the limitations mentioned above, please use the standard UE_LOG macro as an alternative for logging messages.
 * Example: GLS_LOGFMT(LogTemp, TEXT("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 * Example: GLS_LOGFMT(LogTemp, FString("Test log message with params {0} {1} {2}"), 12345, TEXT("param"), 0.12345f);
 */
#define GLS_LOGFMT(_Category, _Verbosity, _Format, ...)                                                                  \
    {                                                                                                                    \
        const FString _gls_FormattedMessage = FString::Format(*FString(_Format), TArray<FStringFormatArg>{__VA_ARGS__}); \
        GLS_LOG(_Category, _Verbosity, TEXT("%s"), *_gls_FormattedMessage);                                              \
    }

#else
#define GLS_LOG_CONTEXT_TAGS(_Context, _Category, _Verbosity, _LogTags, _Format, ...) UE_LOG(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#define GLS_LOG_TAGS(_Category, _Verbosity, _Tags, _Format, ...) UE_LOG(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#define GLS_LOG_CONTEXT(_Context, _Category, _Verbosity, _Format, ...) UE_LOG(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#define GLS_LOG(_Category, _Verbosity, _Format, ...) UE_LOG(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#define GLS_LOG_STRING(_Category, _Verbosity, _String) UE_LOG(_Category, _Verbosity, TEXT("%s"), *FString(_String));
#define GLS_LOG_STRING_TAGS(_Category, _Verbosity, _String, _Tags) UE_LOG(_Category, _Verbosity, TEXT("%s"), *FString(_String));
#define GLS_LOG_CONTEXT_STRING(_Context, _Category, _Verbosity, _String) UE_LOG(_Category, _Verbosity, TEXT("%s"), *FString(_String));
#define GLS_LOG_CONTEXT_STRING_TAGS(_Context, _Category, _Verbosity, _String, _Tags) UE_LOG(_Category, _Verbosity, TEXT("%s"), *FString(_String));
#define GLS_LOGFMT(_Category, _Verbosity, _Format, ...)                                      \
    {                                                                                        \
        const TArray<FStringFormatArg> _gls_Args = {__VA_ARGS__};                            \
        const FString _gls_FormattedMessage = FString::Format(*FString(_Format), _gls_Args); \
        UE_LOG(_Category, _Verbosity, TEXT("%s"), *_gls_FormattedMessage);                   \
    }
#define GLS_LOGFMT_CONTEXT(_Context, _Category, _Verbosity, _Format, ...) GLS_LOGFMT(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#define GLS_LOGFMT_CONTEXT_TAGS(_Context, _Category, _Verbosity, _Tags, _Format, ...) GLS_LOGFMT(_Category, _Verbosity, _Format, ##__VA_ARGS__);
#endif