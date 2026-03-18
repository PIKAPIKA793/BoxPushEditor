#include "Placement/PlacementManager.h"
#include "Engine/World.h"

UPlacementManager::UPlacementManager(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryComponentTick.bCanEverTick = false;

    // 默认网格大小，和 UGridManager::GridSize 保持一致
    GridSize = 100.0f;
}

void UPlacementManager::BeginPlay()
{
    Super::BeginPlay();
}

// ================== 放置物管理接口 ==================

bool UPlacementManager::SetPlacement(FIntPoint Position, EPlaceMentType Type)
{
    // Type 为 Empty 等价于删除该位置放置物
    if (Type == EPlaceMentType::Empty)
    {
        return ClearPlacement(Position);
    }
    //限制玩家出生点数量
    if (Type == EPlaceMentType::PlayerSpawnPoint)
    {
        // 如果当前位置已经是玩家出生点，就不用再做数量检查了，直接返回 true
        if (HasPlacement(Position) && GetPlacementType(Position) == EPlaceMentType::PlayerSpawnPoint)
        {
            return true;
        }

        // 其他位置再放一个玩家出生点，先判断是否超上限
        if (!CanPlaceAnotherPlayerSpawn(1))
        {
            UE_LOG(LogTemp, Warning, TEXT("UPlacementManager::SetPlacement: Only one PlayerSpawnPoint allowed in a level."));
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(
                    -1, 2.0f, FColor::Red,
                    TEXT("当前关卡已存在玩家出生点，不能放置多个！")
                );
            }
            return false;
        }
    }

    // 已经有放置物且类型相同，直接返回成功
    if (HasPlacement(Position))
    {
        if (GetPlacementType(Position) == Type)
        {
            return true;
        }

        // 已有不同类型，先清除旧的
        ClearPlacement(Position);
    }

    // 写入数据
    FPlacement NewPlacement(Position, Type);
    PlacementMap.Add(Position, NewPlacement);

    // 生成 Actor（如果配置了对应 ActorClass）
    SpawnPlacementActor(Position, Type);

    return true;
}

bool UPlacementManager::ClearPlacement(FIntPoint Position)
{
    if (!HasPlacement(Position))
    {
        return false;
    }

    DestroyPlacementActor(Position);
    PlacementMap.Remove(Position);

    return true;
}

EPlaceMentType UPlacementManager::GetPlacementType(FIntPoint Position) const
{
    if (const FPlacement* Found = PlacementMap.Find(Position))
    {
        return Found->PlacementType;
    }
    return EPlaceMentType::Empty;
}

bool UPlacementManager::HasPlacement(FIntPoint Position) const
{
    return PlacementMap.Contains(Position);
}

void UPlacementManager::ClearAll()
{
    // 先清理世界中的 Actor
    for (auto& Pair : SpawnedActors)
    {
        if (Pair.Value)
        {
            Pair.Value->Destroy();
        }
    }
    SpawnedActors.Empty();

    // 再清空数据
    PlacementMap.Empty();
}

TArray<FPlacement> UPlacementManager::GetAllPlacements() const
{
    TArray<FPlacement> Result;
    PlacementMap.GenerateValueArray(Result);
    return Result;
}

// ================== 网格 / 世界坐标转换 ==================

FVector UPlacementManager::GridToWorld(FIntPoint GridPosition) const
{
    return FVector(
        GridPosition.X * GridSize,
        GridPosition.Y * GridSize,
        5.0f
    );
}

FIntPoint UPlacementManager::WorldToGrid(FVector WorldPosition) const
{
    return FIntPoint(
        FMath::RoundToInt(WorldPosition.X / GridSize),
        FMath::RoundToInt(WorldPosition.Y / GridSize)
    );
}

// ================== Actor 生成 / 销毁 ==================

AActor* UPlacementManager::SpawnPlacementActor(FIntPoint Position, EPlaceMentType Type)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("UPlacementManager::SpawnPlacementActor World is null"));
        return nullptr;
    }

    TSubclassOf<AActor> ActorClass = GetActorClass(Type);
    if (!ActorClass)
    {
        // 没有配置对应 ActorClass，允许只是存数据，不报错
        UE_LOG(LogTemp, Verbose, TEXT("No ActorClass mapped for PlacementType %d"), (int32)Type);
        return nullptr;
    }

    const FVector SpawnLocation = GridToWorld(Position);
    const FRotator SpawnRotation = FRotator::ZeroRotator;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    SpawnParams.Owner = GetOwner();

    AActor* NewActor = World->SpawnActor<AActor>(
        ActorClass,
        SpawnLocation,
        SpawnRotation,
        SpawnParams
    );

    if (NewActor)
    {
        // 打个 Tag，后面如果需要可以用 Tag 快速筛选这些编辑器生成的放置物
        NewActor->Tags.Add(FName("EditorPlacement"));
        SpawnedActors.Add(Position, NewActor);
    }

    return NewActor;
}

void UPlacementManager::DestroyPlacementActor(FIntPoint Position)
{
    if (TObjectPtr<AActor>* FoundPtr = SpawnedActors.Find(Position))
    {
        if (AActor* Actor = *FoundPtr)
        {
            Actor->Destroy();
        }
        SpawnedActors.Remove(Position);
    }
}

TSubclassOf<AActor> UPlacementManager::GetActorClass(EPlaceMentType Type) const
{
    if (const TSubclassOf<AActor>* Found = PlacementTypeToActorClass.Find(Type))
    {
        return *Found;
    }
    return nullptr;
}

int32 UPlacementManager::GetPlayerSpawnCount() const
{
    int32 Count = 0;
    for (const TPair<FIntPoint, FPlacement>& Pair : PlacementMap)
    {
        if (Pair.Value.PlacementType == EPlaceMentType::PlayerSpawnPoint)
        {
            ++Count;
        }
    }
    return Count;
}

bool UPlacementManager::CanPlaceAnotherPlayerSpawn(int32 MaxCount) const
{
    return GetPlayerSpawnCount() < MaxCount;
}
