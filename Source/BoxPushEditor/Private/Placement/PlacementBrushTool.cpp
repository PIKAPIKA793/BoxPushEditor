#include "Placement/PlacementBrushTool.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

APlacementBrushTool::APlacementBrushTool(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = true;

    PlacementManager = CreateDefaultSubobject<UPlacementManager>(TEXT("PlacementManager"));

    BrushMode = EPlacementBrushMode::Place;
    CurrentPlacementType = EPlaceMentType::Empty;
    bShowPreview = true;
    PreviewColor = FLinearColor::Blue;
    bIsActive = false;
    // 用一个极端值标记“当前没有预览格子”
    PreviewPosition = FIntPoint(INT32_MIN, INT32_MIN);

    // 默认预览文字，可以在蓝图里覆盖
    PreviewTextMap.Add(EPlaceMentType::PlayerSpawnPoint, TEXT("Player"));
    PreviewTextMap.Add(EPlaceMentType::BoxFinalPoint, TEXT("Goal"));
    PreviewTextMap.Add(EPlaceMentType::Box, TEXT("Box"));
    PreviewTextMap.Add(EPlaceMentType::Portal, TEXT("Portal"));
}

void APlacementBrushTool::BeginPlay()
{
    Super::BeginPlay();
}

void APlacementBrushTool::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bShowPreview || !PlacementManager||!bIsActive)
    {
        return;
    }

    // 没有有效预览格子就不画
    if (PreviewPosition.X == INT32_MIN && PreviewPosition.Y == INT32_MIN)
    {
        return;
    }

    const FIntPoint Pos = PreviewPosition;
    FVector WorldPos = PlacementManager->GridToWorld(Pos);
    WorldPos.Z += 5.0f;

    // 1. 画预览方框
    const float HalfSize = PlacementManager->GridSize * 0.45f;
    const FColor BoxColor = (BrushMode == EPlacementBrushMode::Place)
        ? FColor::Green
        : FColor::Red;

    DrawDebugBox(
        GetWorld(),
        WorldPos,
        FVector(HalfSize, HalfSize, HalfSize),
        BoxColor,
        false,
        0.0f,  
        0,
        2.0f
    );

    // 2. 画预览文字
    const FString Text = GetPreviewText();
    if (!Text.IsEmpty())
    {
        FVector TextLocation = WorldPos;
        TextLocation.Z += PlacementManager->GridSize * 0.6f;

        const FColor TextColor = (BrushMode == EPlacementBrushMode::Place)
            ? FColor::White
            : FColor::Red;

        DrawDebugString(
            GetWorld(),
            TextLocation,
            Text,
            nullptr,
            TextColor,
            0.0f,
            true
        );
    }
}

void APlacementBrushTool::OnMouseClick(FVector HitLocation)
{
    if (!PlacementManager)
    {
        UE_LOG(LogTemp, Error, TEXT("[PlacementBrushTool] OnMouseClick failed: PlacementManager is null"));
        return;
    }

    const FIntPoint GridPos = PlacementManager->WorldToGrid(HitLocation);
    ExecutePlacement(GridPos);
}

void APlacementBrushTool::UpdatePreview(FVector HitLocation)
{
    if (!PlacementManager)
    {
        // 没有 Manager 就直接清空预览
        PreviewPosition = FIntPoint(INT32_MIN, INT32_MIN);
        return;
    }

    const FIntPoint GridPos = PlacementManager->WorldToGrid(HitLocation);
    PreviewPosition = GridPos;
}

void APlacementBrushTool::ToggleBrushMode()
{
    if (BrushMode == EPlacementBrushMode::Place)
    {
        BrushMode = EPlacementBrushMode::Erase;
    }
    else
    {
        BrushMode = EPlacementBrushMode::Place;
    }
}

void APlacementBrushTool::ActivatePlacementBrushTool()
{
    BrushMode = EPlacementBrushMode::Place;
    CurrentPlacementType = EPlaceMentType::Empty;
    bIsActive = true;
}

void APlacementBrushTool::ExecutePlacement(const FIntPoint& Position)
{
    if (!PlacementManager)
    {
        return;
    }

    if (BrushMode == EPlacementBrushMode::Place)
    {
        // 安全保护：Place 模式下不应该放 Empty
        if (CurrentPlacementType == EPlaceMentType::Empty)
        {
            return;
        }

        PlacementManager->SetPlacement(Position, CurrentPlacementType);
    }
    else // Erase
    {
        PlacementManager->ClearPlacement(Position);
    }
}

FString APlacementBrushTool::GetPreviewText() const
{
    if (BrushMode == EPlacementBrushMode::Erase)
    {
        return TEXT("X"); // 擦除模式统一用 X
    }

    const FString* FoundText = PreviewTextMap.Find(CurrentPlacementType);
    if (FoundText)
    {
        return *FoundText;
    }

    // 没有配置映射时，用枚举名兜底
    if (const UEnum* EnumPtr = StaticEnum<EPlaceMentType>())
    {
        return EnumPtr->GetNameStringByValue(static_cast<int64>(CurrentPlacementType));
    }

    return FString();
}