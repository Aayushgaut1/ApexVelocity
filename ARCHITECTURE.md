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
    │   ├── Expansion/     # Circuits, car specs, tires/pits, championship & career (Phase 9)
    │   └── UI/            # Telemetry HUD, minimap, race standings, lobby widgets (Phase 5/8/9)
    └── Private/
        ├── Core/
        ├── Vehicle/
        ├── Track/
        ├── Racing/
        ├── AI/
        ├── Networking/
        ├── Expansion/
        └── UI/
```

---

## 4. Core Gameplay Framework (Phase 2 Foundation)

- **`AApexGameModeBase`** (`Core/ApexGameModeBase.h/.cpp`): Server-authoritative default game mode configured in `Config/DefaultEngine.ini`. Binds `AApexGameStateBase`, `AApexPlayerController`, `AApexPlayerState`, and `AApexFormulaVehicle` as `DefaultPawnClass`.
- **`AApexGameStateBase`** (`Core/ApexGameStateBase.h/.cpp`): Replicated session state container (to be extended with race state machine, countdown, and lap limits).
- **`AApexPlayerController`** (`Core/ApexPlayerController.h/.cpp`): Local player controller integrating `UEnhancedInputLocalPlayerSubsystem` and `DefaultInputMappingContext`.
- **`AApexPlayerState`** (`Core/ApexPlayerState.h/.cpp`): Replicated per-driver telemetry and race timing container.

---

## 5. Formula Vehicle Foundation (Phase 3)

- **`UApexFormulaWheelBase` / `UApexFormulaFrontWheel` / `UApexFormulaRearWheel`** (`Vehicle/ApexFormulaWheel.h/.cpp`):
  - 18-inch Formula slick wheel profiles (`36.0 cm` radius, `30.5 cm` front / `40.5 cm` rear width, `10.5 kg` / `12.5 kg` wheel mass).
  - Newton-calibrated `LateralSlipGraph` (`11,000 N` front / `12,500 N` rear peak lateral force before friction circle clip), pushrod suspension (`SpringRate = 320/360`, `SuspensionMaxRaise/Drop = 6.5 cm`, `SuspensionDampingRatio = 0.65`), and split carbon brake capacity (`4200 Nm` front / `3300 Nm` rear).
- **`UApexVehicleMovementComponent`** (`Vehicle/ApexVehicleMovementComponent.h/.cpp`):
  - Extends `UChaosWheeledVehicleMovementComponent` with a `798 kg` Formula chassis, `Z = 28 cm` CG height (`CenterOfMassOverride = (-10, 0, 28)`), `15,000 RPM` hybrid torque curve (`680 Nm` peak), 8-speed sequential gearbox (`0.04s` shift time), and Ackermann speed-sensitive steering.
  - Adds Drag Reduction System (`SetDRSEnabled` / `ToggleDRS` with auto-cancel on braking, throttle lift, or `< 100 km/h`), runtime front/rear brake bias tuning (`[0.48 .. 0.64]`), ABS/TC/auto-shift toggles, missing-mesh safety in `CanCreateVehicle()`, and `FApexVehicleTelemetry`.
- **`AApexFormulaVehicle`** (`Vehicle/ApexFormulaVehicle.h/.cpp`):
  - Extends `AWheeledVehiclePawn` using `UApexVehicleMovementComponent` subobject override, 4-wheel bone bindings (`Wheel_FL`, `Wheel_FR`, `Wheel_RL`, `Wheel_RR`), 4 switchable cameras (`TCam`, `Cockpit`, speed-reactive FOV `Chase`, `Nose`) + `RearCamera` look-back, and Enhanced Input bindings with transient keyboard/gamepad fallback.
- **Content Assets (`Content/ApexVelocity/`):**
  - `Input/IMC_FormulaDriving` and 10 `IA_*` actions (`IA_Throttle`, `IA_Brake`, `IA_Steer`, `IA_Handbrake`, `IA_GearUp`, `IA_GearDown`, `IA_CycleCamera`, `IA_DRS`, `IA_LookBack`, `IA_ResetVehicle`).
  - `Vehicles/SKM_ApexFormulaCar` (5-bone `+X` forward Formula rig), `Vehicles/PA_ApexFormulaCar` (`Root_Chassis` collision box), `Vehicles/BP_ApexFormulaVehicle`, and `Blueprints/BP_ApexGameMode`.

---

## 6. Test Circuit & Lap Timing Architecture (Phase 4)

- **`AApexTrackSpline`** (`Track/ApexTrackSpline.h/.cpp`):
  - Closed-loop `USplineComponent` (`~1.77 km` test circuit) paired with `UProceduralMeshComponent` generating 4 complex-collision sections: main asphalt (`14 m` wide), alternating red/white rumble curbs (`1.2 m` wide, `+3 cm`), runoff aprons (`4.2 m`), and perimeter safety barriers (`1.6 m` tall).
  - Provides `GetStartingGridTransform(GridSlotIndex)` (staggered 2x2 Formula grid), `GetDistanceAlongTrack`, `GetSignedLateralOffset`, and `IsWithinTrackLimits`.
- **`AApexCheckpoint`** (`Track/ApexCheckpoint.h/.cpp`):
  - `UBoxComponent` overlap volume (`CheckpointIndex`, `bIsFinishLine`, `TrackDistanceCm`) with non-colliding gantry pylons and finish-line banner.
- **`UApexLapTimingComponent`** (`Track/ApexLapTimingComponent.h/.cpp`):
  - Attached to `AApexFormulaVehicle`; enforces ordered checkpoint progression (`0 -> 1 -> ... -> N-1 -> 0`), rejects shortcuts/reverse crossings, records sector splits (`FApexLapRecord`), formats millisecond times (`MM:SS.mmm`), tracks `BestLapTimeSeconds` (ignoring invalidated laps), and syncs `AApexPlayerState`.
- **`AApexTrackManager`** (`Track/ApexTrackManager.h/.cpp`):
  - Links `AApexTrackSpline` and auto-generates/sorts ordered `AApexCheckpoint` gates along the loop, configuring vehicle `UApexLapTimingComponent` instances.
  - Integrated with `AApexGameModeBase::RestartPlayer` to spawn players onto staggered starting grid slots (`P1`, `P2`, ...).
- **Content Assets (`Content/ApexVelocity/`):**
  - `Materials/M_TrackVertexColor` and `Maps/L_TestCircuit` (set as `GameDefaultMap` and `EditorStartupMap` in `Config/DefaultEngine.ini`).

---

## 7. Racing System & UMG HUD Architecture (Phase 5)

- **`ApexRaceTypes.h`** (`Racing/ApexRaceTypes.h`):
  - Defines `EApexRacePhase` (`WaitingToStart`, `Countdown`, `Racing`, `Finished`), `EApexPenaltyType` (`None`, `Warning`, `LapInvalidation`, `TimePenalty`), `FApexPenaltyRecord`, and `FApexDriverStanding`.
- **`AApexGameModeBase` & Launch Lock** (`Core/ApexGameModeBase.h/.cpp`, `Vehicle/ApexVehicleMovementComponent.h/.cpp`):
  - Server-authoritative race controller parsing `?Laps=N` in `InitGame`, driving the 5-light red start gantry countdown (`CountdownLightIntervalSeconds`, `LightsOutHoldDelaySeconds`), locking Chaos wheel/throttle launch via `UApexVehicleMovementComponent::SetRaceStartLocked(true)` until Lights Out, computing monotonic closed-loop progress across the finish seam, updating live gaps/intervals, classifying finishers by `EffectiveRaceTimeSeconds` (`TotalRaceTimeSeconds + PenaltySeconds`), and supporting in-place `RestartCurrentRace()`.
- **`AApexGameStateBase` & `AApexPlayerState`** (`Core/ApexGameStateBase.h/.cpp`, `Core/ApexPlayerState.h/.cpp`):
  - Replicate `RacePhase`, `CountdownLightsLit`, `bLightsOut`, `TotalRaceLaps`, `RaceElapsedTimeSeconds`, `Standings`, `RacePosition`, `CompletedLaps`, `bCurrentLapValid`, `TrackLimitWarnings`, `TotalPenaltySeconds`, `EffectiveFinishTimeSeconds`, and `PenaltyHistory` with `OnRep_*` delegates (`OnRacePhaseChanged`, `OnCountdownLightsChanged`, `OnStandingsUpdated`, `OnStewardAlert`).
- **`UApexTrackLimitsComponent`** (`Racing/ApexTrackLimitsComponent.h/.cpp`):
  - Attached to `AApexFormulaVehicle`; monitors lateral position against `AApexTrackSpline::IsWithinTrackLimits` above `MinimumSpeedKMH` (`20 km/h`) with re-entry debouncing (`ReentryRearmSeconds = 0.25s`), invalidates active laps immediately via `UApexLapTimingComponent::InvalidateCurrentLap()`, grants `MaxFreeWarnings = 3`, and adds `+5.0s` penalties beyond free warnings.
- **UMG Broadcast UI & Controller Integration** (`UI/ApexRaceHUDWidget.h/.cpp`, `UI/ApexRaceResultsWidget.h/.cpp`, `Core/ApexPlayerController.h/.cpp`):
  - `UApexRaceHUDWidget` constructs a 5-pod start gantry, top-left position/lap/timing/standings panel, steward alert toast banner, and bottom-right digital gear/speed/RPM/pedal/DRS/G-force cluster in pure C++ `RebuildWidget()` so it works cleanly without Blueprint asset dependencies.
  - `UApexRaceResultsWidget` opens automatically on `EApexRacePhase::Finished`, builds sorted classification rows (`POS`, `DRIVER`, `LAPS`, `BEST LAP`, `PENALTY`, `TOTAL TIME`, `GAP`), and provides `RESTART RACE` and `HIDE OVERLAY` actions.

---

## 8. AI Opponents & Racecraft Architecture (Phase 6)

- **`ApexAITypes.h`** (`AI/ApexAITypes.h`):
  - Defines `EApexAIDifficulty` (`Rookie`, `Amateur`, `Pro`, `Champion`, `Legend`), `EApexAIBehaviorState` (`RacingLine`, `Overtaking`, `Defending`, `Recovering`), `FApexAIDifficultyConfig::ForDifficulty()`, `FApexRacingLineNode`, and `FApexAIDrivingCommand`.
- **`UApexRacingLineSolver`** (`AI/ApexRacingLineSolver.h/.cpp`):
  - Precomputes closed-loop racing line nodes (`BuildFromTrackSpline`) cached on `AApexTrackManager::GetRacingLineSolver()`. Evaluates signed curvature, applies 4-pass circular smoothing for out-in-out apex lateral offsets bounded safely inside barriers (`MaxUsableHalfWidthCm`), solves grip-limited corner speeds (`2.55G` lateral budget), and runs forward acceleration (`1.05G`) + 2-pass backward braking (`2.35G`) wraparound passes to generate continuous braking zones.
- **`AApexAIController`** (`AI/ApexAIController.h/.cpp`):
  - Sets `bWantsPlayerState = true` so every AI driver gets a replicated `AApexPlayerState` participating seamlessly in `AApexGameStateBase::Standings`, steward track-limit alerts, and post-race results.
  - Executes speed-reactive look-ahead pure-pursuit steering (`7.5..34 m`), braking horizon speed anticipation + trail-braking pressure tapering under steering lock, straight-line DRS activation, wheel-to-wheel side-by-side spatial separation, overtaking gap selection + headway speed matching, inside-line defending against closing chasers, and automatic centerline recovery if wedged (`< 8 km/h` for `2.75s`).
- **Grid Integration (`AApexGameModeBase`):**
  - Spawns `AIOpponentCount` AI Formula drivers (`?AI=N`, `SetAIOpponentCount`, `SetAIDifficulty`) onto staggered grid slots behind/beside players, synchronizes countdown launch locks, and completes the session cleanly once all human drivers cross the finish line (or all AI drivers in headless AI-only runs).

---

## 9. Graphics, VFX, Weather & Profiling Architecture (Phase 7)

- **PBR Materials & Weather MPC (`Content/ApexVelocity/Materials/`):**
  - `MPC_ApexWeather` exposes global `Wetness` and `RainIntensity` scalars consumed by `M_TrackVertexColor` (modulating roughness `0.56..0.78 -> 0.11` and darkening tarmac albedo for glossy Software Lumen wet reflections).
  - Curated PBR materials: `M_ApexCarLivery`, `M_ApexCarbonFiber`, `M_ApexTitanium`, `M_ApexBrakeDiscGlow`, `M_ApexEmissiveLight`, `M_ApexSkidMark`, `M_ApexArchitectureConcrete`, and `M_ApexGrassTerrain`.
- **Formula Car Detailing & Niagara VFX (`Graphics/ApexVehicleVisualsComponent.h/.cpp`):**
  - Attached to `AApexFormulaVehicle` (`NoCollision`, preserving Chaos 5-bone simulation); mounts Nanite `SM_ApexFormulaBody` & animated `SM_ApexRearWingFlap` (`0 -> +24 deg` DRS actuation), 4 `SM_ApexBrakeDisc` rotors with thermal `BrakeHeatGlow`, strobe rear rain/brake light, dynamic team liveries (`ApplyTeamLivery`), and Niagara emitters (`NS_TireSmoke`, `NS_FloorSparks`, `NS_RainSpray`).
- **World-Space Tire Marks (`Graphics/ApexSkidMarkComponent.h/.cpp`):**
  - Fixed-budget 240-quad `UProceduralMeshComponent` ring buffer laying continuous front/rear rubber ribbons along wheel contact points during slip/lockup/high-G cornering.
- **Dynamic Weather (`Graphics/ApexWeatherManager.h/.cpp`):**
  - Drives `EApexWeatherCondition` (`Clear`, `Overcast`, `LightRain`, `HeavyRain` + `?Weather=` URL option), smoothly interpolating `MPC_ApexWeather`, sun/fog atmosphere, camera-following `NS_RainPrecipitation`, and `UApexVehicleMovementComponent::SetWeatherGripScale(1.0 -> 0.85)`.
- **Nanite Environment & Scalability (`Graphics/ApexGraphicsProfileLibrary.h/.cpp`):**
  - `L_TestCircuit.umap` upgraded with Software Lumen golden-hour lighting (`DirectionalLight`, `SkyLight` real-time capture, `SkyAtmosphere`, `VolumetricCloud`, `ExponentialHeightFog`, `PostProcessVolume`) and Nanite trackside architecture (`SM_ApexGrandstand`, `SM_ApexPitBuilding`, `SM_ApexStartGantry`, `SM_ApexTrackLightTower`, `SM_ApexGroundBowl`).
  - `UApexGraphicsProfileLibrary::ApplyGraphicsQualityPreset` manages RTX 4060 8 GB VRAM presets (`Medium`, `High`, `ApexUltra`) and `GetGraphicsPerformanceSnapshot` reports active Lumen/VSM/Nanite/TSR/streaming pool state.

---

## 10. Online Multiplayer & Dedicated Server Architecture (Phase 8)

- **Online Sessions (`Networking/ApexNetworkTypes.h`, `Networking/ApexSessionSubsystem.h/.cpp`):**
  - `UGameInstanceSubsystem` wrapping `OnlineSubsystem` (`DefaultPlatformService=Null` configured in `Config/DefaultEngine.ini` with `bInitServerOnClient=true` and `60 Hz` `IpNetDriver`) for `HostRaceSession`, `FindRaceSessions`, `JoinRaceSessionByIndex`, `JoinServerByAddress`, `StartMultiplayerRace` (`ServerTravel`), and `DestroyCurrentSession`.
- **Replication & Server RPCs:**
  - `AApexFormulaVehicle`: `bReplicates=true`, `SetReplicateMovement(true)`, `60/30 Hz` net update frequency, replicated `ReplicatedTeamLiveryIndex` (`OnRep_TeamLiveryIndex`), `bReplicatedDRSActive`, `bReplicatedWheelSlipping`, `ReplicatedSteerInput`, `ReplicatedBrakeInput`, `ReplicatedSpeedKMH`, and `ReplicatedNormalizedRPM` driving `ROLE_SimulatedProxy` animations in `UApexVehicleVisualsComponent`, plus `ServerSetDRSActive` and `ServerRequestResetVehicle` RPCs.
  - `AApexPlayerState` & `AApexGameStateBase`: replicate `bIsLobbyReady`, `bIsSessionHost`, `SelectedTeamIndex`, `ConnectionStatus`, `bIsLobbyMode`, `SessionDisplayName`, `MaxSessionPlayers`, and `LobbyPlayers`.
- **Server-Authoritative Lobby & Disconnect Handling (`AApexGameModeBase`):**
  - Supports `?Lobby=1`, `?MaxPlayers=N`, and `?SessionName=...`, holding countdown in `WaitingToStart` until `StartRaceFromLobby()`.
  - `RegisterHumanPlayer` (`PostLogin`) assigns session host and distinct default team liveries; `HandlePlayerDisconnect` (`Logout`) marks drivers `Disconnected`, promotes the next connected human to host if needed, and excludes disconnected drivers from blocking race finish classification.
- **Dedicated Server & Lobby UI:**
  - `Source/ApexVelocityServer.Target.cs` defines the standalone `Server` target; UI/scalability setup skips automatically on dedicated servers.
  - `UApexMultiplayerLobbyWidget` (`L` key toggle in `AApexPlayerController`) provides Host LAN, Find Sessions, Join by IP, Ready Toggle, Team Cycle, Start Race, and live driver roster.

---

## 11. Expansion Architecture (Phase 9)

- **Shared Types (`Expansion/ApexExpansionTypes.h`):**
  - Defines `EApexCircuitId`, `EApexCarSpecId`, `EApexTireCompound`, `EApexCareerTier`, `FApexCircuitDefinition`, `FApexCarSpecDefinition`, `FApexChampionshipEntry`, and `FApexCareerProfile`.
- **Circuit Catalog & Dynamic Layouts (`Expansion/ApexCircuitCatalog.h/.cpp`, `Track/ApexTrackSpline.h/.cpp`):**
  - Defines 6 international-inspired closed-loop spline circuits (`Silverhurst`, `MonteRiviera`, `MonzaAutodromo`, `ArdennesSpa`, `SuzukaFigure`, `YasMarinaHarbour`) with `ParseCircuitId()` for URL selection (`?Circuit=<Name>` in `AApexGameModeBase::InitGame`) and runtime rebuild via `AApexTrackSpline::LoadCircuitLayout(EApexCircuitId)`.
- **Formula Car Specs (`Expansion/ApexCarCatalog.h/.cpp`, `Vehicle/ApexVehicleMovementComponent.h/.cpp`):**
  - Defines 5 aero/mass/powertrain specs (`ApexV6Standard`, `ApexV6LowDrag`, `ApexV6HighDownforce`, `ApexV6LightHybrid`, `ApexV6Endurance`) applied via `UApexVehicleMovementComponent::ApplyCarSpec()` with getters for active spec, base drag, and base downforce.
- **Tire Compounds, Wear, Thermal Window & Pit Stops (`Expansion/ApexTireAndPitComponent.h/.cpp`, `UI/ApexRaceHUDWidget.h/.cpp`):**
  - Attached to `AApexFormulaVehicle`; models 4 compounds (`Soft`, `Medium`, `Hard`, `Wet`), load-driven wear degradation, `85–105°C` optimal operating window, combined grip push (`UApexVehicleMovementComponent::SetTireWearGripScale` / `ReapplyCombinedWheelGrip`), `80 km/h` pit speed limiter, and timed `2.4s` pit stop tire changes. Surfaced live in `UApexRaceHUDWidget::TirePitText` (`TIRE <S/M/H/W> <%> <C> | PITS <N> / IN PIT / PIT REQ`).
- **Championship, Career & Dynamic Weather (`Expansion/ApexChampionshipSubsystem.h/.cpp`, `Graphics/ApexWeatherManager.h/.cpp`):**
  - `UApexChampionshipSubsystem` (`UGameInstanceSubsystem`) manages the 6-round FIA points calendar (`25/18/15/12/10/8/6/4/2/1 +1 FL`), sorted standings, and career XP, budget, wins, podiums, contracts, tier progression, and car-spec unlocks.
  - `AApexWeatherManager` adds `EnableDynamicWeatherCycle(bool, float)` and `AdvanceWeatherStage(float)` (enabled via `?DynamicWeather=1`) to evolve conditions smoothly from `Clear` through `HeavyRain` mid-race.

---

## 12. Physics, Rendering & Scalability Decisions

1. **Deterministic High-Speed Physics:** Async physics substepping (`MaxSubstepDeltaTime = 0.008333s`, `MaxSubsteps = 6`) in `Config/DefaultEngine.ini` prevents tire/suspension integration instability at 300+ km/h Formula speeds.
2. **Rendering Pipeline:** DX12 + SM6 with Nanite, Virtual Shadow Maps, Software Lumen, and TSR tuned for 8 GB VRAM GPUs (`r.Streaming.PoolSize = 3072`, `r.Lumen.HardwareRayTracing = False`).
3. **Multiplayer-Ready Foundations:** Core classes follow UE5's `GameMode` (server-only) / `GameState` & `PlayerState` (replicated) separation from Phase 2 onward so Phase 8 replication integrates without refactoring core architecture.
