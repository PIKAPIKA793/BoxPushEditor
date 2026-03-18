// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Placement.generated.h"

//放置物类型枚举
UENUM(BlueprintType)
enum class EPlaceMentType : uint8
{
    Empty                   UMETA(DisplayName = "Empty"),
    PlayerSpawnPoint       UMETA(DisplayName = "PlayerSpawnPoint "),       // 玩家出生点
    BoxFinalPoint       UMETA(DisplayName = "BoxFinalPoint"),       // 盒子终点
    Box    UMETA(DisplayName = "Box"),    // 盒子
    Portal    UMETA(DisplayName = "Portal"),    // 传送门
};


//放置物数据结构 存储单个放置物的位置和类型信息
USTRUCT(BlueprintType)
struct BOXPUSHEDITOR_API FPlacement
{
    GENERATED_BODY()
    // 放置物位置（网格坐标系）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    FIntPoint Position;

    // 放置物类型
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    EPlaceMentType PlacementType;

    FPlacement()
        : Position(FIntPoint::ZeroValue)
        , PlacementType(EPlaceMentType::Empty)
    {
    }

    FPlacement(FIntPoint InPos, EPlaceMentType InPlacementType)
        : Position(InPos)
        , PlacementType(InPlacementType)
    {
    }

    // 重载运算符，方便比较
    bool operator==(const  FPlacement& Other) const
    {
        return Position == Other.Position;
    }

};
