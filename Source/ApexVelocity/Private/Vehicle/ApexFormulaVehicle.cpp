#include "Vehicle/ApexFormulaVehicle.h"
#include "Vehicle/ApexVehicleMovementComponent.h"
#include "Vehicle/ApexFormulaWheel.h"
#include "EngineUtils.h"
#include "Graphics/ApexSkidMarkComponent.h"
#include "Graphics/ApexVehicleVisualsComponent.h"
#include "Expansion/ApexTireAndPitComponent.h"
#include "Racing/ApexTrackLimitsComponent.h"
#include "Track/ApexLapTimingComponent.h"
#include "Track/ApexTrackManager.h"
#include "Track/ApexTrackSpline.h"
#include "Components/SplineComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Net/UnrealNetwork.h"

namespace
{
	UInputAction* CreateTransientInputAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, FName(Name), RF_Transient);
		Action->ValueType = ValueType;
		return Action;
	}
}

AApexFormulaVehicle::AApexFormulaVehicle(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UApexVehicleMovementComponent>(AWheeledVehiclePawn::VehicleMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(60.0f);
	SetMinNetUpdateFrequency(30.0f);
	SetNetCullDistanceSquared(225000000.0f); // 150 m full-rate sync radius

	if (USkeletalMeshComponent* VehicleMesh = GetMesh())
	{
		VehicleMesh->SetSimulatePhysics(true);
		VehicleMesh->SetCollisionProfileName(TEXT("Vehicle"));
		VehicleMesh->SetNotifyRigidBodyCollision(true);
		VehicleMesh->SetAngularDamping(0.45f);
		VehicleMesh->SetLinearDamping(0.02f);
	}

	LapTimingComponent = CreateDefaultSubobject<UApexLapTimingComponent>(TEXT("LapTimingComponent"));
	TrackLimitsComponent = CreateDefaultSubobject<UApexTrackLimitsComponent>(TEXT("TrackLimitsComponent"));
	VehicleVisualsComponent = CreateDefaultSubobject<UApexVehicleVisualsComponent>(TEXT("VehicleVisualsComponent"));
	SkidMarkComponent = CreateDefaultSubobject<UApexSkidMarkComponent>(TEXT("SkidMarkComponent"));
	TireAndPitComponent = CreateDefaultSubobject<UApexTireAndPitComponent>(TEXT("TireAndPitComponent"));

	ConfigureDefaultWheels();
	SetupCameraRig();
}

void AApexFormulaVehicle::ConfigureDefaultWheels()
{
	UApexVehicleMovementComponent* ApexMovement = GetApexMovement();
	if (!ApexMovement)
	{
		return;
	}

	struct FWheelInitEntry
	{
		TSubclassOf<UChaosVehicleWheel> WheelClass;
		FName BoneName;
		FVector Offset;
	};

	const FWheelInitEntry Entries[4] =
	{
		{ UApexFormulaFrontWheel::StaticClass(), TEXT("Wheel_FL"), FVector::ZeroVector },
		{ UApexFormulaFrontWheel::StaticClass(), TEXT("Wheel_FR"), FVector::ZeroVector },
		{ UApexFormulaRearWheel::StaticClass(),  TEXT("Wheel_RL"), FVector::ZeroVector },
		{ UApexFormulaRearWheel::StaticClass(),  TEXT("Wheel_RR"), FVector::ZeroVector }
	};

	ApexMovement->WheelSetups.SetNum(4);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		ApexMovement->WheelSetups[Index].WheelClass = Entries[Index].WheelClass;
		ApexMovement->WheelSetups[Index].BoneName = Entries[Index].BoneName;
		ApexMovement->WheelSetups[Index].AdditionalOffset = Entries[Index].Offset;
	}
}

void AApexFormulaVehicle::SetupCameraRig()
{
	USkeletalMeshComponent* RootMesh = GetMesh();

	// 1. Broadcast T-Cam (roll hoop POV cleanly above new airbox, Halo, helmet & front wheels)
	TCamSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("TCamSpringArm"));
	TCamSpringArm->SetupAttachment(RootMesh);
	TCamSpringArm->SetRelativeLocation(FVector(-26.0f, 0.0f, 134.0f));
	TCamSpringArm->TargetArmLength = 20.0f;
	TCamSpringArm->SetRelativeRotation(FRotator(-13.5f, 0.0f, 0.0f));
	TCamSpringArm->bDoCollisionTest = false;
	TCamSpringArm->bEnableCameraLag = false;

	TCamCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TCamCamera"));
	TCamCamera->SetupAttachment(TCamSpringArm, USpringArmComponent::SocketName);
	TCamCamera->SetFieldOfView(90.0f);

	// 2. Cockpit / Halo POV (elevated cleanly above Halo brow for clear steering wheel + front tyres view)
	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(RootMesh);
	CockpitCamera->SetRelativeLocation(FVector(6.0f, 0.0f, 90.5f));
	CockpitCamera->SetRelativeRotation(FRotator(-22.5f, 0.0f, 0.0f));
	CockpitCamera->SetFieldOfView(88.0f);

	// 3. Trailing Chase Camera
	ChaseSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseSpringArm"));
	ChaseSpringArm->SetupAttachment(RootMesh);
	ChaseSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 122.0f));
	ChaseSpringArm->TargetArmLength = 425.0f;
	ChaseSpringArm->SocketOffset = FVector(0.0f, 0.0f, 34.0f);
	ChaseSpringArm->SetRelativeRotation(FRotator(-10.5f, 0.0f, 0.0f));
	ChaseSpringArm->bDoCollisionTest = true;
	ChaseSpringArm->bEnableCameraLag = true;
	ChaseSpringArm->CameraLagSpeed = 18.0f;
	ChaseSpringArm->bEnableCameraRotationLag = true;
	ChaseSpringArm->CameraRotationLagSpeed = 16.0f;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(ChaseSpringArm, USpringArmComponent::SocketName);
	ChaseCamera->SetFieldOfView(ChaseBaseFOV);

	// 4. Nose / Front Wing Camera
	NoseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("NoseCamera"));
	NoseCamera->SetupAttachment(RootMesh);
	NoseCamera->SetRelativeLocation(FVector(170.0f, 0.0f, 42.0f));
	NoseCamera->SetRelativeRotation(FRotator(-1.5f, 0.0f, 0.0f));
	NoseCamera->SetFieldOfView(92.0f);

	// 5. Rear-View Mirror / Look-Back Camera
	RearCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("RearCamera"));
	RearCamera->SetupAttachment(RootMesh);
	RearCamera->SetRelativeLocation(FVector(-140.0f, 0.0f, 105.0f));
	RearCamera->SetRelativeRotation(FRotator(-4.0f, 180.0f, 0.0f));
	RearCamera->SetFieldOfView(90.0f);

	UpdateActiveCamera();
}

void AApexFormulaVehicle::BeginPlay()
{
	Super::BeginPlay();
	UpdateActiveCamera();

	if (LapTimingComponent)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AApexTrackManager> It(World); It; ++It)
			{
				(*It)->InitializeCircuit();
				LapTimingComponent->ConfigureCheckpoints((*It)->GetTotalCheckpoints());
				break;
			}
		}
	}

	ResolveTrackSpline();
}

void AApexFormulaVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateChaseCameraFOV(DeltaSeconds);
	UpdateStabilityAndRecovery(DeltaSeconds);
	PollFallbackKeyboardInputs();

	if (HasAuthority())
	{
		if (const UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
		{
			const FApexVehicleTelemetry Tele = ApexMovement->GetVehicleTelemetry();
			bReplicatedDRSActive = Tele.bDRSActive;
			bReplicatedWheelSlipping = Tele.bWheelSlipping;
			ReplicatedSteerInput = Tele.Steering;
			ReplicatedBrakeInput = Tele.Brake;
			ReplicatedSpeedKMH = Tele.SpeedKMH;
			ReplicatedNormalizedRPM = Tele.NormalizedRPM;
		}
	}
}

void AApexFormulaVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AApexFormulaVehicle, ReplicatedTeamLiveryIndex);
	DOREPLIFETIME(AApexFormulaVehicle, bReplicatedDRSActive);
	DOREPLIFETIME(AApexFormulaVehicle, bReplicatedWheelSlipping);
	DOREPLIFETIME(AApexFormulaVehicle, ReplicatedSteerInput);
	DOREPLIFETIME(AApexFormulaVehicle, ReplicatedBrakeInput);
	DOREPLIFETIME(AApexFormulaVehicle, ReplicatedSpeedKMH);
	DOREPLIFETIME(AApexFormulaVehicle, ReplicatedNormalizedRPM);
}

void AApexFormulaVehicle::NotifyHit(
	UPrimitiveComponent* MyComp,
	AActor* Other,
	UPrimitiveComponent* OtherComp,
	bool bSelfMoved,
	FVector HitLocation,
	FVector HitNormal,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);

	USkeletalMeshComponent* VehicleMesh = GetMesh();
	if (!VehicleMesh || !VehicleMesh->IsSimulatingPhysics())
	{
		return;
	}

	// Clamp impact spin & vertical launch so a single bump never flips or traps the car
	const FVector AngVelDeg = VehicleMesh->GetPhysicsAngularVelocityInDegrees();
	FVector ClampedAng(
		FMath::Clamp(AngVelDeg.X, -18.0f, 18.0f),
		FMath::Clamp(AngVelDeg.Y, -18.0f, 18.0f),
		FMath::Clamp(AngVelDeg.Z, -72.0f, 72.0f));

	FVector LinVel = VehicleMesh->GetPhysicsLinearVelocity();
	if (LinVel.Z > 85.0f)
	{
		LinVel.Z = 85.0f;
	}

	// Lateral barrier or car-to-car contact: strip inward penetration speed, push gently outward,
	// and preserve forward tangent slide speed so the car glances off cleanly instead of sticking or looping.
	if (FMath::Abs(HitNormal.Z) < 0.45f && HitNormal.SizeSquared2D() > 0.25f)
	{
		const FVector Normal2D = HitNormal.GetSafeNormal2D();
		const FVector Tangent2D(-Normal2D.Y, Normal2D.X, 0.0f);
		const float NormalSpeed = FVector::DotProduct(LinVel, Normal2D);
		const float TangentSpeed = FVector::DotProduct(LinVel, Tangent2D);

		if (NormalSpeed < 0.0f)
		{
			const float OutwardBounce = FMath::Clamp(-NormalSpeed * 0.22f, 115.0f, 360.0f);
			const float KeptTangent = TangentSpeed * 0.86f;
			LinVel.X = Tangent2D.X * KeptTangent + Normal2D.X * OutwardBounce;
			LinVel.Y = Tangent2D.Y * KeptTangent + Normal2D.Y * OutwardBounce;
			ClampedAng.Z *= 0.45f;
		}
		else if (LinVel.Size2D() < 1100.0f)
		{
			LinVel += Normal2D * 110.0f;
		}
	}

	if (!ClampedAng.Equals(AngVelDeg, 0.5f))
	{
		VehicleMesh->SetPhysicsAngularVelocityInDegrees(ClampedAng);
	}
	VehicleMesh->SetPhysicsLinearVelocity(LinVel);

	// Ensure physics stays awake and transmission never drops into dead Neutral on impact
	VehicleMesh->WakeRigidBody();
	if (UApexVehicleMovementComponent* Move = GetApexMovement())
	{
		if (Move->GetCurrentGear() == 0 && !Move->IsRaceStartLocked())
		{
			Move->SetTargetGear(1, true);
		}
	}
}

AApexTrackSpline* AApexFormulaVehicle::ResolveTrackSpline()
{
	if (CachedTrackSpline.IsValid())
	{
		return CachedTrackSpline.Get();
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AApexTrackSpline> It(World); It; ++It)
		{
			CachedTrackSpline = *It;
			return *It;
		}
	}

	return nullptr;
}

void AApexFormulaVehicle::UpdateStabilityAndRecovery(float DeltaSeconds)
{
	USkeletalMeshComponent* VehicleMesh = GetMesh();
	UApexVehicleMovementComponent* Move = GetApexMovement();
	if (!VehicleMesh || !Move || !VehicleMesh->IsSimulatingPhysics())
	{
		return;
	}

	const float Dt = FMath::Max(0.0f, DeltaSeconds);

	// Guarantee race handbrake stays cleared once Lights Out
	if (!Move->IsRaceStartLocked() && Move->GetCurrentGear() == 0 && Move->GetSpeedKMH() < 20.0f)
	{
		Move->SetHandbrakeInput(false);
		Move->SetTargetGear(1, true);
	}

	// Respect post-recovery cooldown so consecutive contacts can never trigger a flip/teleport loop
	if (RecoveryCooldownSeconds > 0.0f)
	{
		RecoveryCooldownSeconds = FMath::Max(0.0f, RecoveryCooldownSeconds - Dt);
		FlippedTimerSeconds = 0.0f;
		OffTrackStuckTimerSeconds = 0.0f;
		return;
	}

	// 1. Track-boundary containment watchdog: recover cleanly onto centerline if pushed past barriers or below track
	if (AApexTrackSpline* Track = ResolveTrackSpline())
	{
		const FVector ActorLoc = GetActorLocation();
		FVector ClosestLoc;
		float SignedLatOffset = 0.0f;
		Track->GetClosestTrackPointInfo(ActorLoc, ClosestLoc, SignedLatOffset);

		const float BarrierHalfWidth = Track->GetBarrierHalfWidthCm();
		const float AbsLat = FMath::Abs(SignedLatOffset);
		const bool bFarOutsideBarrier = AbsLat > (BarrierHalfWidth + 55.0f);
		const bool bBeyondBarrierEdge = AbsLat > (BarrierHalfWidth + 10.0f);
		const bool bFellBelowTrack = (ActorLoc.Z - ClosestLoc.Z) < -180.0f;

		if (bFarOutsideBarrier || bFellBelowTrack)
		{
			ResetVehicleUpright();
			return;
		}
		if (bBeyondBarrierEdge)
		{
			OffTrackStuckTimerSeconds += Dt;
			if (OffTrackStuckTimerSeconds >= 0.15f)
			{
				ResetVehicleUpright();
				return;
			}
		}
		else
		{
			OffTrackStuckTimerSeconds = 0.0f;
		}
	}

	// 2. Anti-flip upright watchdog: snap cleanly onto nearest centerline (or upright in place if no track) with cooldown
	if (GetActorUpVector().Z < 0.74f)
	{
		FlippedTimerSeconds += Dt;
		if (FlippedTimerSeconds >= 0.30f)
		{
			ResetVehicleUpright();
			return;
		}
	}
	else
	{
		FlippedTimerSeconds = 0.0f;
	}
}

void AApexFormulaVehicle::PollFallbackKeyboardInputs()
{
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || !PC->IsLocalPlayerController() || PC->bShowMouseCursor)
	{
		return;
	}

	UApexVehicleMovementComponent* Move = GetApexMovement();
	if (!Move || Move->IsRaceStartLocked())
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const bool bEnhancedActive = (Now - LastEnhancedInputTime) < 0.18f;

	const bool bW = PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up);
	const bool bS = PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down);
	const bool bA = PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left);
	const bool bD = PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right);
	const bool bReset = PC->IsInputKeyDown(EKeys::R);
	const bool bDRS = PC->IsInputKeyDown(EKeys::F);
	const bool bCam = PC->IsInputKeyDown(EKeys::C);

	// Always recover forward gear immediately if player presses throttle while stuck in Neutral or slow Reverse
	if (bW && (Move->GetCurrentGear() == 0 || (Move->GetCurrentGear() < 0 && Move->GetSpeedKMH() < 25.0f)))
	{
		Move->SetHandbrakeInput(false);
		Move->SetTargetGear(1, true);
	}

	if (!bEnhancedActive)
	{
		if (bW)
		{
			Move->SetThrottleInput(1.0f);
			bFallbackThrottleActive = true;
		}
		else if (bFallbackThrottleActive)
		{
			Move->SetThrottleInput(0.0f);
			bFallbackThrottleActive = false;
		}

		if (bS)
		{
			Move->SetBrakeInput(1.0f);
			bFallbackBrakeActive = true;
		}
		else if (bFallbackBrakeActive)
		{
			Move->SetBrakeInput(0.0f);
			bFallbackBrakeActive = false;
		}

		const float SteerVal = (bD ? 1.0f : 0.0f) - (bA ? 1.0f : 0.0f);
		if (SteerVal != 0.0f)
		{
			Move->SetSteeringInput(SteerVal);
			bFallbackSteerActive = true;
		}
		else if (bFallbackSteerActive)
		{
			Move->SetSteeringInput(0.0f);
			bFallbackSteerActive = false;
		}

		if (bReset && !bPrevFallbackReset)
		{
			ResetVehicleUpright();
		}
		if (bDRS && !bPrevFallbackDRS)
		{
			Move->ToggleDRS();
		}
		if (bCam && !bPrevFallbackCam)
		{
			CycleCameraMode();
		}
	}

	bPrevFallbackReset = bReset;
	bPrevFallbackDRS = bDRS;
	bPrevFallbackCam = bCam;
}

void AApexFormulaVehicle::SetReplicatedTeamLivery(int32 NewTeamIndex)
{
	const int32 Normalized = FMath::Abs(NewTeamIndex) % 10;
	ReplicatedTeamLiveryIndex = Normalized;
	OnRep_TeamLiveryIndex();
}

void AApexFormulaVehicle::OnRep_TeamLiveryIndex()
{
	if (VehicleVisualsComponent)
	{
		VehicleVisualsComponent->ApplyTeamLivery(ReplicatedTeamLiveryIndex);
	}
}

void AApexFormulaVehicle::ServerSetDRSActive_Implementation(bool bEnable)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetDRSEnabled(bEnable);
		bReplicatedDRSActive = ApexMovement->IsDRSEnabled();
	}
}

void AApexFormulaVehicle::ServerRequestResetVehicle_Implementation()
{
	ResetVehicleUpright();
}

void AApexFormulaVehicle::UpdateChaseCameraFOV(float DeltaSeconds)
{
	if (bIsLookingBack)
	{
		return;
	}

	const UApexVehicleMovementComponent* ApexMovement = GetApexMovement();
	if (!ApexMovement)
	{
		return;
	}

	const FApexVehicleTelemetry Tele = ApexMovement->GetVehicleTelemetry();
	const float SpeedAlpha = FMath::Clamp(Tele.SpeedKMH / FMath::Max(1.0f, ChaseMaxFOVSpeedKMH), 0.0f, 1.0f);
	const float HighSpeedShake = (Tele.SpeedKMH > 250.0f)
		? FMath::Sin(GetWorld() ? GetWorld()->GetTimeSeconds() * 54.0f : 0.0f) * 0.45f * FMath::Clamp((Tele.SpeedKMH - 250.0f) / 100.0f, 0.0f, 1.0f)
		: 0.0f;

	if (ChaseCamera && ChaseSpringArm && CurrentCameraMode == EApexCameraMode::Chase)
	{
		const float TargetFOV = FMath::Lerp(ChaseBaseFOV, ChaseMaxSpeedFOV, FMath::Pow(SpeedAlpha, 0.85f));
		ChaseCamera->SetFieldOfView(FMath::FInterpTo(ChaseCamera->FieldOfView, TargetFOV, DeltaSeconds, 7.0f));

		const float LateralSway = FMath::Clamp(-Tele.LateralG * 4.2f, -14.0f, 14.0f);
		const float LongitudinalPull = FMath::Clamp(Tele.LongitudinalG * 3.5f, -9.0f, 9.0f);
		const FVector TargetSocketOffset(LongitudinalPull, LateralSway, 34.0f + HighSpeedShake);
		ChaseSpringArm->SocketOffset = FMath::VInterpTo(ChaseSpringArm->SocketOffset, TargetSocketOffset, DeltaSeconds, 9.0f);
	}
	else if (CockpitCamera && CurrentCameraMode == EApexCameraMode::Cockpit)
	{
		const float TargetHeadY = FMath::Clamp(Tele.LateralG * 0.9f, -2.5f, 2.5f);
		const float TargetHeadX = FMath::Clamp(6.0f - Tele.LongitudinalG * 1.1f, 3.0f, 8.5f);
		const FVector TargetLoc(TargetHeadX, TargetHeadY, 90.5f + HighSpeedShake * 0.45f);
		CockpitCamera->SetRelativeLocation(FMath::VInterpTo(CockpitCamera->GetRelativeLocation(), TargetLoc, DeltaSeconds, 12.0f));
	}
}

void AApexFormulaVehicle::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || !PC->IsLocalPlayerController())
	{
		return;
	}

	EnsureRuntimeInputDefaults();

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		if (VehicleMappingContext)
		{
			InputSubsystem->RemoveMappingContext(VehicleMappingContext);
			InputSubsystem->AddMappingContext(VehicleMappingContext, 1);
		}
	}
}

void AApexFormulaVehicle::EnsureRuntimeInputDefaults()
{
	if (!ThrottleAction)     { ThrottleAction = CreateTransientInputAction(this, TEXT("IA_Runtime_Throttle"), EInputActionValueType::Axis1D); }
	if (!BrakeAction)        { BrakeAction = CreateTransientInputAction(this, TEXT("IA_Runtime_Brake"), EInputActionValueType::Axis1D); }
	if (!SteerAction)        { SteerAction = CreateTransientInputAction(this, TEXT("IA_Runtime_Steer"), EInputActionValueType::Axis1D); }
	if (!HandbrakeAction)    { HandbrakeAction = CreateTransientInputAction(this, TEXT("IA_Runtime_Handbrake"), EInputActionValueType::Boolean); }
	if (!GearUpAction)       { GearUpAction = CreateTransientInputAction(this, TEXT("IA_Runtime_GearUp"), EInputActionValueType::Boolean); }
	if (!GearDownAction)     { GearDownAction = CreateTransientInputAction(this, TEXT("IA_Runtime_GearDown"), EInputActionValueType::Boolean); }
	if (!CycleCameraAction)  { CycleCameraAction = CreateTransientInputAction(this, TEXT("IA_Runtime_CycleCamera"), EInputActionValueType::Boolean); }
	if (!DRSAction)          { DRSAction = CreateTransientInputAction(this, TEXT("IA_Runtime_DRS"), EInputActionValueType::Boolean); }
	if (!LookBackAction)     { LookBackAction = CreateTransientInputAction(this, TEXT("IA_Runtime_LookBack"), EInputActionValueType::Boolean); }
	if (!ResetVehicleAction) { ResetVehicleAction = CreateTransientInputAction(this, TEXT("IA_Runtime_ResetVehicle"), EInputActionValueType::Boolean); }

	if (VehicleMappingContext)
	{
		return;
	}

	UInputMappingContext* RuntimeIMC = NewObject<UInputMappingContext>(this, TEXT("IMC_Runtime_FormulaVehicle"), RF_Transient);

	// Throttle & Brake (Keyboard + Gamepad Triggers)
	RuntimeIMC->MapKey(ThrottleAction, EKeys::W);
	RuntimeIMC->MapKey(ThrottleAction, EKeys::Up);
	RuntimeIMC->MapKey(ThrottleAction, EKeys::Gamepad_RightTriggerAxis);

	RuntimeIMC->MapKey(BrakeAction, EKeys::S);
	RuntimeIMC->MapKey(BrakeAction, EKeys::Down);
	RuntimeIMC->MapKey(BrakeAction, EKeys::Gamepad_LeftTriggerAxis);

	// Steering (A/D, Left/Right, Gamepad Left X)
	UInputModifierNegate* NegateSteer = NewObject<UInputModifierNegate>(RuntimeIMC);
	NegateSteer->bX = true;
	NegateSteer->bY = false;
	NegateSteer->bZ = false;

	FEnhancedActionKeyMapping& SteerLeftA = RuntimeIMC->MapKey(SteerAction, EKeys::A);
	SteerLeftA.Modifiers.Add(NegateSteer);
	FEnhancedActionKeyMapping& SteerLeftArrow = RuntimeIMC->MapKey(SteerAction, EKeys::Left);
	SteerLeftArrow.Modifiers.Add(NegateSteer);

	RuntimeIMC->MapKey(SteerAction, EKeys::D);
	RuntimeIMC->MapKey(SteerAction, EKeys::Right);
	RuntimeIMC->MapKey(SteerAction, EKeys::Gamepad_LeftX);

	// Sequential Shifting, Handbrake, DRS, Camera, Look Back, Reset
	RuntimeIMC->MapKey(GearUpAction, EKeys::E);
	RuntimeIMC->MapKey(GearUpAction, EKeys::LeftShift);
	RuntimeIMC->MapKey(GearUpAction, EKeys::Gamepad_FaceButton_Right);

	RuntimeIMC->MapKey(GearDownAction, EKeys::Q);
	RuntimeIMC->MapKey(GearDownAction, EKeys::LeftControl);
	RuntimeIMC->MapKey(GearDownAction, EKeys::Gamepad_FaceButton_Left);

	RuntimeIMC->MapKey(HandbrakeAction, EKeys::SpaceBar);
	RuntimeIMC->MapKey(HandbrakeAction, EKeys::Gamepad_FaceButton_Bottom);

	RuntimeIMC->MapKey(CycleCameraAction, EKeys::C);
	RuntimeIMC->MapKey(CycleCameraAction, EKeys::Gamepad_FaceButton_Top);

	RuntimeIMC->MapKey(DRSAction, EKeys::F);
	RuntimeIMC->MapKey(DRSAction, EKeys::Gamepad_RightShoulder);

	RuntimeIMC->MapKey(LookBackAction, EKeys::B);
	RuntimeIMC->MapKey(LookBackAction, EKeys::Gamepad_RightThumbstick);

	RuntimeIMC->MapKey(ResetVehicleAction, EKeys::R);

	VehicleMappingContext = RuntimeIMC;
}

void AApexFormulaVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	EnsureRuntimeInputDefaults();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AApexFormulaVehicle::HandleThrottle);
	EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleThrottle);
	EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Canceled, this, &AApexFormulaVehicle::HandleThrottle);

	EnhancedInput->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &AApexFormulaVehicle::HandleBrake);
	EnhancedInput->BindAction(BrakeAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleBrake);
	EnhancedInput->BindAction(BrakeAction, ETriggerEvent::Canceled, this, &AApexFormulaVehicle::HandleBrake);

	EnhancedInput->BindAction(SteerAction, ETriggerEvent::Triggered, this, &AApexFormulaVehicle::HandleSteer);
	EnhancedInput->BindAction(SteerAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleSteer);
	EnhancedInput->BindAction(SteerAction, ETriggerEvent::Canceled, this, &AApexFormulaVehicle::HandleSteer);

	EnhancedInput->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleHandbrakePressed);
	EnhancedInput->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleHandbrakeReleased);

	EnhancedInput->BindAction(GearUpAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleGearUpPressed);
	EnhancedInput->BindAction(GearUpAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleGearUpReleased);
	EnhancedInput->BindAction(GearDownAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleGearDownPressed);
	EnhancedInput->BindAction(GearDownAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleGearDownReleased);
	EnhancedInput->BindAction(CycleCameraAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleCycleCamera);
	EnhancedInput->BindAction(DRSAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleToggleDRS);

	EnhancedInput->BindAction(LookBackAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleLookBackPressed);
	EnhancedInput->BindAction(LookBackAction, ETriggerEvent::Completed, this, &AApexFormulaVehicle::HandleLookBackReleased);

	EnhancedInput->BindAction(ResetVehicleAction, ETriggerEvent::Started, this, &AApexFormulaVehicle::HandleResetVehicle);
}

UApexVehicleMovementComponent* AApexFormulaVehicle::GetApexMovement() const
{
	return Cast<UApexVehicleMovementComponent>(GetVehicleMovement());
}

void AApexFormulaVehicle::CycleCameraMode()
{
	const uint8 NextIndex = (static_cast<uint8>(CurrentCameraMode) + 1) % 4;
	SetCameraMode(static_cast<EApexCameraMode>(NextIndex));
}

void AApexFormulaVehicle::SetCameraMode(EApexCameraMode NewMode)
{
	CurrentCameraMode = NewMode;
	UpdateActiveCamera();
}

void AApexFormulaVehicle::UpdateActiveCamera()
{
	UCameraComponent* Cameras[5] =
	{
		TCamCamera,
		CockpitCamera,
		ChaseCamera,
		NoseCamera,
		RearCamera
	};

	UCameraComponent* TargetCamera = nullptr;
	if (bIsLookingBack)
	{
		TargetCamera = RearCamera;
	}
	else
	{
		switch (CurrentCameraMode)
		{
		case EApexCameraMode::TCam:    TargetCamera = TCamCamera; break;
		case EApexCameraMode::Cockpit: TargetCamera = CockpitCamera; break;
		case EApexCameraMode::Chase:   TargetCamera = ChaseCamera; break;
		case EApexCameraMode::Nose:    TargetCamera = NoseCamera; break;
		}
	}

	for (UCameraComponent* Cam : Cameras)
	{
		if (Cam)
		{
			Cam->SetActive(Cam == TargetCamera);
		}
	}
}

void AApexFormulaVehicle::ResetVehicleUpright()
{
	FlippedTimerSeconds = 0.0f;
	OffTrackStuckTimerSeconds = 0.0f;
	RecoveryCooldownSeconds = 0.75f;

	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->StopMovementImmediately();
		ApexMovement->SetHandbrakeInput(false);
		ApexMovement->SetBrakeInput(0.0f);
		ApexMovement->SetDRSEnabled(false);
		ApexMovement->SetTargetGear(1, true);
	}

	FVector ResetLoc = GetActorLocation() + FVector(0.0f, 0.0f, 38.0f);
	FRotator ResetRot(0.0f, GetActorRotation().Yaw, 0.0f);

	if (AApexTrackSpline* Track = ResolveTrackSpline())
	{
		if (const USplineComponent* Spline = Track->GetTrackSpline())
		{
			const float InputKey = Spline->FindInputKeyClosestToWorldLocation(GetActorLocation());
			const FVector CenterLoc = Spline->GetLocationAtSplineInputKey(InputKey, ESplineCoordinateSpace::World);
			const FVector ForwardDir = Spline->GetDirectionAtSplineInputKey(InputKey, ESplineCoordinateSpace::World).GetSafeNormal();
			const FVector UpDir = Spline->GetUpVectorAtSplineInputKey(InputKey, ESplineCoordinateSpace::World).GetSafeNormal();
			ResetLoc = CenterLoc + UpDir * 32.0f;
			ResetRot = FRotationMatrix::MakeFromXZ(ForwardDir, UpDir).Rotator();
		}
	}

	SetActorLocationAndRotation(ResetLoc, ResetRot, false, nullptr, ETeleportType::TeleportPhysics);

	if (USkeletalMeshComponent* VehicleMesh = GetMesh())
	{
		VehicleMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		VehicleMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		VehicleMesh->WakeRigidBody();
	}
}

void AApexFormulaVehicle::HandleThrottle(const FInputActionValue& Value)
{
	LastEnhancedInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetThrottleInput(FMath::Clamp(Value.Get<float>(), 0.0f, 1.0f));
	}
}

void AApexFormulaVehicle::HandleBrake(const FInputActionValue& Value)
{
	LastEnhancedInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetBrakeInput(FMath::Clamp(Value.Get<float>(), 0.0f, 1.0f));
	}
}

void AApexFormulaVehicle::HandleSteer(const FInputActionValue& Value)
{
	LastEnhancedInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetSteeringInput(FMath::Clamp(Value.Get<float>(), -1.0f, 1.0f));
	}
}

void AApexFormulaVehicle::HandleHandbrakePressed(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetHandbrakeInput(true);
	}
}

void AApexFormulaVehicle::HandleHandbrakeReleased(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetHandbrakeInput(false);
	}
}

void AApexFormulaVehicle::HandleGearUpPressed(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetChangeUpInput(true);
	}
}

void AApexFormulaVehicle::HandleGearUpReleased(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetChangeUpInput(false);
	}
}

void AApexFormulaVehicle::HandleGearDownPressed(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetChangeDownInput(true);
	}
}

void AApexFormulaVehicle::HandleGearDownReleased(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->SetChangeDownInput(false);
	}
}

void AApexFormulaVehicle::HandleCycleCamera(const FInputActionValue& Value)
{
	CycleCameraMode();
}

void AApexFormulaVehicle::HandleToggleDRS(const FInputActionValue& Value)
{
	if (UApexVehicleMovementComponent* ApexMovement = GetApexMovement())
	{
		ApexMovement->ToggleDRS();
		if (!HasAuthority())
		{
			ServerSetDRSActive(ApexMovement->IsDRSEnabled());
		}
	}
}

void AApexFormulaVehicle::HandleLookBackPressed(const FInputActionValue& Value)
{
	bIsLookingBack = true;
	UpdateActiveCamera();
}

void AApexFormulaVehicle::HandleLookBackReleased(const FInputActionValue& Value)
{
	bIsLookingBack = false;
	UpdateActiveCamera();
}

void AApexFormulaVehicle::HandleResetVehicle(const FInputActionValue& Value)
{
	if (HasAuthority())
	{
		ResetVehicleUpright();
	}
	else
	{
		ServerRequestResetVehicle();
	}
}
