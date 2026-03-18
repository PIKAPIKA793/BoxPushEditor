// Fill out your copyright notice in the Description page of Project Settings.


#include "Grid/GridBrushTool.h"
#include "DrawDebugHelpers.h"

//构造函数
AGridBrushTool::AGridBrushTool(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)  
{
    PrimaryActorTick.bCanEverTick = true;

    // 创建GridManager子对象
    GridManager = CreateDefaultSubobject<UGridManager>(TEXT("GridManager"));

    // 默认配置
    BrushMode = EBrushMode::Paint;
    CurrentGridType = EGridType::Floor;
    BrushShape = EBrushShape::Single;
    bShowPreview = true;
    bIsActive = false;
    PreviewColor = FLinearColor::Green;
    LastPaintedPosition = FIntPoint(-99999, -99999);
    ContinuousPaintInterval = 0.05f; 
    bIsContinuousPainting = false;
    LastPaintTime = 0.0f;
}


void AGridBrushTool::BeginPlay()
{
    Super::BeginPlay();
}

void AGridBrushTool::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    //没激活直接不执行
    if (!bIsActive) {
        return;
    }
    // 实时显示预览
    if (bShowPreview && PreviewPositions.Num() > 0)
    {
        for (const FIntPoint& Pos : PreviewPositions)
        {
            FVector WorldPos = GridManager->GridToWorld(Pos);
            WorldPos.Z += 5.0f; // 抬高避免Z-fighting

            FColor Color;
            if (BrushMode == EBrushMode::Paint) {
                Color= (CurrentGridType == EGridType::Floor) ?
                    FColor::Green : FColor::Yellow;
            }
            else {
                Color =FColor::Red;
            }
            DrawDebugBox(
                GetWorld(),
                WorldPos,
                FVector(GridManager->GridSize * 0.45f),
                Color,
                false,
                0.1f,
                0,
                3.0f
            );
        }
    }

    // 长按绘制处理
    if (bIsContinuousPainting)
    {
        float CurrentTime = GetWorld()->GetTimeSeconds();

        // 按间隔执行
        if (CurrentTime - LastPaintTime >= ContinuousPaintInterval)
        {
            // 通过预览位置获取当前鼠标位置
            if (PreviewPositions.Num() > 0)
            {
                FIntPoint CurrentCenter = PreviewPositions[PreviewPositions.Num() / 2];

                // 如果位置变化了，才重新绘制
                if (CurrentCenter != LastPaintedPosition)
                {
                    ExecutePaint(PreviewPositions);
                    LastPaintedPosition = CurrentCenter;
                }
            }

            LastPaintTime = CurrentTime;
        }
    }
}

void AGridBrushTool::OnMouseClick(FVector HitLocation)
{
    if (!GridManager)
    {
        UE_LOG(LogTemp, Error, TEXT(" GridManager is null!"));
        return;
    }

    FIntPoint GridPos = GridManager->WorldToGrid(HitLocation);
    TArray<FIntPoint> Positions = GetBrushPositions(GridPos);

    ExecutePaint(Positions);
    LastPaintedPosition = GridPos; // 记录位置
}


void AGridBrushTool::UpdatePreview(FVector HitLocation)
{
    if (!GridManager || !bShowPreview)
    {
        return;
    }

    FIntPoint GridPos = GridManager->WorldToGrid(HitLocation);
    PreviewPositions = GetBrushPositions(GridPos);
}
//获取笔刷影响的所有网格坐标
TArray<FIntPoint> AGridBrushTool::GetBrushPositions(FIntPoint CenterPosition) const
{
    TArray<FIntPoint> Positions;
    int32 Size = GetBrushSize();

    if (Size == 1)
    {
        // 只有中心点
        Positions.Add(CenterPosition);
        return Positions;
    }

    if (Size % 2 == 0)
    {
        // 偶数尺寸，以点击位置作为左下角
        for (int32 X = 0; X < Size; ++X)
        {
            for (int32 Y = 0; Y < Size; ++Y)
            {
                Positions.Add(CenterPosition + FIntPoint(X, Y));
            }
        }
    }
    else
    {
        // 奇数尺寸，以点击位置作为中心
        int32 Radius = Size / 2;
        for (int32 X = -Radius; X <= Radius; ++X)
        {
            for (int32 Y = -Radius; Y <= Radius; ++Y)
            {
                Positions.Add(CenterPosition + FIntPoint(X, Y));
            }
        }
    }

    return Positions;
}

int32 AGridBrushTool::GetBrushSize() const
{
    switch (BrushShape)
    {
    case EBrushShape::Single: return 1;  // 1x1
    case EBrushShape::Small:  return 2;  // 2x2
    case EBrushShape::Large:  return 3;  // 3x3
    default: return 1;
    }
}

void AGridBrushTool::ToggleBrushMode()
{
    BrushMode = (BrushMode == EBrushMode::Paint) ?
        EBrushMode::Erase : EBrushMode::Paint;

}

void AGridBrushTool::ExecutePaint(const TArray<FIntPoint>& Positions)
{
    if (!GridManager)
    {
        return;
    }

    for (const FIntPoint& Pos : Positions)
    {
        if (BrushMode == EBrushMode::Paint)
        {
            GridManager->SetGrid(Pos, CurrentGridType);
        }
        else // Erase
        {
            GridManager->ClearGrid(Pos);
        }
    }
}

void AGridBrushTool::StartContinuousPaint()
{
    bIsContinuousPainting = true;
    LastPaintTime = 0.0f; // 立即执行第一次
    LastPaintedPosition = FIntPoint(-99999, -99999);

    UE_LOG(LogTemp, Log, TEXT("Continuous Paint Started"));
}

void AGridBrushTool::StopContinuousPaint()
{
    bIsContinuousPainting = false;

    UE_LOG(LogTemp, Log, TEXT(" Continuous Paint Stopped"));
}

void AGridBrushTool::BiggerBrush()
{

    int32 CurrentValue = static_cast<int32>(BrushShape);

    if (CurrentValue <2)
    {
        BrushShape = static_cast<EBrushShape>(CurrentValue + 1);
    }
}

void AGridBrushTool::SmallerBrush()
{
    int32 CurrentValue = static_cast<int32>(BrushShape);
    if (CurrentValue > 0)
    {
        BrushShape = static_cast<EBrushShape>(CurrentValue - 1);
    }
}


void AGridBrushTool::ClearAllGrids()
{
    if (!GridManager)
    {
        UE_LOG(LogTemp, Error, TEXT("GridManager is null!"));
        return;
    }

    GridManager->ClearAll();
}

void AGridBrushTool::ActivateGridBrushTool()
{
    BrushMode = EBrushMode::Paint;
    CurrentGridType = EGridType::Floor;
    BrushShape = EBrushShape::Single;
    bIsContinuousPainting = false;
    bIsActive = true;
}

void AGridBrushTool::GenerateInitialTerrain(int32 Width, int32 Height)
{
    if (!GridManager)
    {
        UE_LOG(LogTemp, Error, TEXT("GridManager is null!"));
        return;
    }

    if (Width <= 0 || Height <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Invalid dimensions: %dx%d"), Width, Height);
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("Generating %dx%d terrain centered at origin..."), Width, Height);

    // 1. 先清除所有现有网格
    ClearAllGrids();

    // 2. 计算起始坐标（以原点为中心）
    int32 StartX = -Width / 2;
    int32 StartY = -Height / 2;
    int32 EndX = StartX + Width;
    int32 EndY = StartY + Height;

    for (int32 X = StartX; X < EndX; ++X)
    {
        for (int32 Y = StartY; Y < EndY; ++Y)
        {
            FIntPoint Position(X, Y);
            GridManager->SetGrid(Position, EGridType::Floor);
        }
    }

    // 3. 在四周添加障碍物边框（比地面多一圈）
    // 上边界
    for (int32 X = StartX - 1; X <= EndX; ++X)
    {
        GridManager->SetGrid(FIntPoint(X, StartY - 1), EGridType::Obstacle);
    }

    // 下边界
    for (int32 X = StartX - 1; X <= EndX; ++X)
    {
        GridManager->SetGrid(FIntPoint(X, EndY), EGridType::Obstacle);
    }

    // 左边界
    for (int32 Y = StartY; Y < EndY; ++Y)
    {
        GridManager->SetGrid(FIntPoint(StartX - 1, Y), EGridType::Obstacle);
    }

    // 右边界
    for (int32 Y = StartY; Y < EndY; ++Y)
    {
        GridManager->SetGrid(FIntPoint(EndX, Y), EGridType::Obstacle);
    }

}
