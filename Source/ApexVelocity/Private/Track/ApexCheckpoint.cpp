#include "Track/ApexCheckpoint.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Track/ApexLapTimingComponent.h"
#include "UObject/ConstructorHelpers.h"

AApexCheckpoint::AApexCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;
	TriggerBox->SetBoxExtent(FVector(150.0f, 1100.0f, 350.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	LeftPylonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftPylonMesh"));
	LeftPylonMesh->SetupAttachment(TriggerBox);
	LeftPylonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RightPylonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightPylonMesh"));
	RightPylonMesh->SetupAttachment(TriggerBox);
	RightPylonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	OverheadBannerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OverheadBannerMesh"));
	OverheadBannerMesh->SetupAttachment(TriggerBox);
	OverheadBannerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		LeftPylonMesh->SetStaticMesh(CubeFinder.Object);
		RightPylonMesh->SetStaticMesh(CubeFinder.Object);
		OverheadBannerMesh->SetStaticMesh(CubeFinder.Object);
	}

	UpdateVisualGantry(1520.0f);
}

void AApexCheckpoint::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &AApexCheckpoint::HandleTriggerBeginOverlap);
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AApexCheckpoint::HandleTriggerBeginOverlap);
	}
}

void AApexCheckpoint::ConfigureCheckpoint(int32 InCheckpointIndex, bool bInIsFinishLine, float InTrackDistanceCm, float InGateWidthCm)
{
	CheckpointIndex = FMath::Max(0, InCheckpointIndex);
	bIsFinishLine = bInIsFinishLine;
	TrackDistanceCm = InTrackDistanceCm;

	if (TriggerBox)
	{
		TriggerBox->SetBoxExtent(FVector(150.0f, FMath::Max(700.0f, InGateWidthCm * 0.65f), 350.0f));
	}
	UpdateVisualGantry(InGateWidthCm);
}

void AApexCheckpoint::UpdateVisualGantry(float GateWidthCm)
{
	const float HalfSpan = GateWidthCm * 0.5f + 60.0f;
	const float PylonHeight = 520.0f;

	if (LeftPylonMesh)
	{
		LeftPylonMesh->SetRelativeLocation(FVector(0.0f, -HalfSpan, PylonHeight * 0.5f));
		LeftPylonMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, PylonHeight / 100.0f));
	}
	if (RightPylonMesh)
	{
		RightPylonMesh->SetRelativeLocation(FVector(0.0f, HalfSpan, PylonHeight * 0.5f));
		RightPylonMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, PylonHeight / 100.0f));
	}
	if (OverheadBannerMesh)
	{
		OverheadBannerMesh->SetVisibility(bIsFinishLine);
		OverheadBannerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, PylonHeight));
		OverheadBannerMesh->SetRelativeScale3D(FVector(0.8f, (HalfSpan * 2.0f + 50.0f) / 100.0f, 0.9f));
	}
}

void AApexCheckpoint::HandleTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (UApexLapTimingComponent* TimingComp = OtherActor->FindComponentByClass<UApexLapTimingComponent>())
	{
		TimingComp->NotifyCheckpointCrossed(CheckpointIndex, bIsFinishLine);
	}
}
