# Apex Velocity — Master Task Tracker

## Phase 1 — Environment Inspection
- [x] Inspect Windows version, CPU, RAM, GPU/VRAM, disk space, Git, Visual Studio C++ tools, Windows SDK, and Unreal Engine installations
- [x] Report compatibility and recommended graphics/scalability settings
- [x] User / automated toolchain setup:
  - [x] Install Visual Studio 2022 Community (`17.14.47`, `Game development with C++`, MSVC `14.44.35207`) on `E:\VisualStudio\2022\Community`
  - [x] Install Windows 11 SDK (`10.0.26100.0`) and .NET 8 SDK (`8.0.428`)
  - [x] Install Unreal Engine `5.9.0` (`E:\UnrealEngine\UE_5.9`) and configure `UE-LocalDataCachePath` (`E:\UnrealEngine\DDC`)

## Repository & Version Control Setup
- [x] Verify Git initialization and clean working tree
- [x] Link GitHub remote `origin` (`https://github.com/Aayushgaut1/ApexVelocity.git`)
- [x] Create `feature/project-foundation` development branch
- [x] Configure Unreal Engine `.gitignore`
- [x] Initialize Git LFS (`git lfs install --local`) and configure `.gitattributes`
- [x] Create `DEVELOPMENT_STATUS.md`, `ARCHITECTURE.md`, and `TASKS.md`
- [x] Push `master` and `feature/project-foundation` to GitHub remote (`https://github.com/Aayushgaut1/ApexVelocity.git`)

## Phase 2 — Project Creation (Completed)
- [x] Initial project descriptor (`ApexVelocity.uproject`), configs (`Config/*.ini`), module build rules, and core C++ classes (`AApexGameModeBase`, `AApexGameStateBase`, `AApexPlayerController`, `AApexPlayerState`)
- [x] Associate `ApexVelocity.uproject` with installed UE `5.9`
- [x] Generate Visual Studio project files and compile `ApexVelocityEditor Win64 Development` (`UnrealEditor-ApexVelocity.dll`)
- [x] Verify `UnrealEditor-Cmd.exe` loads `ApexVelocity`, `ChaosVehicles`, `EnhancedInput`, `Niagara`, and `ApexGameModeBase::StartPlay` cleanly (`ExitCode: 0`)

## Phase 3 — Vehicle Foundation (Completed)
- [x] Formula racing vehicle Pawn (`AApexFormulaVehicle`) & Blueprint (`BP_ApexFormulaVehicle`, `BP_ApexGameMode`)
- [x] Custom Chaos vehicle movement component & physics tuning (`UApexVehicleMovementComponent`, DRS, brake bias, telemetry)
- [x] Front/rear Formula wheel configurations and Newton-calibrated tire slip curves (`UApexFormulaFrontWheel`, `UApexFormulaRearWheel`)
- [x] Steering (Ackermann), throttle (15k RPM hybrid curve), braking, 8-speed sequential transmission, and pushrod-style suspension tuning
- [x] Multi-camera system (`TCam`, `Cockpit`, speed-FOV `Chase`, `Nose`, `RearCamera`) & Enhanced Input mappings (`IMC_FormulaDriving` + 10 `IA_*` actions)
- [x] Rigged 5-bone Formula SkeletalMesh (`SKM_ApexFormulaCar`) + PhysicsAsset (`PA_ApexFormulaCar`) & verified Chaos physics automation tests (`ApexVelocity.Vehicle.Foundation`, `ApexVelocity.Vehicle.PhysicsSimulation`)

## Phase 4 — Test Circuit (Completed)
- [x] Drivable spline/procedural test circuit (`AApexTrackSpline`, `1769.3 m` closed loop, `L_TestCircuit.umap`, `M_TrackVertexColor`)
- [x] Staggered Formula starting grid slots (`GetStartingGridTransform` + `AApexGameModeBase::RestartPlayer`)
- [x] Track boundaries, alternating red/white curbs, runoff aprons, and 1.6 m safety barriers with collision
- [x] Ordered sector checkpoints & start/finish line gantry triggers (`AApexCheckpoint`, `AApexTrackManager`)
- [x] Lap counter, sector splits, anti-shortcut validation, millisecond timing, and `AApexPlayerState` sync (`UApexLapTimingComponent`)
- [x] Logical pit speed limiter & timed pit stop logic (`UApexTireAndPitComponent` in Phase 9; physical pit-lane box trigger volumes pending polish)

## Phase 5 — Racing System (Completed)
- [x] Lights-out race countdown sequence (`AApexGameModeBase` 5-pod countdown + `UApexVehicleMovementComponent::SetRaceStartLocked`)
- [x] Live race positions & interval timing (`FApexDriverStanding` sorted progress, gap to leader, interval ahead, `AApexGameStateBase::Standings`)
- [x] Telemetry & race HUD (`UApexRaceHUDWidget` + `AApexPlayerController` viewport & steward toast integration)
- [x] Track limits detection & time/grid penalties (`UApexTrackLimitsComponent` warnings, lap invalidation, `+5.0s` penalty escalation, effective-time classification)
- [x] Configurable lap counts & post-race results screen (`TotalRaceLaps`, `?Laps=N` URL option, `UApexRaceResultsWidget` + `RestartCurrentRace()`)

## Phase 6 — AI Opponents (Completed)
- [x] Spline-based optimal racing line & braking zone solver (`UApexRacingLineSolver` cached on `AApexTrackManager`)
- [x] AI steering, throttle, and trail-braking controller (`AApexAIController` + DRS & automatic 8-speed shifting)
- [x] Overtaking, defending, and spatial awareness avoidance (`EvaluateTrafficAndRacecraft`)
- [x] Configurable AI difficulty levels (`EApexAIDifficulty` Rookie..Legend, `AApexGameModeBase` `?AI=N` & `SetAIDifficulty`)

## Phase 7 — Graphics & Visual Polish (Completed)
- [x] High-detail Formula car chassis/wheel/cockpit assets & PBR materials (`SM_ApexFormulaBody`, `SM_ApexRearWingFlap`, `SM_ApexBrakeDisc`, `UApexVehicleVisualsComponent`, 9 PBR materials + `MPC_ApexWeather`)
- [x] Nanite trackside environment assets & Software Lumen lighting pass (`SM_ApexGrandstand`, `SM_ApexPitBuilding`, `SM_ApexStartGantry`, `SM_ApexTrackLightTower`, `SM_ApexGroundBowl`, `L_TestCircuit` atmosphere/Lumen)
- [x] Niagara tire smoke, skid marks, floor sparks, and weather/rain spray (`NS_*`, `UApexSkidMarkComponent`, `AApexWeatherManager`)
- [x] GPU/CPU profiling pass for RTX 4060 Laptop (`UApexGraphicsProfileLibrary`, `DefaultScalability.ini` & `ApexGraphicsAndVFXTests.cpp`)

## Phase 8 — Online Multiplayer (Completed)
- [x] Online Subsystem sessions & multiplayer lobby UI (`UApexSessionSubsystem`, `ApexNetworkTypes.h`, `UApexMultiplayerLobbyWidget`, `L` key toggle)
- [x] Server-authoritative race state & vehicle replication smoothing (`AApexFormulaVehicle` `60/30 Hz` + RPCs, `AApexPlayerState`/`AApexGameStateBase` lobby & connection replication)
- [x] Dedicated server build target & disconnect/rejoin handling (`ApexVelocityServer.Target.cs`, `PostLogin`/`Logout` host promotion & non-blocking finish, `ApexMultiplayerTests.cpp`)

## Phase 9 — Expansion (Completed)
- [x] Six international-inspired motorsport circuits (`UApexCircuitCatalog`, `AApexTrackSpline::LoadCircuitLayout`, `?Circuit=<Name>` URL option: `Silverhurst`, `MonteRiviera`, `MonzaAutodromo`, `ArdennesSpa`, `SuzukaFigure`, `YasMarinaHarbour`)
- [x] Multiple Formula car specs/liveries (`UApexCarCatalog` — 5 specs: `ApexV6Standard`, `ApexV6LowDrag`, `ApexV6HighDownforce`, `ApexV6LightHybrid`, `ApexV6Endurance` + `UApexVehicleMovementComponent::ApplyCarSpec`)
- [x] Championship & Career progression modes (`UApexChampionshipSubsystem` — 6-round FIA points `25/18/15/12/10/8/6/4/2/1 +1 FL`, standings sorting, career XP/budget/wins/podiums/contracts/tier/car unlocks)
- [x] Pit stops, compound tire wear/temperature, and dynamic weather (`UApexTireAndPitComponent` `Soft`/`Medium`/`Hard`/`Wet` compounds, `85–105°C` thermal window, `80 km/h` pit limiter, `2.4s` pit stop, `TirePitText` HUD readout, `AApexWeatherManager::EnableDynamicWeatherCycle` / `?DynamicWeather=1`, `ApexExpansionTests.cpp`)
