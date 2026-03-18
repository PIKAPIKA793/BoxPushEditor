#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Grid/Grid.h"
#include "GridManager.generated.h"

//网格管理器，负责网格基本操作及网格数据管理
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOXPUSHEDITOR_API UGridManager : public UActorComponent
{
	GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
public:
    UGridManager(const FObjectInitializer& ObjectInitializer);

    // 网格尺寸（世界单位）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid Settings")
    float GridSize;

    // 网格类型到蓝图类的映射
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid Settings")
    TMap<EGridType, TSubclassOf<AActor>> GridTypeToActorClass;

    //设置指定位置的网格
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    bool SetGrid(FIntPoint Position, EGridType Type);

    //清除指定位置的网格
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    bool ClearGrid(FIntPoint Position);

    //获取指定位置的网格类型
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    EGridType GetGridType(FIntPoint Position) const;

    //检查指定位置是否有网格
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    bool HasGrid(FIntPoint Position) const;

    //清除所有网格
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    void ClearAll();

    //获取所有网格数据(用在保存关卡)
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    TArray<FGrid> GetAllGrids() const;

    //  坐标转换

    //网格→世界
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    FVector GridToWorld(FIntPoint GridPosition) const;

    //世界→网格
    UFUNCTION(BlueprintCallable, Category = "Grid Manager")
    FIntPoint WorldToGrid(FVector WorldPosition) const;

private:
    // 网格数据存储：位置 → 网格
    UPROPERTY()
    TMap<FIntPoint, FGrid> GridMap;

    // 生成的Actor引用：位置 → Actor
    UPROPERTY()
    TMap<FIntPoint, TObjectPtr<AActor>> SpawnedActors;

    //生成网格对应Actor
    AActor* SpawnGridActor(FIntPoint Position, EGridType Type);

    //摧毁指定位置Actor
    void DestroyGridActor(FIntPoint Position);

    //获取网格类型对应蓝图类
    TSubclassOf<AActor> GetActorClass(EGridType Type) const;
};