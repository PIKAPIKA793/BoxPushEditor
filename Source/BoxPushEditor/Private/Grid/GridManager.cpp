// Fill out your copyright notice in the Description page of Project Settings.


#include "Grid/GridManager.h"
#include "Engine/World.h"

UGridManager::UGridManager(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer) 
{
    PrimaryComponentTick.bCanEverTick = false;
    GridSize = 100.0f;
}
void UGridManager::BeginPlay()
{
    Super::BeginPlay();

}
bool UGridManager::SetGrid(FIntPoint Position, EGridType Type)
{

    // Empty类型 = 清除网格
    if (Type == EGridType::Empty)
    {
        return ClearGrid(Position);
    }

    //  检查该位置是否已有相同类型的网格
    if (HasGrid(Position))
    {
        EGridType ExistingType = GetGridType(Position);

        if (ExistingType == Type)
        {
            return true; 
        }
        ClearGrid(Position);
    }

    // 保存数据
    FGrid NewGrid(Position, Type);
    GridMap.Add(Position, NewGrid);

    // 生成Actor
    AActor* NewActor = SpawnGridActor(Position, Type);

    if (NewActor)
    {
        return true;
    }

    return true; // 数据已保存，即使Actor生成失败
}

bool UGridManager::ClearGrid(FIntPoint Position)
{
    if (!HasGrid(Position))
    {
        return false;
    }

    // 销毁Actor
    DestroyGridActor(Position);

    // 移除数据
    GridMap.Remove(Position);

    return true;
}

EGridType UGridManager::GetGridType(FIntPoint Position) const
{
    if (const FGrid* Found = GridMap.Find(Position))
    {
        return Found->GridType;
    }
    return EGridType::Empty;
}

bool UGridManager::HasGrid(FIntPoint Position) const
{
    return GridMap.Contains(Position);
}

void UGridManager::ClearAll()
{
    // 销毁所有Actor
    for (auto& Pair : SpawnedActors)
    {
        if (Pair.Value)
        {
            Pair.Value->Destroy();
        }
    }

    SpawnedActors.Empty();
    GridMap.Empty();

    UE_LOG(LogTemp, Log, TEXT("Clear all grid success!"));
}

TArray<FGrid> UGridManager::GetAllGrids() const
{
    TArray<FGrid> AllGrids;
    GridMap.GenerateValueArray(AllGrids);
    return AllGrids;
}

FVector UGridManager::GridToWorld(FIntPoint GridPosition) const
{
    return FVector(
        GridPosition.X * GridSize,
        GridPosition.Y * GridSize,
        0.0f
    );
}

FIntPoint UGridManager::WorldToGrid(FVector WorldPosition) const
{
    return FIntPoint(
        FMath::RoundToInt(WorldPosition.X / GridSize),
        FMath::RoundToInt(WorldPosition.Y / GridSize)
    );
}

AActor* UGridManager::SpawnGridActor(FIntPoint Position, EGridType Type)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("World is null, cannot spawn actor"));
        return nullptr;
    }

    TSubclassOf<AActor> ActorClass = GetActorClass(Type);

    if (!ActorClass)
    {
        UE_LOG(LogTemp, Warning, TEXT(" No ActorClass for GridType: %d"), (int32)Type);
        return nullptr;
    }

    FVector WorldPos = GridToWorld(Position);

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AActor* NewActor = World->SpawnActor<AActor>(
        ActorClass,
        WorldPos,
        FRotator::ZeroRotator,
        SpawnParams
    );

    if (NewActor)
    {
        NewActor->Tags.Add(FName("EditorGrid"));
        NewActor->Tags.Add(FName(*FString::Printf(TEXT("Grid_%d_%d"), Position.X, Position.Y)));
        SpawnedActors.Add(Position, NewActor);
    }

    return NewActor;
}

void UGridManager::DestroyGridActor(FIntPoint Position)
{
    if (TObjectPtr<AActor>* FoundActor = SpawnedActors.Find(Position))
    {
        if (*FoundActor) 
        {
            (*FoundActor)->Destroy();
        }
        SpawnedActors.Remove(Position);
    }
}

TSubclassOf<AActor> UGridManager::GetActorClass(EGridType Type) const
{
    if (const TSubclassOf<AActor>* Found = GridTypeToActorClass.Find(Type))
    {
        return *Found;
    }
    return nullptr;
}