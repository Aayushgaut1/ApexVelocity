#include "Track/ApexTrackManager.h"
#include "AI/ApexRacingLineSolver.h"
#include "ApexVelocity.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Track/ApexCheckpoint.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackSpline.h"

AApexTrackManager::AApexTrackManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AApexTrackManager::BeginPlay()
{
	Super::BeginPlay();
	InitializeCircuit();
}

void AApexTrackManager::InitializeCircuit()
{
	if (bIsInitialized)
	{
		return;
	}

	AutoDiscoverTrackSpline();
	if (!TrackSpline)
	{
		UE_LOG(LogApexVelocity, Warning, TEXT("ApexTrackManager could not find an AApexTrackSpline in level."));
		return;
	}

	if (Checkpoints.IsEmpty() && bAutoGenerateCheckpoints)
	{
		SpawnOrderedCheckpoints();
	}

	Checkpoints.Sort([](const AApexCheckpoint& A, const AApexCheckpoint& B)
	{
		return A.GetTrackDistanceCm() < B.GetTrackDistanceCm();
	});

	if (!RacingLineSolver)
	{
		RacingLineSolver = NewObject<UApexRacingLineSolver>(this, TEXT("RacingLineSolver"));
	}
	RacingLineSolver->BuildFromTrackSpline(TrackSpline);

	ConfigureVehicleTimingComponents();
	bIsInitialized = true;
}

void AApexTrackManager::AutoDiscoverTrackSpline()
{
	if (TrackSpline)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
		{
			TrackSpline = *It;
			break;
		}
	}
}

void AApexTrackManager::SpawnOrderedCheckpoints()
{
	UWorld* World = GetWorld();
	USplineComponent* Spline = TrackSpline ? TrackSpline->GetTrackSpline() : nullptr;
	if (!World || !Spline)
	{
		return;
	}

	const float TotalLength = Spline->GetSplineLength();
	const int32 Count = FMath::Max(2, AutoCheckpointCount);
	const float GateWidth = TrackSpline->GetTrackWidthCm() + 240.0f;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Dist = (TotalLength * static_cast<float>(Index)) / static_cast<float>(Count);
		const FVector Loc = Spline->GetLocationAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World);
		const FVector Forward = Spline->GetDirectionAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World).GetSafeNormal();
		const FVector Up = Spline->GetUpVectorAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::World).GetSafeNormal();
		const FRotator Rot = FRotationMatrix::MakeFromXZ(Forward, Up).Rotator();

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (AApexCheckpoint* CP = World->SpawnActor<AApexCheckpoint>(Loc, Rot, SpawnParams))
		{
			const bool bFinish = (Index == 0);
			CP->ConfigureCheckpoint(Index, bFinish, Dist, GateWidth);
			Checkpoints.Add(CP);
		}
	}
}

void AApexTrackManager::ConfigureVehicleTimingComponents()
{
	UWorld* World = GetWorld();
	if (!World || Checkpoints.IsEmpty())
	{
		return;
	}

	const int32 TotalCP = Checkpoints.Num();
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (UApexLapTimingComponent* TimingComp = It->FindComponentByClass<UApexLapTimingComponent>())
		{
			TimingComp->ConfigureCheckpoints(TotalCP);
		}
	}
}

FTransform AApexTrackManager::GetGridSpawnTransform(int32 GridSlotIndex) const
{
	if (TrackSpline)
	{
		return TrackSpline->GetStartingGridTransform(GridSlotIndex);
	}
	return GetActorTransform();
}
