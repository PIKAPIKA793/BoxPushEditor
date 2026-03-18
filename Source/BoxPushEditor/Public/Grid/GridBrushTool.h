// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grid/Grid.h"
#include "Grid/GridManager.h"
#include "GridBrushTool.generated.h"

//笔刷模式
UENUM(BlueprintType)
enum class EBrushMode : uint8
{
	Paint   UMETA(DisplayName = "Draw"),   // 绘制
	Erase   UMETA(DisplayName = "Erase") // 擦除
};

//笔刷大小
UENUM(BlueprintType, meta = (ScriptName))
enum class EBrushShape : uint8
{
	Single  UMETA(DisplayName = "(1x1)"),    // 单格
	Small   UMETA(DisplayName = "(2x2)"),     // 小笔刷
	Large   UMETA(DisplayName = "(3x3)")      // 大笔刷
};

//笔刷工具类：用于操作绘制地形
UCLASS()
class BOXPUSHEDITOR_API AGridBrushTool : public AActor
{
	GENERATED_BODY()
	
public:	

    AGridBrushTool(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

    //变量

    // 网格管理器组件
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UGridManager> GridManager;

    // 当前笔刷模式
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    EBrushMode BrushMode;

    // 当前选择的网格类型（绘制时使用）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    EGridType CurrentGridType;

    // 笔刷大小
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    EBrushShape BrushShape;

    // 是否启用预览
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    bool bShowPreview;
    //是否激活该工具
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    bool bIsActive;

    // 预览颜色
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Tool")
    FLinearColor PreviewColor;

    //绘制间隔(秒)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brush Settings",
        meta = (ClampMin = "0.01", ClampMax = "0.5"))
    float ContinuousPaintInterval;


   //功能API

    //鼠标点击回调
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void OnMouseClick(FVector HitLocation);

    //更新预览
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void UpdatePreview(FVector HitLocation);

    //获取笔刷位置影响的网格位置
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    TArray<FIntPoint> GetBrushPositions(FIntPoint CenterPosition) const;

    //切换笔刷模式
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void ToggleBrushMode();

    //开始长安绘制
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void StartContinuousPaint();

    //停止绘制
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void StopContinuousPaint();

    //增大笔刷大小
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void BiggerBrush();
    //缩小笔刷大小
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void SmallerBrush();
    //生成初始地形：创建 Width x Height 的地面，周围自动围一圈障碍物 
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void GenerateInitialTerrain(int32 Width, int32 Height);

    //清除所有网格 
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void ClearAllGrids();

    //激活工具
    UFUNCTION(BlueprintCallable, Category = "Brush Tool")
    void ActivateGridBrushTool();


private:
    // 当前预览的位置
    TArray<FIntPoint> PreviewPositions;
    //获取笔刷大小
    int32 GetBrushSize() const;
    // 是否正在长按绘制
    bool bIsContinuousPainting;

    // 上次绘制时间
    float LastPaintTime;

    // 上次绘制的位置（避免重复绘制同一位置）
    FIntPoint LastPaintedPosition;
    // 执行绘制逻辑
    void ExecutePaint(const TArray<FIntPoint>& Positions);
};
