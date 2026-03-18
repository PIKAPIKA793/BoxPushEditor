#include "Editor/BoxPushEditorSubsystem.h"
#include "LevelData/LevelDataManager.h"
#include "Grid/GridBrushTool.h"
#include "Placement/PlacementBrushTool.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Engine/World.h"

void UBoxPushEditorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 创建关卡数据管理器
    LevelDataManager = NewObject<ULevelDataManager>(this);

    UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] initialize succcess!"));
}

void UBoxPushEditorSubsystem::Deinitialize()
{
    LevelDataManager = nullptr;
    CachedGridBrushTool = nullptr;  // 清理缓存
    CachedPlacementBrushTool = nullptr;
    PlaySequence.Empty();
    LoadedPlayLevels.Empty();

    Super::Deinitialize();
}

UBoxPushEditorSubsystem* UBoxPushEditorSubsystem::Get(const UObject* WorldContextObject)
{
    if (!WorldContextObject) return nullptr;

    UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
    if (!World) return nullptr;

    UGameInstance* GI = World->GetGameInstance();
    return GI ? GI->GetSubsystem<UBoxPushEditorSubsystem>() : nullptr;
}

// ========== 关卡数据管理 ==========
void UBoxPushEditorSubsystem::CreateNewLevel(const FString& LevelName, const int32& TerrainWidth, const int32& TerrainHeight)
{
    CurrentLevelData = FLevelData();
    CurrentLevelData.LevelName = LevelName;
    bHasUnsavedChanges = true;

    APlacementBrushTool* PlacementBrush = GetPlacementBrushTool();
    PlacementBrush->PlacementManager->ClearAll();

    // 使用GridBrushTool绘制地形
    AGridBrushTool* BrushTool = GetGridBrushTool();
    if (BrushTool)
    {
        BrushTool->GenerateInitialTerrain(TerrainWidth, TerrainHeight);
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] Initial terrain generated (%dx%d)"), TerrainWidth, TerrainHeight);
        //创建后立即保存
        SaveCurrentLevel();
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[BoxPushEditorSubsystem] GridBrushTool not found in scene!"));
    }



    UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem]create new level: %s"), *CurrentLevelData.LevelName);
}

bool UBoxPushEditorSubsystem::LoadLevel(const FString& LevelName)
{
    if (!LevelDataManager) return false;

    FLevelData LoadedData;
    if (LevelDataManager->LoadFromFile(LevelName, LoadedData))
    {
        CurrentLevelData = LoadedData;
        bHasUnsavedChanges = false;
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] load level success: %s"), *LevelName);
        //数据恢复到gridManager
        AGridBrushTool* BrushTool = GetGridBrushTool();
        APlacementBrushTool* PlacementBrush = GetPlacementBrushTool();
        if (!BrushTool || !BrushTool->GridManager)
        {
            UE_LOG(LogTemp, Error, TEXT("[BoxPushEditorSubsystem] LoadLevel: GridBrushTool or GridManager is null"));
        }
        else
        {
            LevelDataManager->RestoreToManagers(
                LoadedData,
                BrushTool->GridManager,
                PlacementBrush ? PlacementBrush->PlacementManager : nullptr
            );
        }
        OnLevelListChanged.Broadcast();
        const FString Msg = TEXT("加载关卡："+CurrentLevelData.LevelName);
        OnEditorNotifyMessage.Broadcast(FText::FromString(Msg));
        return true;
    }

    UE_LOG(LogTemp, Warning, TEXT("[BoxPushEditorSubsystem] load level failed: %s"), *LevelName);
    return false;
}

bool UBoxPushEditorSubsystem::SaveCurrentLevel()
{
    if (!LevelDataManager) return false;

    if (CurrentLevelData.LevelName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[BoxPushEditorSubsystem] save fail,level name is null"));
        return false;
    }
    //从创建结构获取数据并保存
    AGridBrushTool* GridBrush = GetGridBrushTool();
    APlacementBrushTool* PlacementBrush = GetPlacementBrushTool();
    if (!GridBrush || !GridBrush->GridManager)
    {
        UE_LOG(LogTemp, Error, TEXT("[BoxPushEditorSubsystem] SaveCurrentLevel failed: GridBrushTool or GridManager is null"));
        return false;
    }

    // Grid + Placement 一次性提取
    FLevelData NewData = LevelDataManager->ExtractFromManagers(
        GridBrush->GridManager,
        PlacementBrush ? PlacementBrush->PlacementManager : nullptr,
        CurrentLevelData.LevelName
    );

    NewData.Author = FPlatformProcess::UserName();
    NewData.CreationDate = FDateTime::Now();
    CurrentLevelData =NewData;
    if (LevelDataManager->SaveToFile(CurrentLevelData, CurrentLevelData.LevelName))
    {
        const FString Msg = TEXT("保存当前关卡成功！");
        bHasUnsavedChanges = false;
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] save level success: %s"), *CurrentLevelData.LevelName);
        OnLevelListChanged.Broadcast();
        OnEditorNotifyMessage.Broadcast(FText::FromString(Msg));
        return true;
    }

    return false;
}

void UBoxPushEditorSubsystem::SetCurrentLevelData(const FLevelData& Data)
{
    CurrentLevelData = Data;
    bHasUnsavedChanges = true;
}

// ========== 游玩序列管理 ==========

void UBoxPushEditorSubsystem::AddToPlaySequence(const FString& LevelName)
{
    if (!PlaySequence.Contains(LevelName))
    {
        PlaySequence.Add(LevelName);
    }
}

void UBoxPushEditorSubsystem::RemoveFromPlaySequence(const FString& LevelName)
{
    PlaySequence.Remove(LevelName);
}

// ========== 模式切换 ==========

void UBoxPushEditorSubsystem::StartPlayTest()
{
    //if (PlaySequence.Num() == 0)
    //{
    //    UE_LOG(LogTemp, Warning, TEXT("[BoxPushEditorSubsystem] play list is null"));
    //    return;
    //}

    //// 预加载所有游玩关卡
    //LoadedPlayLevels.Empty();
    //for (const FString& LevelName : PlaySequence)
    //{
    //    FLevelData Data;
    //    if (LevelDataManager && LevelDataManager->LoadFromFile(LevelName, Data))
    //    {
    //        LoadedPlayLevels.Add(Data);
    //    }
    //}

    //if (LoadedPlayLevels.Num() == 0)
    //{
    //    UE_LOG(LogTemp, Error, TEXT("[BoxPushEditorSubsystem] none usable leve"));
    //    return;
    //}
    // 检查是否有玩家出生点
    SaveCurrentLevel();
    bool bHasPlayerSpawn = false;
    for (const FSerializedPlacement& Placement : CurrentLevelData.Placements)
    {
        if (Placement.PlacementType == static_cast<int32>(EPlaceMentType::PlayerSpawnPoint))
        {
            bHasPlayerSpawn = true;
            break;
        }
    }

    if (!bHasPlayerSpawn)
    {
        UE_LOG(LogTemp, Error, TEXT("[BoxPushEditorSubsystem] StartPlayTest: No PlayerSpawnPoint in current level, cannot start play test."));
        if (GEngine)
        {
            const FString Msg = TEXT("当前关卡没有玩家出生点，无法开始测试！");
            GEngine->AddOnScreenDebugMessage(
                -1, 3.0f, FColor::Red,
                Msg
            );
            OnEditorNotifyMessage.Broadcast(FText::FromString(Msg));
        }
        return;
    }
    CurrentMode = EEditorMode::Play;
    //CurrentPlayingIndex = 0;
    // 切换到游玩地图
    UGameplayStatics::OpenLevel(this, FName(*PlayMapPath));

    UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] start play test，level num: %d "), LoadedPlayLevels.Num());
}

void UBoxPushEditorSubsystem::EndPlayTest()
{
    CurrentMode = EEditorMode::Edit;
    //CurrentPlayingIndex = -1;
    //LoadedPlayLevels.Empty();

    // 切换回编辑地图
    UGameplayStatics::OpenLevel(this, FName(*EditorMapPath));
    UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] end play test"));
}

// ========== 游玩状态 ==========

FLevelData UBoxPushEditorSubsystem::GetCurrentPlayingLevelData() const
{
    if (CurrentPlayingIndex >= 0 && CurrentPlayingIndex < LoadedPlayLevels.Num())
    {
        return LoadedPlayLevels[CurrentPlayingIndex];
    }
    return FLevelData();
}

bool UBoxPushEditorSubsystem::AdvanceToNextLevel()
{
    if (HasNextLevel())
    {
        CurrentPlayingIndex++;
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] start next level: %d "), CurrentPlayingIndex + 1);
        return true;
    }
    return false;
}

void UBoxPushEditorSubsystem::RestartCurrentLevel()
{
    UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] restart current level"));
    // 实际重置逻辑由 GameMode 或 GridManager 处理
}

bool UBoxPushEditorSubsystem::HasNextLevel() const
{
    return CurrentPlayingIndex < LoadedPlayLevels.Num() - 1;
}

AGridBrushTool* UBoxPushEditorSubsystem::GetGridBrushTool()
{
    // 如果缓存失效，重新查找
    if (!CachedGridBrushTool || !IsValid(CachedGridBrushTool))
    {
        UWorld* World = GetWorld();
        if (World)
        {
            for (TActorIterator<AGridBrushTool> It(World); It; ++It)
            {
                CachedGridBrushTool = *It;
                break;
            }
        }
    }

    return CachedGridBrushTool;
}
void UBoxPushEditorSubsystem::RegisterGridBrushTool(AGridBrushTool* BrushTool)
{
    if (BrushTool && IsValid(BrushTool))
    {
        CachedGridBrushTool = BrushTool;
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] GridBrushTool registered: %s"), *BrushTool->GetName());
    }
}

APlacementBrushTool* UBoxPushEditorSubsystem::GetPlacementBrushTool()
{
    if (!CachedPlacementBrushTool || !IsValid(CachedPlacementBrushTool))
    {
        UWorld* World = GetWorld();
        if (World)
        {
            for (TActorIterator<APlacementBrushTool> It(World); It; ++It)
            {
                CachedPlacementBrushTool = *It;
                break;
            }
        }
    }

    return CachedPlacementBrushTool;
}

void UBoxPushEditorSubsystem::RegisterPlacementBrushTool(APlacementBrushTool* BrushTool)
{
    if (BrushTool && IsValid(BrushTool))
    {
        CachedPlacementBrushTool = BrushTool;
        UE_LOG(LogTemp, Log, TEXT("[BoxPushEditorSubsystem] PlacementBrushTool registered: %s"), *BrushTool->GetName());
    }
}

int32 UBoxPushEditorSubsystem::GetCurrentPlayerSpawnCount()
{
    // 1. 从当前编辑地图获取 PlacementBrushTool
    APlacementBrushTool* PlacementBrush = GetPlacementBrushTool();
    if (!PlacementBrush || !PlacementBrush->PlacementManager)
    {
        UE_LOG(LogTemp, Warning, TEXT("[BoxPushEditorSubsystem] GetCurrentPlayerSpawnCount: PlacementBrushTool or PlacementManager is null"));
        return 0;
    }

    // 2. 直接委托给 PlacementManager
    return PlacementBrush->PlacementManager->GetPlayerSpawnCount();

}

