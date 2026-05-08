#include "BenchmarkManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Engine/Engine.h"
#include "Kismet/KismetMathLibrary.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/PlatformMemory.h"
#include "HAL/MemoryMisc.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h" 
#include "RHI.h"

ABenchmarkManager::ABenchmarkManager()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = DefaultRoot;
    
    GridCenter = CreateDefaultSubobject<USceneComponent>(TEXT("GridCenter"));
    GridCenter->SetupAttachment(RootComponent);

    BenchmarkCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    BenchmarkCamera->SetupAttachment(RootComponent);
    bFindCameraComponentWhenViewTarget = true;
}

void ABenchmarkManager::BeginPlay()
{
    Super::BeginPlay();

    if (NaniteMeshes.Num() == 0 || TraditionalMeshes.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Mesh Arrays are empty! Assign assets in Inspector."));
        return;
    }
    
    if (BenchmarkCamera)
    {
        BenchmarkCamera->PostProcessSettings.bOverride_AutoExposureMethod = true;
        BenchmarkCamera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
        BenchmarkCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
        BenchmarkCamera->PostProcessSettings.AutoExposureBias = 12.0f; 
    }

    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC) {
        PC->SetViewTarget(this);
        PC->SetIgnoreLookInput(true);
        PC->SetIgnoreMoveInput(true);
    }

    FString Timestamp = FDateTime::Now().ToString(TEXT("%Y.%m.%d-%H.%M.%S"));
    CurrentRunFolderPath = FPaths::ProjectSavedDir() + TEXT("Benchmarks/Run_") + Timestamp + TEXT("/");
    FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*CurrentRunFolderPath);

    StartNextTest();
}

void ABenchmarkManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateDashboard(DeltaTime);

    if (bIsCoolingDown)
    {
        CooldownTimer -= DeltaTime;
        if (CooldownTimer <= 0.0f)
        {
            bIsCoolingDown = false;
            RestartScene(); 
        }
        return; 
    }

    TrialTimer += DeltaTime;
    
    const float WarmupTime = 2.0f;
    const float CaptureTime = 10.0f;

    float CaptureAlpha = 0.0f;
    if (TrialTimer > WarmupTime)
    {
        CaptureAlpha = FMath::Clamp((TrialTimer - WarmupTime) / CaptureTime, 0.0f, 1.0f);
    }

    FVector NewRelLoc = FMath::Lerp(StartLocation, EndLocation, CaptureAlpha);
    BenchmarkCamera->SetRelativeLocation(NewRelLoc);
    
    FVector CenterWorldPos = GridCenter->GetComponentLocation();
    FVector CamWorldPos = BenchmarkCamera->GetComponentLocation();
    
    if (!NewRelLoc.IsNearlyZero())
    {
        FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(CamWorldPos, CenterWorldPos);
        LookAtRot.Roll = 0.0f;
        BenchmarkCamera->SetWorldRotation(LookAtRot);
    }

    if (TrialTimer <= WarmupTime) return;
    
    if (TrialTimer <= WarmupTime + CaptureTime)
    {
        RecordFrame();
        return;
    }

    ExportCSV();
    Advance();
}

void ABenchmarkManager::RecordFrame()
{
    FFrameData D;
    
    D.GPU = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    D.RenderThread = FPlatformTime::ToMilliseconds(GRenderThreadTime);
    D.FrameTime = FApp::GetDeltaTime() * 1000.0f; 

    IDXGIFactory4* pFactory;
    CreateDXGIFactory1(__uuidof(IDXGIFactory4), (void**)&pFactory);

    IDXGIAdapter3* adapter;
    pFactory->EnumAdapters(0, reinterpret_cast<IDXGIAdapter**>(&adapter));

    DXGI_QUERY_VIDEO_MEMORY_INFO videoMemoryInfo;
    adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &videoMemoryInfo);

    D.VRAM = videoMemoryInfo.CurrentUsage / 1024 / 1024;
    
    FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
    D.SystemRAM = (float)MemStats.UsedPhysical / (1024.0f * 1024.0f);

    CapturedData.Add(D);
}

void ABenchmarkManager::ExportCSV()
{
    FString Mode = bIsNaniteMode ? TEXT("Nanite") : TEXT("Traditional");

    FString File = FString::Printf(TEXT("%s_D%d_T%d.csv"), 
        *Mode, DensitySteps[CurrentStepIndex], CurrentTrial);
    
    FString Path = CurrentRunFolderPath + File;
    
    FString CSV = TEXT("GPU_ms,DrawThread_ms,VRAM_mb,SystemRAM_mb,FrameTime_ms\n");
    for (auto& D : CapturedData) {
        CSV += FString::Printf(TEXT("%f,%f,%f,%f,%f\n"), 
            D.GPU, D.RenderThread, D.VRAM, D.SystemRAM, D.FrameTime);
    }
    FFileHelper::SaveStringToFile(CSV, *Path);
}

void ABenchmarkManager::Advance()
{
    TrialTimer = 0.0f;
    CapturedData.Empty();

    CurrentTrial++;

    if (CurrentTrial >= 10)
    {
        CurrentTrial = 0;
        if (bIsNaniteMode) bIsNaniteMode = false;
        else
        {
            bIsNaniteMode = true;
            CurrentStepIndex++;
        }
        
        StartCooldown();
        return;
    }

    SetCamera();
}

void ABenchmarkManager::StartCooldown()
{
    ClearMeshes();
    FlushRenderingCommands();
    GEngine->ForceGarbageCollection(true);
    FMemory::Trim(); 

    bIsCoolingDown = true;
    CooldownTimer = 5.0f; 
}

void ABenchmarkManager::SetCamera()
{
    if (!BenchmarkCamera || !GridCenter) return;

    StartLocation = FVector(-600.0f, 0, 400.0f);
    EndLocation = FVector(-CurrentGridWidth * 0.85f, 0, CurrentGridWidth * 0.65f);

    BenchmarkCamera->SetRelativeLocation(StartLocation);
    
    FVector CenterWorldPos = GridCenter->GetComponentLocation();
    FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(BenchmarkCamera->GetComponentLocation(), CenterWorldPos);
    LookAtRot.Roll = 0.0f;
    BenchmarkCamera->SetWorldRotation(LookAtRot);
}

void ABenchmarkManager::RestartScene()
{
    if (!DensitySteps.IsValidIndex(CurrentStepIndex))
    {
        FGenericPlatformMisc::RequestExit(false);
        return;
    }

    ClearMeshes();

    const TArray<UStaticMesh*>& ActiveArray = bIsNaniteMode ? NaniteMeshes : TraditionalMeshes;
    SpawnGrid(DensitySteps[CurrentStepIndex], ActiveArray);
    
    SetCamera();
}

void ABenchmarkManager::SpawnGrid(int32 Count, const TArray<UStaticMesh*>& MeshArray)
{
    int32 Side = FMath::CeilToInt(FMath::Sqrt((float)Count));
    float Spacing = MeshArray[0]->GetBounds().BoxExtent.X * 2.1f;
    float HalfGrid = ((Side - 1) * Spacing) * 0.5f;

    CurrentGridExtent = FVector(HalfGrid, HalfGrid, 0).Size();
    CurrentGridWidth = (Side - 1) * Spacing;

    TArray<UHierarchicalInstancedStaticMeshComponent*> HISMComponents;
    
    for (int32 MeshIndex = 0; MeshIndex < MeshArray.Num(); MeshIndex++)
    {
        UHierarchicalInstancedStaticMeshComponent* HISMComp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
        HISMComp->SetupAttachment(GridCenter);
        HISMComp->SetStaticMesh(MeshArray[MeshIndex]);
        HISMComp->SetMobility(EComponentMobility::Movable);
        HISMComp->RegisterComponent();

        HISMComponents.Add(HISMComp);
        
        SpawnedMeshes.Add(HISMComp); 
    }

    for (int32 i = 0; i < Count; i++)
    {
        int32 TargetHISMIndex = i % MeshArray.Num();
        UHierarchicalInstancedStaticMeshComponent* TargetHISM = HISMComponents[TargetHISMIndex];
        

        FVector InstanceLocation = FVector((i / Side) * Spacing - HalfGrid, (i % Side) * Spacing - HalfGrid, 0);
        FTransform InstanceTransform(FRotator::ZeroRotator, InstanceLocation, FVector(1.0f));
        
        TargetHISM->AddInstance(InstanceTransform);
    }
}

void ABenchmarkManager::ClearMeshes()
{
    for (int32 i = SpawnedMeshes.Num() - 1; i >= 0; --i)
    {
        if (SpawnedMeshes[i] && SpawnedMeshes[i]->IsValidLowLevel())
        {
            SpawnedMeshes[i]->UnregisterComponent();
            SpawnedMeshes[i]->DestroyComponent();
        }
    }
    SpawnedMeshes.Empty();
}

void ABenchmarkManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ClearMeshes();
    Super::EndPlay(EndPlayReason);
}

void ABenchmarkManager::StartNextTest()
{
    RestartScene();
}

void ABenchmarkManager::UpdateDashboard(float DeltaTime)
{
    if (!GEngine) return;

    if (bIsCoolingDown)
    {
        GEngine->AddOnScreenDebugMessage(1, 1.f, FColor::Orange, 
            FString::Printf(TEXT("=== MEMORY FLUSH IN PROGRESS (%.1fs) ==="), CooldownTimer));
        return;
    }

    int32 TotalConfigs = DensitySteps.Num() * 2;
    int32 CurrentConfigIndex = (CurrentStepIndex * 2) + (bIsNaniteMode ? 0 : 1);
    float TotalPercent = ((float)((CurrentConfigIndex * 10) + CurrentTrial) / (float)(TotalConfigs * 10)) * 100.0f;

    FColor ModeColor = bIsNaniteMode ? FColor::Cyan : FColor::Orange;
    FString ModeName = bIsNaniteMode ? TEXT("NANITE SYSTEM") : TEXT("TRADITIONAL LOD SYSTEM");

    GEngine->AddOnScreenDebugMessage(1, 1.f, FColor::Yellow, TEXT("================ BENCHMARK DASHBOARD ================"));
    GEngine->AddOnScreenDebugMessage(2, 1.f, ModeColor, FString::Printf(TEXT("TESTING: %s"), *ModeName));
    GEngine->AddOnScreenDebugMessage(3, 1.f, FColor::White, FString::Printf(TEXT("DENSITY: %d Meshes (Grid Width: %.0f units)"), DensitySteps[CurrentStepIndex], CurrentGridWidth));
    GEngine->AddOnScreenDebugMessage(4, 1.f, FColor::White, FString::Printf(TEXT("RUN: Trial %d of 10"), CurrentTrial + 1));
    GEngine->AddOnScreenDebugMessage(5, 1.f, FColor::White, FString::Printf(TEXT("CAM STATUS: Sweeping (Dist: %.0f)"), BenchmarkCamera->GetRelativeLocation().Size()));
    GEngine->AddOnScreenDebugMessage(6, 1.f, FColor::Green, FString::Printf(TEXT("TOTAL PROGRESS: %.1f%%"), TotalPercent));
    GEngine->AddOnScreenDebugMessage(7, 1.f, FColor::Green, FString::Printf(TEXT("GPU: %.2f ms | CPU: %.2f ms"), 
        FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), FPlatformTime::ToMilliseconds(GRenderThreadTime)));
}