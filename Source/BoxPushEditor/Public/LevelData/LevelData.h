#pragma once

#include "CoreMinimal.h"
#include "Placement/Placement.h"
#include "Grid/Grid.h"  
#include "LevelData.generated.h"

//序列化网格数据
USTRUCT(BlueprintType)
struct BOXPUSHEDITOR_API FSerializedGrid  
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FIntPoint Position;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 GridType;  // 存储为 int32，方便序列化

    FSerializedGrid()
        : Position(FIntPoint::ZeroValue)
        , GridType(0)
    {
    }

    // 转换方法
    static FSerializedGrid FromGrid(const FGrid& Grid)
    {
        FSerializedGrid SerializedGrid;
        SerializedGrid.Position = Grid.Position;
        SerializedGrid.GridType = static_cast<int32>(Grid.GridType);
        return SerializedGrid;
    }

    FGrid ToGrid() const
    {
        FGrid Grid;
        Grid.Position = Position;
        Grid.GridType = static_cast<EGridType>(GridType);
        return Grid;
    }
};

// 用于把 FPlacement 存进关卡数据

USTRUCT(BlueprintType)
struct BOXPUSHEDITOR_API FSerializedPlacement
{
    GENERATED_BODY()

    // 放置物在网格中的坐标
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FIntPoint Position;

    // 放置物类型（用 int32 存 EPlaceMentType）
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 PlacementType;

    FSerializedPlacement()
        : Position(FIntPoint::ZeroValue)
        , PlacementType(static_cast<int32>(EPlaceMentType::Empty))
    {
    }


    static FSerializedPlacement FromPlacement(const FPlacement& Placement)
    {
        FSerializedPlacement Serialized;
        Serialized.Position = Placement.Position;
        Serialized.PlacementType = static_cast<int32>(Placement.PlacementType);
        return Serialized;
    }


    FPlacement ToPlacement() const
    {
        FPlacement Placement;
        Placement.Position = Position;
        Placement.PlacementType = static_cast<EPlaceMentType>(PlacementType);
        return Placement;
    }
};

//关卡数据
USTRUCT(BlueprintType)
struct BOXPUSHEDITOR_API FLevelData 
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Info")
    FString LevelName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Info")
    FString Author;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Info")
    FDateTime CreationDate;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid Data")
    TArray<FSerializedGrid> Grids;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid Data")
    float GridSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Data")
    TArray<FSerializedPlacement> Placements;

    FLevelData()
        : LevelName(TEXT(""))
        , Author(TEXT("Unknown"))
        , GridSize(100.0f)
    {
    }

    // 数据验证
    bool IsValid() const
    {
        return !LevelName.IsEmpty();
    }

    int32 GetGridCount() const
    {
        return Grids.Num();
    }

    void ClearGrids()
    {
        Grids.Empty();
    }
    void ClearPlacements()
    {
        Placements.Empty();
    }
};