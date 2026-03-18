#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Placement/Placement.h"
#include "PlacementManager.generated.h"

//运行时推箱子关卡中的“放置物”（玩家出生点、终点、箱子、传送门等）管理组件
 
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BOXPUSHEDITOR_API UPlacementManager : public UActorComponent
{
    GENERATED_BODY()

public:
    UPlacementManager(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void BeginPlay() override;

public:
    // 网格大小（世界坐标单位），需要和 GridManager 保持一致 
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Settings")
    float GridSize;

    //放置物类型
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Settings")
    TMap<EPlaceMentType, TSubclassOf<AActor>> PlacementTypeToActorClass;

    // ================== 放置物管理接口 ==================

   // 在指定网格坐标设置放置物（Type 为 Empty 等价于删除该位置放置物）
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    bool SetPlacement(FIntPoint Position, EPlaceMentType Type);

    // 删除指定网格坐标的放置物
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    bool ClearPlacement(FIntPoint Position);

    // 获取指定网格坐标的放置物类型（不存在则返回 Empty）
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    EPlaceMentType GetPlacementType(FIntPoint Position) const;

    //指定网格坐标是否有放置物 
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    bool HasPlacement(FIntPoint Position) const;

    // 清空所有放置物（数据和已生成的 Actor 一并清理）
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    void ClearAll();

    // 获取当前所有放置物数据（用于存档）
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    TArray<FPlacement> GetAllPlacements() const;

    // ================== 网格 / 世界坐标转换 ==================

    // 网格坐标 -> 世界坐标；
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    FVector GridToWorld(FIntPoint GridPosition) const;

    //世界坐标 -> 网格坐标；
    UFUNCTION(BlueprintCallable, Category = "Placement Manager")
    FIntPoint WorldToGrid(FVector WorldPosition) const;

    // 统计当前关卡中玩家出生点数量
    UFUNCTION(BlueprintCallable, Category = "Placement")
    int32 GetPlayerSpawnCount() const;

    // 判断是否还能再放一个玩家出生点
    UFUNCTION(BlueprintCallable, Category = "Placement")
    bool CanPlaceAnotherPlayerSpawn(int32 MaxCount = 1) const;

private:
    // 放置物数据：网格坐标 -> 放置物信息 
    UPROPERTY()
    TMap<FIntPoint, FPlacement> PlacementMap;

    // 已在世界中生成的放置物 Actors
    UPROPERTY()
    TMap<FIntPoint, TObjectPtr<AActor>> SpawnedActors;

    // 在指定网格坐标生成对应类型的放置物 Actor
    AActor* SpawnPlacementActor(FIntPoint Position, EPlaceMentType Type);

    //销毁指定网格坐标对应的放置物 Actor
    void DestroyPlacementActor(FIntPoint Position);

    // 获取放置物类型对应的 Actor 类
    TSubclassOf<AActor> GetActorClass(EPlaceMentType Type) const;
};