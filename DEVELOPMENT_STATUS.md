# Apex Velocity — Development Status

**Last Updated:** 2026-12-19  
**Current Branch:** `feature/project-foundation`  
**GitHub Remote (`origin`):** `https://github.com/Aayushgaut1/ApexVelocity.git`  
**Current Phase:** Phase 7 (Graphics Completed & Verified on UE 5.9.0) — Ready for Phase 8 (Multiplayer)

---

## 1. Environment Inspection Report (Phase 1)

| Component | Detected Configuration | Status | Notes |
| :--- | :--- | :--- | :--- |
| **OS** | Microsoft Windows 11 Home Single Language (`10.0.26300`, Build `26300`, 64-bit) | Compatible | Supported by Unreal Engine 5. |
| **CPU** | AMD Ryzen 7 7840HS w/ Radeon 780M Graphics (8 Cores / 16 Threads) | Compatible | Good multi-core performance for C++ shader/code compilation. |
| **RAM** | 15.29 GB (~16 GB Physical) | Marginal / Caution | Meets UE5 minimum; 32 GB is recommended for large C++ builds + Lumen/Nanite editing. Recommend 32 GB Windows pagefile on SSD during builds. |
| **Primary GPU** | NVIDIA GeForce RTX 4060 Laptop GPU (8188 MiB / ~8 GB VRAM, Driver `610.91` / `32.0.16.1091`) | Compatible | Strong 1080p/1440p UE5 GPU; 8 GB VRAM requires tuned texture pool & software Lumen. |
| **Integrated GPU** | AMD Radeon 780M (512 MB reported AdapterRAM) | Note | Ensure Unreal Editor & packaged builds run on the NVIDIA RTX 4060 dGPU. |
| **Disk Space (`C:\`)** | 13.43 GB Free | **Keep Clear of DDC** | `UE-LocalDataCachePath` redirected to `E:\UnrealEngine\DDC`. |
| **Disk Space (`D:\`)** | 68.63 GB Free | Tight | Tight for full UE5 + DDC. |
| **Disk Space (`E:\`)** | 182.79 GB Free | **Recommended** | Hosts `UE_5.9`, `VisualStudio`, and `DDC`. |
| **Git** | `git version 2.51.0.windows.1` + `git-lfs/3.7.0` | Installed | Configured with `.gitignore` and `.gitattributes`. |
| **Unreal Engine 5** | Unreal Engine `5.9.0` (`++UE5+Release-5.9`, CL `61469031`) at `E:\UnrealEngine\UE_5.9` | **Installed & Verified** | Includes bundled `.NET 10.0` SDK for UBT; `EngineAssociation: "5.9"`. |
| **Visual Studio / C++ Tools** | Visual Studio Community 2022 (`17.14.47`, MSVC `14.44.35207`) at `E:\VisualStudio\2022\Community` | **Installed & Verified** | `isComplete: true`, `isLaunchable: true`, `Game development with C++` workload installed. |
| **Windows 10/11 SDK** | Windows 11 SDK `10.0.26100.0` (`C:\Program Files (x86)\Windows Kits\10`) | **Installed & Verified** | `Include` and `Lib` directories present. |
| **.NET SDK** | `.NET 8 SDK 8.0.428` (`C:\Program Files\dotnet\sdk`) | **Installed & Verified** | Ready for UnrealBuildTool & VS integration. |

### Recommended Graphics & Engine Settings for This Hardware
Configured in `Config/DefaultEngine.ini` and `Config/DefaultScalability.ini`:
- **RHI / Shader Model:** DirectX 12 (`DefaultGraphicsRHI_DX12`) + Shader Model 6 (`PCD3D_SM6`) for Nanite and Lumen support on RTX 4060.
- **Lumen:** Software Lumen (`r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`, `r.Lumen.HardwareRayTracing=False`) to preserve 8 GB VRAM headroom and maintain 60+ FPS.
- **Virtual Shadow Maps:** Enabled (`r.Shadow.Virtual.Enable=1`).
- **Nanite:** Enabled (`r.Nanite.ProjectEnabled=True`).
- **Anti-Aliasing / Upscaling:** Temporal Super Resolution (`r.AntiAliasingMethod=4`).
- **Texture Streaming Pool:** Capped at `3072 MB` (`2560 MB` at Medium/High scalability) to prevent VRAM thrashing on 8 GB VRAM.
- **Physics:** Async physics substepping enabled (`MaxSubstepDeltaTime=0.008333`, `MaxSubsteps=6`) for deterministic high-speed Formula vehicle dynamics.

---

## 2. Phase Checklist

- [x] **Phase 1 — Environment Inspection:** System specs, compilers, SDKs, UE5, disk space, and Git inspected and documented.
- [x] **Phase 2 — Project Creation:** Native UE5.9 C++ project (`ApexVelocity.uproject` bound to `5.9`), VS solution generated, `ApexVelocityEditor Win64 Development` compiled cleanly, and `-game` startup/shutdown (`ApexGameModeBase::StartPlay`) verified with exit code `0`.
- [x] **Phase 3 — Vehicle Foundation:** Implemented `UApexFormulaWheelBase`/`Front`/`Rear`, `UApexVehicleMovementComponent` (798 kg chassis, 15,000 RPM V6 hybrid curve, 8-speed sequential transmission, Ackermann steering, DRS aero toggle, brake bias, telemetry), `AApexFormulaVehicle` (4-mode camera rig + rear view + Enhanced Input), UE5 Input/Blueprint/SkeletalMesh/PhysicsAsset assets, and verified both `ApexVelocity.Vehicle.Foundation` and `ApexVelocity.Vehicle.PhysicsSimulation` tests (`TestExitCode: 0`).
- [x] **Phase 4 — Test Circuit:** Implemented `AApexTrackSpline` (1769.3 m closed-loop procedural asphalt/curbs/runoff/barriers + staggered grid & track-limit queries), `AApexCheckpoint`, `UApexLapTimingComponent` (ordered anti-shortcut progression, sector splits, millisecond formatting, best-lap tracking), `AApexTrackManager`, `AApexGameModeBase::RestartPlayer` grid spawning, `AApexPlayerState` replicated timing fields, `M_TrackVertexColor` material, and `L_TestCircuit.umap` (`GameDefaultMap` & `EditorStartupMap`). Verified `ApexVelocity.Track.CircuitAndLapTiming`, `ApexVelocity.Vehicle.*`, and `-game` `L_TestCircuit` boot (`ExitCode: 0`).
- [x] **Phase 5 — Racing System:** Implemented `ApexRaceTypes.h` (`EApexRacePhase`, `EApexPenaltyType`, `FApexPenaltyRecord`, `FApexDriverStanding`), `UApexTrackLimitsComponent` (track-limit excursion sensing, lap invalidation, debounced free warnings, and `+5.0s` penalty escalation), `AApexGameModeBase` race director (lights-out 5-pod countdown, launch-locked `UApexVehicleMovementComponent::SetRaceStartLocked`, configurable `TotalRaceLaps` + `?Laps=N` URL option, real-time spline progress standings + gap/interval timing, effective finish-time classification, `RestartCurrentRace`), replicated `AApexGameStateBase` & `AApexPlayerState` race state, programmatic UMG broadcast widgets (`UApexRaceHUDWidget`, `UApexRaceResultsWidget`) bound in `AApexPlayerController`, and verified all 4 `ApexVelocity.` automation tests (`TestExitCode: 0`) plus `-game` `L_TestCircuit?Laps=5` boot (`GameExitCode: 0`).
- [x] **Phase 6 — AI Opponents:** Implemented `ApexAITypes.h` (`EApexAIDifficulty` Rookie..Legend, `EApexAIBehaviorState`, `FApexAIDifficultyConfig`, `FApexRacingLineNode`, `FApexAIDrivingCommand`), `UApexRacingLineSolver` (354-node closed-loop curvature solver, multi-pass out-in-out apex lateral shifting within safe margins, physics grip limits + forward acceleration + backward braking passes cached on `AApexTrackManager`), `AApexAIController` (`bWantsPlayerState = true`, pure-pursuit look-ahead steering, trail-braking, wheel-to-wheel side-by-side spatial awareness, overtaking & inside-line defending, straight-line DRS, stuck recovery, ABS/TC/auto-shift config), and `AApexGameModeBase` AI grid spawning (`AIOpponentCount`, `?AI=N`, `SetAIDifficulty`, human-finisher race end trigger). Verified all 5 `ApexVelocity.` automation tests (`TestExitCode: 0`) and `-game` `L_TestCircuit?Laps=3?AI=5` boot (`GameExitCode: 0`).
- [x] **Phase 7 — Graphics:** Created `MPC_ApexWeather`, 9 PBR Materials (`M_TrackVertexColor` wet-reactive roughness, `M_ApexCarLivery`, `M_ApexCarbonFiber`, `M_ApexTitanium`, `M_ApexBrakeDiscGlow`, `M_ApexEmissiveLight`, `M_ApexSkidMark`, `M_ApexArchitectureConcrete`, `M_ApexGrassTerrain`), Nanite `StaticMesh` assets (`SM_ApexFormulaBody`, `SM_ApexRearWingFlap`, `SM_ApexGrandstand`, `SM_ApexPitBuilding`, `SM_ApexTrackLightTower`, `SM_ApexStartGantry`), `SM_ApexBrakeDisc`/`SM_ApexGroundBowl`, and 4 Niagara VFX systems (`NS_TireSmoke`, `NS_FloorSparks`, `NS_RainPrecipitation`, `NS_RainSpray`). Implemented `UApexVehicleVisualsComponent` (Nanite bodywork, articulated DRS flap, glowing brake rotors, rain strobe, team liveries, Niagara VFX), `UApexSkidMarkComponent` (ring-buffer rubber skid ribbons), `AApexWeatherManager` (`Clear..HeavyRain`, `?Weather=`, `MPC_ApexWeather` sync, sun/fog modulation, wet tire grip scaling), and `UApexGraphicsProfileLibrary` (RTX 4060 8 GB VRAM Lumen/VSM/TSR presets), plus upgraded `L_TestCircuit.umap` with Software Lumen atmosphere & trackside architecture. Verified all 6 `ApexVelocity.` automation tests (`TestExitCode: 0`) and `-game` `L_TestCircuit?Laps=3?AI=5?Weather=HeavyRain` boot (`GameExitCode: 0`).
- [ ] **Phase 8 — Multiplayer:** Next active milestone.
- [ ] **Phase 9 — Expansion**

---

## 3. Verification & Build Log

| Date | Milestone | Build Status | Notes |
| :--- | :--- | :--- | :--- |
| 2026-12-17 | Phase 1 Inspection | N/A | Inspected Windows 11, RTX 4060, Ryzen 7 7840HS, 15.29 GB RAM, disks, Git, VS BuildTools, Windows SDK, UE5. |
| 2026-12-17 | Phase 2 Project Foundation | **Not Built (Blocked)** | Missing Unreal Engine 5, Windows 10/11 SDK (`Include`/`Lib`), and complete VS 2022 C++ Game Development workload. |
| 2026-12-19 | C++ Toolchain Setup | **Not Built (UE5 Pending)** | Installed & verified VS 2022 Community (`17.14.47` on `E:\`), MSVC `14.44.35207`, Windows 11 SDK `10.0.26100.0`, and .NET 8 SDK `8.0.428`. |
| 2026-12-19 | Phase 2 Build & Smoke Test | **Succeeded (`ExitCode: 0`)** | Bound to UE `5.9.0`; added `ModuleDirectory` to `PublicIncludePaths`; built `ApexVelocityEditor Win64 Development` (10/10 actions, `UnrealEditor-ApexVelocity.dll`); verified `ApexVelocity` module, `ChaosVehicles`, `EnhancedInput`, `Niagara`, and `ApexGameModeBase::StartPlay` via `UnrealEditor-Cmd.exe -game`. |
| 2026-12-19 | Phase 3 Vehicle Foundation | **Succeeded (`ExitCode: 0`)** | Built `ApexVelocityEditor` with Vehicle C++ classes + Editor assets (`IMC_FormulaDriving`, 10 `IA_*`, `SKM_ApexFormulaCar`, `PA_ApexFormulaCar`, `BP_ApexFormulaVehicle`, `BP_ApexGameMode`). Passed `ApexVelocity.Vehicle.Foundation` and `ApexVelocity.Vehicle.PhysicsSimulation` (2.0s throttle: `1366.5 cm`, `49.4 km/h`, `5067 RPM`; steer yaw `0.10 -> 18.13 deg`; brake `56.2 -> 22.2 km/h`). |
| 2026-12-19 | Phase 4 Test Circuit | **Succeeded (`ExitCode: 0`)** | Migrated project to `E:\UnrealEngine\Projects\ApexVelocity`; built procedural spline circuit (`1769.3 m`), checkpoints, staggered starting grid, lap/sector timing, and `L_TestCircuit.umap`. Passed all 3 `ApexVelocity.` automation tests (`CircuitAndLapTiming`, `Foundation`, `PhysicsSimulation`) and `-game` `L_TestCircuit` load (`0.28s`, `BP_ApexGameMode_C`). |
| 2026-12-19 | Phase 5 Racing System | **Succeeded (`ExitCode: 0`)** | Built race countdown lights & launch lock, track limits steward & time penalties, live standings/intervals, configurable lap counts (`?Laps=N`), UMG broadcast HUD (`UApexRaceHUDWidget`) & post-race results (`UApexRaceResultsWidget`), and `ApexRacingSystemTests.cpp`. Passed all 4 `ApexVelocity.` automation tests (`TestExitCode: 0`, post-countdown speed `39.0 km/h`) and `-game` `L_TestCircuit?Laps=5` boot (`0.47s`, `TotalRaceLaps=5`). |
| 2026-12-19 | Phase 6 AI Opponents | **Succeeded (`ExitCode: 0`)** | Added `AIModule`; implemented `UApexRacingLineSolver` (`354` nodes, `116.7..330.0 km/h`, `480.3 cm` apex offset), `AApexAIController` (steering, trail-braking, DRS, overtaking/defending, 5 difficulty tiers), and `AApexGameModeBase` AI spawning (`?AI=N`). Passed all 5 `ApexVelocity.` tests (`TestExitCode: 0`, 6s AI run: `116.8 m`, `153.7 km/h`) and `-game` `L_TestCircuit?Laps=3?AI=5` boot (`0.51s`). |
| 2026-12-21 | Phase 7 Graphics | **Succeeded (`ExitCode: 0`)** | Authored 9 PBR materials, `MPC_ApexWeather`, 6 Nanite `StaticMesh`es, and 4 Niagara VFX systems; implemented `UApexVehicleVisualsComponent`, `UApexSkidMarkComponent`, `AApexWeatherManager`, `UApexGraphicsProfileLibrary`, and upgraded `L_TestCircuit.umap` with Software Lumen atmosphere + trackside architecture. Passed all 6 `ApexVelocity.` tests (`TestExitCode: 0`, `Pool=3072MB, ScreenPct=90%, SoftLumen=1, VSM=1, Nanite=1, TSR=1, SkidQuads=8`) and `-game` `L_TestCircuit?Laps=3?AI=5?Weather=HeavyRain` boot (`0.64s`). |
| 2026-12-21 | Live DX12 Playable Check | **Succeeded (`ExitCode: 0`)** | Verified live DX12 `-game` rendering on RTX 4060 Laptop GPU (`Chosen D3D12 Adapter Id = 0`). Fixed `TrackMesh` `Movable` mobility + dirty render state in `ApexTrackSpline`, fixed `M_TrackVertexColor` `PCD3D_SM6` graph (`Wetness` scalar param + `VertexColor` pin `""`), added `M_ApexTireRubber` (`used_with_skeletal_mesh=True`), fixed `NextGridSlotIndex` reset before `InitGame()`, calibrated physical sun/EV100 (`9.8`–`13.2`), and re-passed all 6/6 `ApexVelocity.` automation tests. |
| 2026-12-21 | Controls & Graphics Overhaul | **Succeeded (`ExitCode: 0`)** | Fixed missing `InputModifierNegate` on `A`/`Left` in `IMC_FormulaDriving`, enabled 8-speed automatic shifting + auto-reverse (`bReverseAsBrake = true`) + ABS/TC defaults + track-centerline `R` reset, switched `BP_ApexFormulaVehicle` default cam to `Chase`, sculpted `SM_ApexFormulaBody` & 28-segment `SM_ApexFormulaWheel` + round brake discs + corner tire barriers, fixed `ApexTrackSpline` front-facing quad winding (`0,3,2,1`) + white edge lines/checkered finish, added `r.EyeAdaptation.CachedLightingPreExposure=8`, and passed 6/6 `ApexVelocity.` tests + live DX12 frame check. |
