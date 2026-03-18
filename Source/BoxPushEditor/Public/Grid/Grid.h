// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "CoreMinimal.h"
#include "Grid.generated.h"
//网格类型枚举
UENUM(BlueprintType)
enum class EGridType : uint8
{
    Empty       UMETA(DisplayName = "Empty"),       // 空白
    Floor       UMETA(DisplayName = "Floor"),       // 地板
    Obstacle    UMETA(DisplayName = "Obstacle"),    // 障碍物
};


//网格数据结构 存储单个网格的位置和类型信息
USTRUCT(BlueprintType)
struct BOXPUSHEDITOR_API FGrid
{
    GENERATED_BODY()
    // 网格位置（网格坐标系）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    FIntPoint Position;

    // 网格类型
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
    EGridType GridType;

    FGrid()
        : Position(FIntPoint::ZeroValue)
        , GridType(EGridType::Empty)
    {
    }

    FGrid(FIntPoint InPosition, EGridType InGridType)
        : Position(InPosition)
        , GridType(InGridType)
    {
    }

    // 重载运算符，方便比较
    bool operator==(const FGrid& Other) const
    {
        return Position == Other.Position;
    }
};

// 为FIntPoint添加Hash函数，使其可以作为TMap的Key
FORCEINLINE uint32 GetTypeHash(const FIntPoint& Point)
{
    return HashCombine(GetTypeHash(Point.X), GetTypeHash(Point.Y));
}