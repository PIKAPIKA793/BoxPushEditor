#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LevelData/LevelData.h"
#include "UObject/ScriptMacros.h" 
#include "BoxPushEditorSubsystem.generated.h"

class ULevelDataManager;
class UGridManager;
class AGridBrushTool;
class APlacementBrushTool;
//列表刷新委托
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLevelListChanged);
// 带文本参数的动态多播委托：FText Message
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEditorNotifyMessage, FText, Message);

// 编辑器模式枚举
UENUM(BlueprintType)
enum class EEditorMode : uint8
{
    Edit    UMETA(DisplayName = "编辑模式"),
    Play    UMETA(DisplayName = "游玩模式")
};

// 编辑器工具模式枚举
UENUM(BlueprintType)
enum class EEditorToolMode : uint8
{
    Brush    UMETA(DisplayName = "笔刷工具"),
    Place   UMETA(DisplayName = "放置工具")
};



//推箱子编辑器核心子系统，负责管理编辑状态、关卡序列以及模式切换
UCLASS()
class BOXPUSHEDITOR_API UBoxPushEditorSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return true; }
    //=========== 消息通知
    //    // 供蓝图绑定的消息事件
    UPROPERTY(BlueprintAssignable, Category = "BoxPushEditor|Events")
    FOnEditorNotifyMessage OnEditorNotifyMessage;
    // ========== 访问编辑器
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor", meta = (WorldContext = "WorldContextObject"))
    static UBoxPushEditorSubsystem* Get(const UObject* WorldContextObject);

    // ========== 关卡数据管理
     // UI 查询：当前关卡中玩家出生点数量
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|UI")
    int32 GetCurrentPlayerSpawnCount();

    //获取关卡数据管理器
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor")
    ULevelDataManager* GetLevelDataManager() const { return LevelDataManager; }

    //创建新关卡并设为当前编辑关卡 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Level")
    void CreateNewLevel(const FString& LevelName, const int32& TerrainWidth, const int32& TerrainHeight);

    //加载关卡到当前编辑 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Level")
    bool LoadLevel(const FString& LevelName);

    //保存当前关卡 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Level")
    bool SaveCurrentLevel();

    //获取当前编辑的关卡数据 
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Level")
    FLevelData GetCurrentLevelData() const { return CurrentLevelData; }

    //设置当前关卡数据（用于GridManager同步） 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Level")
    void SetCurrentLevelData(const FLevelData& Data);

    //获取当前关卡名称 
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Level")
    FString GetCurrentLevelName() const { return CurrentLevelData.LevelName; }

    //是否有未保存的修改 
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Level")
    bool HasUnsavedChanges() const { return bHasUnsavedChanges; }

    //标记当前关卡已被修改 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Level")
    void MarkLevelDirty() { bHasUnsavedChanges = true; }

    // ========== 游玩序列管理

    //添加关卡到游玩序列 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|PlaySequence")
    void AddToPlaySequence(const FString& LevelName);

    // 从游玩序列移除 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|PlaySequence")
    void RemoveFromPlaySequence(const FString& LevelName);

    //清空游玩序列 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|PlaySequence")
    void ClearPlaySequence() { PlaySequence.Empty(); }

    //获取游玩序列 
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|PlaySequence")
    TArray<FString> GetPlaySequence() const { return PlaySequence; }

    // 设置游玩序列 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|PlaySequence")
    void SetPlaySequence(const TArray<FString>& InSequence) { PlaySequence = InSequence; }

    // ========== 模式切换

    //获取当前模式 
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Mode")
    EEditorMode GetCurrentMode() const { return CurrentMode; }

    //开始游玩测试 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Mode")
    void StartPlayTest();

    // 结束游玩测试，返回编辑模式
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Mode")
    void EndPlayTest();

    // ========== 游玩状态

    //获取当前游玩的关卡索引
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Play")
    int32 GetCurrentPlayingIndex() const { return CurrentPlayingIndex; }

    //获取当前游玩的关卡数据
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Play")
    FLevelData GetCurrentPlayingLevelData() const;

    //进入下一关 
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Play")
    bool AdvanceToNextLevel();

    // 重玩当前关
    UFUNCTION(BlueprintCallable, Category = "BoxPushEditor|Play")
    void RestartCurrentLevel();

    //是否还有下一关
    UFUNCTION(BlueprintPure, Category = "BoxPushEditor|Play")
    bool HasNextLevel() const;
    //允许外部设置GridBrushTool引用
    UFUNCTION(BlueprintCallable, Category = "Editor")
    void RegisterGridBrushTool(AGridBrushTool* BrushTool);
    //允许外部设置PlaceBrushTool引用
    UFUNCTION(BlueprintCallable, Category = "Editor")
    void RegisterPlacementBrushTool(APlacementBrushTool* BrushTool);

    //======文件相关
    UPROPERTY(BlueprintAssignable, Category = "BoxPushEditor|Events")
    FOnLevelListChanged OnLevelListChanged;

private:
    // 关卡数据管理器
    UPROPERTY()
    TObjectPtr<ULevelDataManager> LevelDataManager;
    // GridBrushTool
    UPROPERTY()
    TObjectPtr<AGridBrushTool> CachedGridBrushTool;
    UPROPERTY()
    TObjectPtr<APlacementBrushTool>  CachedPlacementBrushTool;

    /** 获取或查找 GridBrushTool */
    AGridBrushTool* GetGridBrushTool();

    APlacementBrushTool* GetPlacementBrushTool();


    // 当前编辑的关卡数据
    FLevelData CurrentLevelData;

    // 是否有未保存修改
    bool bHasUnsavedChanges = false;

    // 游玩序列
    TArray<FString> PlaySequence;

    // 预加载的游玩关卡数据
    TArray<FLevelData> LoadedPlayLevels;

    // 当前游玩索引
    int32 CurrentPlayingIndex = -1;

    // 当前模式
    EEditorMode CurrentMode = EEditorMode::Edit;
    // 当前模式
    EEditorToolMode CurrentToolMode = EEditorToolMode::Brush;

    // 地图路径
    FString EditorMapPath = TEXT("/Game/Editor/Test/BoxPushEditorMap");
    FString PlayMapPath = TEXT("/Game/Editor/Play/BoxPushPlayTestMap");
};