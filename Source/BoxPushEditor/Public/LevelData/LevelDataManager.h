#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "LevelData.h"
#include "LevelDataManager.generated.h"
//预声明
class UGridManager;
class UPlacementManager;
//关卡数据管理器，主要负责关卡数据存取
UCLASS(BlueprintType, Blueprintable)
class BOXPUSHEDITOR_API ULevelDataManager : public UObject
{
    GENERATED_BODY()

public:
    //数据转换
   
    //从 GridManager 提取关卡数据
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    static FLevelData ExtractFromGridManager(UGridManager* Manager, const FString& LevelName);

    //将数据恢复到GridManager
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    static bool RestoreToGridManager(const FLevelData& Data, UGridManager* Manager);

    /** 从 GridManager + PlacementManager 一次性提取全部关卡数据 */
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    FLevelData ExtractFromManagers(UGridManager* GridManager,
        UPlacementManager* PlacementManager,
        const FString& LevelName);

    /** 将 LevelData 同时还原到 GridManager + PlacementManager */
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    bool RestoreToManagers(const FLevelData& Data,
        UGridManager* GridManager,
        UPlacementManager* PlacementManager);

    //文件操作
    
    //保存关卡数据到文件
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    bool SaveToFile(const FLevelData& Data, const FString& FileName);

    //从文件读取关卡数据
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    bool LoadFromFile(const FString& FileName, FLevelData& OutData);

    //获取所有已保存的关卡文件列表
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    TArray<FString> GetSavedLevels() const;

    //删除指定关卡文件
    UFUNCTION(BlueprintCallable, Category = "Level Data")
    bool DeleteLevel(const FString& FileName);

    //检查关卡文件是否存在
    UFUNCTION(BlueprintPure, Category = "Level Data")
    bool LevelExists(const FString& FileName) const;

    //工具方法
    
    //获取关卡文件保存目录
    UFUNCTION(BlueprintPure, Category = "Level Data")
    static FString GetLevelSaveDirectory();

    //获取关卡文件的完整保存你路径
    UFUNCTION(BlueprintPure, Category = "Level Data")
    static FString GetLevelFilePath(const FString& FileName);

    //验证关卡名称是否合法
    UFUNCTION(BlueprintPure, Category = "Level Data")
    static bool IsValidLevelName(const FString& LevelName);
    //填充 Placement 数据到已有的 LevelData 中
    void FillPlacementsFromManager(UPlacementManager* PlacementManager, FLevelData& InOutData);

    //将 LevelData 中的 Placement 数据还原到 PlacementManager
    bool RestorePlacementsToManager(const FLevelData& Data, UPlacementManager* PlacementManager);

private:
    //文件格式
    static const FString LevelFileExtension;
    //文件保存目录
    static const FString LevelSaveFolder;
};