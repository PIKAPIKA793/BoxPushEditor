#include "LevelData/LevelDataManager.h"
#include "Grid/GridManager.h"
#include "Placement/PlacementManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFilemanager.h"
#include "Serialization/JsonSerializer.h"
#include "JsonObjectConverter.h"

// 静态成员初始化
const FString ULevelDataManager::LevelFileExtension = TEXT(".json");
const FString ULevelDataManager::LevelSaveFolder = TEXT("CustomLevels");

//实现数据转换

FLevelData ULevelDataManager::ExtractFromGridManager(UGridManager* Manager, const FString& LevelName)
{
    FLevelData Data;

    if (!Manager)
    {
        UE_LOG(LogTemp, Error, TEXT(" Manager is null"));
        return Data;
    }

    if (LevelName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT(" Levelname is empty"));
        Data.LevelName = TEXT("Untitled_Level");
    }
    else
    {
        Data.LevelName = LevelName;
    }

    Data.GridSize = Manager->GridSize;

    //网格转换
    
    // 提取所有网格数据
    TArray<FGrid> AllGrids = Manager->GetAllGrids();

    int32 ValidGridCount = 0;
    for (const FGrid& Grid : AllGrids)
    {
        // 只保存非空网格
        if (Grid.GridType != EGridType::Empty)
        {
            Data.Grids.Add(FSerializedGrid::FromGrid(Grid));
            ValidGridCount++;
        }
    }


    return Data;
}

bool ULevelDataManager::RestoreToGridManager(const FLevelData& Data, UGridManager* Manager)
{
    if (!Manager)
    {
        UE_LOG(LogTemp, Error, TEXT(" Manager is null"));
        return false;
    }

    if (!Data.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid level data"));
        return false;
    }

    
    //网格转换

    // 1. 清空当前所有网格
    Manager->ClearAll();

    // 2. 恢复网格大小
    Manager->GridSize = Data.GridSize;

    // 3. 恢复所有网格
    int32 SuccessCount = 0;
    int32 FailCount = 0;

    for (const FSerializedGrid& SerializedGrid : Data.Grids)
    {
        // 转换为 FGrid
        FGrid Grid = SerializedGrid.ToGrid();

        // 设置网格（会自动生成Actor）
        bool bSuccess = Manager->SetGrid(Grid.Position, Grid.GridType);

        if (bSuccess)
        {
            SuccessCount++;
        }
        else
        {
            FailCount++;
            UE_LOG(LogTemp, Warning, TEXT(" Failed to restore grid at (%d, %d) with type %d"),
                Grid.Position.X, Grid.Position.Y, (int32)Grid.GridType);
        }
    }

    return true;
}

//实现文件操作

bool ULevelDataManager::SaveToFile(const FLevelData& Data, const FString& FileName)
{
    if (!Data.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("SaveToFile: Invalid level data - Name: '%s'"),
            *Data.LevelName);
        return false;
    }

    if (FileName.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT(" SaveToFile: FileName is empty"));
        return false;
    }

    if (!IsValidLevelName(FileName))
    {
        UE_LOG(LogTemp, Error, TEXT("SaveToFile: Invalid file name: '%s'"), *FileName);
        return false;
    }

    // 将结构体转换为 JSON
    TSharedPtr<FJsonObject> JsonObject = FJsonObjectConverter::UStructToJsonObject(Data);
    if (!JsonObject.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT(" Failed to convert struct to JSON"));
        return false;
    }

    // 序列化为字符串（带格式化）
    FString JsonString;
    TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> JsonWriter =
        TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&JsonString);

    if (!FJsonSerializer::Serialize(JsonObject.ToSharedRef(), JsonWriter))
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to serialize JSON"));
        return false;
    }

    // 获取文件路径
    FString FilePath = GetLevelFilePath(FileName);

    // 确保目录存在
    FString Directory = FPaths::GetPath(FilePath);
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

    if (!PlatformFile.DirectoryExists(*Directory))
    {
        if (!PlatformFile.CreateDirectoryTree(*Directory))
        {
            UE_LOG(LogTemp, Error, TEXT(" Failed to create directory: %s"), *Directory);
            return false;
        }
        UE_LOG(LogTemp, Log, TEXT("Created directory: %s"), *Directory);
    }

    // 保存文件
    if (!FFileHelper::SaveStringToFile(JsonString, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8))
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to save file: %s"), *FilePath);
        return false;
    }

    // 验证文件是否成功创建
    if (!FPaths::FileExists(FilePath))
    {
        UE_LOG(LogTemp, Error, TEXT("File was not created: %s"), *FilePath);
        return false;
    }

    // 获取文件大小
    int64 FileSize = IFileManager::Get().FileSize(*FilePath);

    UE_LOG(LogTemp, Log, TEXT("Successfully saved '%s' to %s (Size: %d bytes, Grids: %d)"),
        *Data.LevelName, *FilePath, FileSize, Data.Grids.Num());

    return true;
}

bool ULevelDataManager::LoadFromFile(const FString& FileName, FLevelData& OutData)
{
    if (FileName.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("FileName is empty"));
        return false;
    }

    FString FilePath = GetLevelFilePath(FileName);

    if (!FPaths::FileExists(FilePath))
    {
        UE_LOG(LogTemp, Error, TEXT("File does not exist: %s"), *FilePath);
        return false;
    }

    // 读取文件
    FString JsonString;
    if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
    {
        UE_LOG(LogTemp, Error, TEXT(" Failed to load file: %s"), *FilePath);
        return false;
    }

    if (JsonString.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("LoadFromFile: File is empty: %s"), *FilePath);
        return false;
    }

    // 解析 JSON
    TSharedPtr<FJsonObject> JsonObject;
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonString);

    if (!FJsonSerializer::Deserialize(JsonReader, JsonObject) || !JsonObject.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("LoadFromFile: Failed to parse JSON from file: %s"), *FilePath);
        return false;
    }

    // 转换为结构体
    if (!FJsonObjectConverter::JsonObjectToUStruct(JsonObject.ToSharedRef(), &OutData))
    {
        UE_LOG(LogTemp, Error, TEXT("LoadFromFile: Failed to convert JSON to struct"));
        return false;
    }

    // 验证数据
    if (!OutData.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("[LevelDataManager] LoadFromFile: Loaded data is invalid - Name: '%s', GridSize: %.2f"),
            *OutData.LevelName, OutData.GridSize);
        return false;
    }

    UE_LOG(LogTemp, Log, TEXT("Successfully loaded '%s' from %s ( Author: %s, Created: %s)"),
        *OutData.LevelName, *FilePath, *OutData.Author, *OutData.CreationDate.ToString());

    return true;
}

TArray<FString> ULevelDataManager::GetSavedLevels() const
{
    TArray<FString> LevelFiles;
    FString Directory = GetLevelSaveDirectory();
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

    if (!PlatformFile.DirectoryExists(*Directory))
    {
        UE_LOG(LogTemp, Warning, TEXT(" Directory does not exist: %s"), *Directory);
        return LevelFiles;
    }

    PlatformFile.IterateDirectory(*Directory, [&LevelFiles](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
        {
            if (!bIsDirectory)
            {
                FString FileName = FPaths::GetCleanFilename(FilenameOrDirectory);
                if (FileName.EndsWith(TEXT(".json")))
                {
                    LevelFiles.Add(FPaths::GetBaseFilename(FileName));
                }
            }
            return true;
        });

    UE_LOG(LogTemp, Log, TEXT("[LevelDataManager] GetSavedLevels: Found %d level files"), LevelFiles.Num());
    return LevelFiles;
}

bool ULevelDataManager::DeleteLevel(const FString& FileName)
{
    if (FileName.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("[LevelDataManager] DeleteLevel: FileName is empty"));
        return false;
    }

    FString FilePath = GetLevelFilePath(FileName);

    if (!FPaths::FileExists(FilePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("[LevelDataManager] DeleteLevel: File does not exist: %s"), *FilePath);
        return false;
    }

    bool bSuccess = FPlatformFileManager::Get().GetPlatformFile().DeleteFile(*FilePath);

    if (bSuccess)
    {
        UE_LOG(LogTemp, Log, TEXT("[LevelDataManager] DeleteLevel: Successfully deleted: %s"), *FilePath);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[LevelDataManager] DeleteLevel: Failed to delete: %s"), *FilePath);
    }

    return bSuccess;
}

bool ULevelDataManager::LevelExists(const FString& FileName) const
{
    if (FileName.IsEmpty())
    {
        return false;
    }

    FString FilePath = GetLevelFilePath(FileName);
    return FPaths::FileExists(FilePath);
}

//实现工具方法
FString ULevelDataManager::GetLevelSaveDirectory()
{
    //将保存目录设置到项目目录子文件夹下
    return FPaths::Combine(FPaths::ProjectSavedDir(), LevelSaveFolder);
}

FString ULevelDataManager::GetLevelFilePath(const FString& FileName)
{
    FString CleanFileName = FPaths::GetBaseFilename(FileName);
    return FPaths::Combine(GetLevelSaveDirectory(), CleanFileName + LevelFileExtension);
}

bool ULevelDataManager::IsValidLevelName(const FString& LevelName)
{
    if (LevelName.IsEmpty() || LevelName.Len() > 128)
    {
        return false;
    }

    // 检查非法字符
    const FString InvalidChars = TEXT("<>:\"/\\|?*");
    for (TCHAR Char : InvalidChars)
    {
        if (LevelName.Contains(FString::Chr(Char)))
        {
            return false;
        }
    }

    return true;
}


FLevelData ULevelDataManager::ExtractFromManagers(UGridManager* GridManager,
    UPlacementManager* PlacementManager,
    const FString& LevelName)
{
    // 先用已有函数提取 Grid（返回一个完整的 FLevelData）
    FLevelData Data = ExtractFromGridManager(GridManager, LevelName);

    // 再在同一个 Data 上追加 Placement 信息，不会覆盖 Grids
    FillPlacementsFromManager(PlacementManager, Data);

    return Data;
}

bool ULevelDataManager::RestoreToManagers(const FLevelData& Data,
    UGridManager* GridManager,
    UPlacementManager* PlacementManager)
{
    bool bGridOk = RestoreToGridManager(Data, GridManager);
    bool bPlacementOk = RestorePlacementsToManager(Data, PlacementManager);
    return bGridOk && bPlacementOk;
}

void ULevelDataManager::FillPlacementsFromManager(UPlacementManager* PlacementManager, FLevelData& InOutData)
{
    if (!PlacementManager)
    {
        UE_LOG(LogTemp, Warning, TEXT("[LevelDataManager] FillPlacementsFromManager: PlacementManager is null, skip placement extract"));
        InOutData.ClearPlacements();
        return;
    }

    TArray<FPlacement> AllPlacements = PlacementManager->GetAllPlacements();

    InOutData.ClearPlacements();

    for (const FPlacement& Placement : AllPlacements)
    {
        if (Placement.PlacementType == EPlaceMentType::Empty)
        {
            continue;
        }

        FSerializedPlacement Serialized = FSerializedPlacement::FromPlacement(Placement);
        InOutData.Placements.Add(Serialized);
    }

    UE_LOG(LogTemp, Log, TEXT("[LevelDataManager] Extract placements: %d"), InOutData.Placements.Num());
}

bool ULevelDataManager::RestorePlacementsToManager(const FLevelData& Data, UPlacementManager* PlacementManager)
{
    if (!PlacementManager)
    {
        UE_LOG(LogTemp, Warning, TEXT("[LevelDataManager] RestorePlacementsToManager: PlacementManager is null, skip placement restore"));
        return false;
    }

    // 清空现有放置物
    PlacementManager->ClearAll();

    int32 SuccessCount = 0;
    int32 FailCount = 0;

    for (const FSerializedPlacement& Serialized : Data.Placements)
    {
        FPlacement Placement = Serialized.ToPlacement();
        if (Placement.PlacementType == EPlaceMentType::Empty)
        {
            continue;
        }

        if (PlacementManager->SetPlacement(Placement.Position, Placement.PlacementType))
        {
            SuccessCount++;
        }
        else
        {
            FailCount++;
            UE_LOG(LogTemp, Warning,
                TEXT("[LevelDataManager] Failed to restore placement at (%d,%d) type %d"),
                Placement.Position.X, Placement.Position.Y,
                (int32)Placement.PlacementType);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[LevelDataManager] Restore placements finish, Success: %d, Fail: %d"),
        SuccessCount, FailCount);

    return true;
}