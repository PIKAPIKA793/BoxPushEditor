#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Placement/Placement.h"
#include "Placement/PlacementManager.h"
#include "PlacementBrushTool.generated.h"

// 放置物刷模式：放置 / 擦除
UENUM(BlueprintType)
enum class EPlacementBrushMode : uint8
{
    Place   UMETA(DisplayName = "Place"),
    Erase   UMETA(DisplayName = "Erase")
};

/**
 * 放置物绘制工具：单格点击放置 / 删除放置物
 */
UCLASS()
class BOXPUSHEDITOR_API APlacementBrushTool : public AActor
{
    GENERATED_BODY()

public:
    APlacementBrushTool(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // =============== 组件 & 参数 ===============

    /** 放置物管理组件 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UPlacementManager> PlacementManager;

    /** 当前刷模式：放置 / 擦除 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    EPlacementBrushMode BrushMode;

    /** 当前要放置的放置物类型（Place 模式下使用） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    EPlaceMentType CurrentPlacementType;

    /** 是否显示预览 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    bool bShowPreview;

    //是否激活该工具
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    bool bIsActive;

    /** 预览颜色（目前只用于调试，可选） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    FLinearColor PreviewColor;

    /** 不同放置物的预览文本映射 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Placement Brush")
    TMap<EPlaceMentType, FString> PreviewTextMap;

    // =============== 对外 API ===============

    /** 鼠标点击：根据 BrushMode 对点击到的格子放置/擦除一个放置物 */
    UFUNCTION(BlueprintCallable, Category = "Placement Brush")
    void OnMouseClick(FVector HitLocation);

    /** 更新预览：根据当前鼠标位置更新单格预览 */
    UFUNCTION(BlueprintCallable, Category = "Placement Brush")
    void UpdatePreview(FVector HitLocation);

    /** 切换刷模式（Place <-> Erase） */
    UFUNCTION(BlueprintCallable, Category = "Placement Brush")
    void ToggleBrushMode();

    UFUNCTION(BlueprintCallable, Category = "Placement Brush")
    void ActivatePlacementBrushTool();

private:
    /** 当前预览的格子坐标；若为 (INT32_MIN, INT32_MIN) 代表无预览 */
    FIntPoint PreviewPosition;

    /** 执行一次放置/擦除逻辑 */
    void ExecutePlacement(const FIntPoint& Position);

    /** 获取当前放置物类型的预览文本 */
    FString GetPreviewText() const;
};