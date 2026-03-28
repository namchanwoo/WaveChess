// Copyright (c) 2024 Fergius Engineering.

#pragma once

#include <CoreMinimal.h>
#include <GameFramework/GameMode.h>
#include <GameFramework/PlayerInput.h>
#include <UObject/NoExportTypes.h>

#include "Types/GLSTypes.h"

#include "GLSSettings.generated.h"

/** Game Logs System (GLS) settings. The settings will be applied to every tabs. */
UCLASS(Config = Game, DefaultConfig)
class GLS_API UGLSSettings : public UObject
{
    GENERATED_BODY()

public:
    UGLSSettings();

    UFUNCTION(BlueprintPure, Category = GLS, DisplayName = "Get Game Logs System Settings")
    static UGLSSettings* Get();

    TSubclassOf<UUserWidget> GLSMainClass;

    // Enable logging system in the editor
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General")
    bool bEnableLogsInEditor = true;

    // Enable logging in development builds
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General")
    bool bEnableLogsInDevelopmentBuilds = true;

    // Enable logging in debug builds
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General")
    bool bEnableLogsInDebugBuilds = true;

    // Enable logging in shipping builds
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General")
    bool bEnableLogsInShippingBuilds = false;

    // Enable logging in test builds
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "General")
    bool bEnableLogsInTestBuilds = true;

    // Maximum logs processed per frame
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging")
    int32 MaxLogsPerFrame = 1000;

    // Clear previous logs on PIE (Play In Editor only)
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging")
    bool bClearLogsOnPIE = true;

    // Clear logs in GLS log window on PIE (editor window only)
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging")
    bool bClearEditorLogsOnPIE = false;

    // Default tag types for logging (e.g., PIE, Role, Function, PlayerName)
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging", meta = (Bitmask, BitmaskEnum = "/Script/GLS.EGLSTagsDefaultTypes"))
    uint8 DefaultLoggingTagTypes = 0;

    // Exclude logs by categories and verbosity
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging")
    TArray<FGLSCategoryWithVerbosities> ExcludedLogsByCategory;

    // Exclude logs by verbosity
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Logging")
    TArray<EGLSLogType> ExcludedLogsByVerbosity;
    
    /**
      * Whether to require logs to match all active filter types (strict mode).
      * When true: only logs matching ALL selected categories, tags, objects, etc. will be shown.
      * When false: logs matching ANY selected group will be shown.
      */
    UPROPERTY(EditAnywhere, Config, Category = "Logging")
    bool bStrictFilterMode = false;
    
    // If enabled, copied logs will use the same columns and formatting as displayed in the UI. When disabled, copying will include full detailed log lines (timestamp, frame, category, verbosity, etc.)."
    UPROPERTY(EditAnywhere, Config, Category="Logging|Formatting", DisplayName="Respect UI Format When Copying")
    bool bRespectUIFormatOnCopy = true;

    // If enabled, saved log files will use the same columns and formatting as displayed in the UI. When disabled, the full detailed log lines will be saved regardless of current column visibility."
    UPROPERTY(EditAnywhere, Config, Category="Logging|Formatting", DisplayName="Respect UI Format When Saving to File")
    bool bRespectUIFormatOnSave = false;

    /** Allow GLS session log file to be created in the Builds. */
    UPROPERTY(EditAnywhere, Config, Category = "Logging|File")
    bool bEnableSessionFileLogging = false;

    /** Allow GLS session log file to be created in the Editor. Need to restart the Editor. */
    UPROPERTY(EditAnywhere, Config, Category = "Logging|File", meta = (EditCondition = "bEnableSessionFileLogging"))
    bool bEnableSessionFileLoggingInEditor = false;
    
    /** Optional directory for GLS session log files. If empty, ProjectLogDir/GLS is used. */
    UPROPERTY(EditAnywhere, Config, Category = "Logging|File", meta = (EditCondition = "bEnableSessionFileLogging"))
    FDirectoryPath SessionLogDirectory;

    /** Maximum size of a single session log file in megabytes. 0 means no limit. */
    UPROPERTY(EditAnywhere, Config, Category = "Logging|File", meta = (ClampMin = "0", ClampMax = "1024", EditCondition = "bEnableSessionFileLogging"))
    int32 MaxSessionLogFileSizeMb = 0;

    UPROPERTY(EditAnywhere, Config, Category = "Logging|File", meta = (ClampMin = "0", ClampMax = "1024", EditCondition = "bEnableSessionFileLogging"))
    FGLSLogSettings FormatFileLogSettings;
    
    // Enable layout save system
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Save system")
    bool bEnableLayoutSave = true;

    // Enable saving for custom categories
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Save system", meta = (Bitmask, EditCondition = "bEnableLayoutSave"))
    bool bEnableCustomCategorySave = true;

    // Custom category types to load
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Save system", meta = (Bitmask, BitmaskEnum = "/Script/GLS.EGLSCustomCategoriesTypes", EditCondition = "bEnableCustomCategorySave && bEnableLayoutSave"))
    uint8 CustomCategoriesToLoad = 0;

    // UI scale factor for the editor
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "UI Scaling")
    float UIScaleEditor = 1.0f;

    // UI scale factor for desktop applications
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "UI Scaling")
    float UIScaleDesktop = 1.1f;

    // UI scale factor for console applications
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "UI Scaling")
    float UIScaleConsole = 1.15f;

    // UI scale factor for mobile applications
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "UI Scaling")
    float UIScaleMobile = 1.9f;

    // Allow opening the overlay via input actions in gameplay
    UPROPERTY(Config, EditAnywhere, Category = "Overlay|Input")
    bool bAllowDisplayOverlayByInput = true;

    // Delay before displaying overlay after input is pressed for Desktop
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    float OverlayDisplayDelaySeconds = 0.f;

    // Delay before displaying overlay after input is pressed for Mobile
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    float OverlayDisplayDelayMobileSeconds = 0.f;

    // Delay before displaying overlay after input is pressed for Console
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    float OverlayDisplayDelayConsoleSeconds = 0.f;

    // Input mapping to open the overlay (keyboard, gamepad, etc.) in gameplay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    TArray<FInputActionKeyMapping> OverlayInputMappings;

    // Input mode after input mod after opening the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    EGLSInputModeOverlay InputModeOverlay = EGLSInputModeOverlay::UIOnly;

    // Input mode after hiding the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    EGLSInputModeOverlay InputModeAfterOverlayHide = EGLSInputModeOverlay::GameOnly;

    // Game modes that ignore input to open the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    TSet<TSubclassOf<AGameModeBase>> IgnoredGameModesForOverlay;

    // Levels that ignore input to open the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Input", meta = (EditCondition = "bAllowDisplayOverlayByInput"))
    TSet<TSoftObjectPtr<UWorld>> IgnoredLevelsForOverlay;

    // Display background in the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance")
    bool bShowOverlayBackground = true;

    // Background color for the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (EditCondition = "bShowOverlayBackground", ClampMin = "0.0", ClampMax = "1.0"))
    FLinearColor OverlayBackgroundColor = FLinearColor::Black;

    // Background opacity for the overlay
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (EditCondition = "bShowOverlayBackground", ClampMin = "0.0", ClampMax = "1.0"))
    float OverlayBackgroundOpacity = 0.9f;

    // Blur strength for overlay background
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float OverlayBackgroundBlur = 1.0f;

    // Size for font log entries
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (ClampMin = "1", ClampMax = "100"))
    int32 LogsFontSize = 9;

    // Size for font log category entries
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (ClampMin = "1", ClampMax = "100"))
    int32 CetegoryFontSize = 10;

    // Size for font tab button
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Overlay|Appearance", meta = (ClampMin = "1", ClampMax = "100"))
    int32 TabButtonFontSize = 10;

    // Enabled or disabled Notification system (check update available and display to user)
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Notification")
    bool bEnableNotification = true;

    // Enable notification when a category for filtering becomes available, a green or orange dot appears on the category element and fades out
    UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Notification")
    bool bEnableNotificationEntries = true;
};
