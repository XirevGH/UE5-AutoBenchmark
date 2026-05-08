#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

#include "Windows/WindowsHWrapper.h"

THIRD_PARTY_INCLUDES_START
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/PreWindowsApi.h"
#include "dxgi1_4.h"
#include "Windows/PostWindowsApi.h"
#include "Windows/HideWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_END

#include "BenchmarkManager.generated.h"


USTRUCT()
struct FFrameData
{
    GENERATED_BODY()
    float GPU;
    float RenderThread;
    float VRAM;
    float SystemRAM;
    float FrameTime;
};

UCLASS()
class AUTOBENCHMARK_API ABenchmarkManager : public AActor
{
    GENERATED_BODY()

public:
    ABenchmarkManager();

protected:
    bool bIsCoolingDown = false;
    float CooldownTimer = 0.0f;

    void StartCooldown();
    
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    
    float CurrentGridExtent;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USceneComponent* DefaultRoot;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USceneComponent* GridCenter;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UCameraComponent* BenchmarkCamera;

    UPROPERTY(EditAnywhere, Category = "Assets")
    TArray<UStaticMesh*> NaniteMeshes;

    UPROPERTY(EditAnywhere, Category = "Assets")
    TArray<UStaticMesh*> TraditionalMeshes;

    UPROPERTY(EditAnywhere, Category = "Settings")
    TArray<int32> DensitySteps = { 100, 1000, 5000 };

    int32 CurrentStepIndex = 0;

    FVector StartLocation;
    FVector EndLocation;
    float CurrentGridWidth;
    
    int32 CurrentTrial = 0;
    
    float TrialTimer;
    
    bool bIsNaniteMode = true;
    FString CurrentRunFolderPath;

    UPROPERTY()
    TArray<UStaticMeshComponent*> SpawnedMeshes;

    TArray<FFrameData> CapturedData;

    void StartNextTest();
    void RestartScene();
    void ClearMeshes();
    void SpawnGrid(int32 Count, const TArray<UStaticMesh*>& MeshArray);
    void SetCamera();
    void RecordFrame();
    void ExportCSV();
    void Advance();
    void UpdateDashboard(float DeltaTime);
};