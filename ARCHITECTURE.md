# Apex Velocity — Technical Architecture

## 1. Overview
**Apex Velocity** is a native Unreal Engine 5 C++ and Blueprint Formula-style racing simulator targeting Windows PC (DirectX 12, Shader Model 6).

---

## 2. Module & Plugin Architecture

### Primary Game Module (`ApexVelocity`)
Defined in `ApexVelocity.uproject` and `Source/ApexVelocity/ApexVelocity.Build.cs`:
- **Public Dependencies:** `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `ChaosVehicles`, `PhysicsCore`, `Niagara`, `NetCore`, `UMG`
- **Private Dependencies:** `Slate`, `SlateCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`

### Enabled Plugins
- `ChaosVehiclesPlugin` — Wheeled vehicle physics foundation
- `EnhancedInput` — Action-based input mapping contexts (wheel/gamepad/keyboard)
- `Niagara` — Tire smoke, sparks, rain spray, and exhaust/wake particles
- `OnlineSubsystem` & `OnlineSubsystemUtils` — Session discovery and multiplayer networking

---

## 3. Source Directory Layout

```text
Source/
├── ApexVelocity.Target.cs
├── ApexVelocityEditor.Target.cs
└── ApexVelocity/
    ├── ApexVelocity.Build.cs
    ├── ApexVelocity.h
    ├── ApexVelocity.cpp
    ├── Public/
    │   ├── Core/          # GameMode, GameState, PlayerController, PlayerState (Phase 2)
    │   ├── Vehicle/       # Formula pawn, Chaos movement extension, suspension, aero, camera (Phase 3)
    │   ├── Track/         # Splines, checkpoints, finish line, sector triggers (Phase 4)
    │   ├── Racing/        # Race rules, timing, penalties, standings (Phase 5)
    │   ├── AI/            # Racing line follower, overtaking/defending AI controller (Phase 6)
    │   ├── Networking/    # Session management, dedicated server hooks (Phase 8)
    │   └── UI/            # Telemetry HUD, race standings, lobby widgets (Phase 5/8)
    └── Private/
        ├── Core/
        ├── Vehicle/
        ├── Track/
        ├── Racing/
        ├── AI/
        ├── Networking/
        └── UI/
```

---

## 4. Core Gameplay Framework (Phase 2 Foundation)

- **`AApexGameModeBase`** (`Core/ApexGameModeBase.h/.cpp`): Server-authoritative default game mode configured in `Config/DefaultEngine.ini`. Binds `AApexGameStateBase`, `AApexPlayerController`, and `AApexPlayerState`.
- **`AApexGameStateBase`** (`Core/ApexGameStateBase.h/.cpp`): Replicated session state container (to be extended with race state machine, countdown, and lap limits).
- **`AApexPlayerController`** (`Core/ApexPlayerController.h/.cpp`): Local player controller integrating `UEnhancedInputLocalPlayerSubsystem` and `DefaultInputMappingContext`.
- **`AApexPlayerState`** (`Core/ApexPlayerState.h/.cpp`): Replicated per-driver telemetry and race timing container.

---

## 5. Physics, Rendering & Scalability Decisions

1. **Deterministic High-Speed Physics:** Async physics substepping (`MaxSubstepDeltaTime = 0.008333s`, `MaxSubsteps = 6`) in `Config/DefaultEngine.ini` prevents tire/suspension integration instability at 300+ km/h Formula speeds.
2. **Rendering Pipeline:** DX12 + SM6 with Nanite, Virtual Shadow Maps, Software Lumen, and TSR tuned for 8 GB VRAM GPUs (`r.Streaming.PoolSize = 3072`, `r.Lumen.HardwareRayTracing = False`).
3. **Multiplayer-Ready Foundations:** Core classes follow UE5's `GameMode` (server-only) / `GameState` & `PlayerState` (replicated) separation from Phase 2 onward so Phase 8 replication integrates without refactoring core architecture.
