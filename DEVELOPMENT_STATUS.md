# Apex Velocity — Development Status

**Last Updated:** 2026-12-17  
**Current Branch:** `feature/project-foundation`  
**GitHub Remote (`origin`):** `https://github.com/Aayushgaut1/ApexVelocity.git`  
**Current Phase:** Phase 1 (Completed) / Git & LFS Setup (Completed) / Phase 2 (Awaiting User Approval & UE5/SDK Installation)

---

## 1. Environment Inspection Report (Phase 1)

| Component | Detected Configuration | Status | Notes |
| :--- | :--- | :--- | :--- |
| **OS** | Microsoft Windows 11 Home Single Language (`10.0.26300`, Build `26300`, 64-bit) | Compatible | Supported by Unreal Engine 5. |
| **CPU** | AMD Ryzen 7 7840HS w/ Radeon 780M Graphics (8 Cores / 16 Threads) | Compatible | Good multi-core performance for C++ shader/code compilation. |
| **RAM** | 15.29 GB (~16 GB Physical) | Marginal / Caution | Meets UE5 minimum; 32 GB is recommended for large C++ builds + Lumen/Nanite editing. Recommend 32 GB Windows pagefile on SSD during builds. |
| **Primary GPU** | NVIDIA GeForce RTX 4060 Laptop GPU (8188 MiB / ~8 GB VRAM, Driver `610.91` / `32.0.16.1091`) | Compatible | Strong 1080p/1440p UE5 GPU; 8 GB VRAM requires tuned texture pool & software Lumen. |
| **Integrated GPU** | AMD Radeon 780M (512 MB reported AdapterRAM) | Note | Ensure Unreal Editor & packaged builds run on the NVIDIA RTX 4060 dGPU. |
| **Disk Space (`C:\`)** | 18.24 GB Free (202.37 GB Used) | **Insufficient for UE5** | **Do NOT install UE5 or VS IDE onto `C:\`.** |
| **Disk Space (`D:\`)** | 68.63 GB Free (297.58 GB Used) | Tight | Usable for workspace, tight for full UE5 + DDC. |
| **Disk Space (`E:\`)** | 219.64 GB Free (146.57 GB Used) | **Recommended** | Install Unreal Engine 5 (and optionally UE5 Local DDC / project builds) on `E:\`. |
| **Git** | `git version 2.51.0.windows.1` | Installed | Ready for version control. |
| **Unreal Engine 5** | **Not Installed** (Epic Games Launcher present at `C:\Program Files (x86)\Epic Games\Launcher`) | **Missing (Blocker)** | No `UE_5.*` installation detected on `C:\`, `D:\`, or `E:\`. |
| **Visual Studio / C++ Tools** | Visual Studio Build Tools 2022 (`17.14.25`, MSVC `14.44.35207`) — `isComplete: false`, `canceled: 1` | **Incomplete (Blocker)** | `cl.exe` & `MSBuild.exe` exist, but installation is incomplete. |
| **Windows 10/11 SDK** | `C:\Program Files (x86)\Windows Kits\10` has no `Include` or `Lib` directories | **Missing (Blocker)** | Required by MSVC/UnrealBuildTool to compile Windows C++ targets. |
| **.NET SDK** | Not found in `C:\Program Files\dotnet` | Missing (Optional/Recommended) | UE5 bundles internal DotNet, but .NET 8 SDK is recommended for UBT/VS integration. |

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
- [ ] **Phase 2 — Project Creation:** Native UE5 C++ project scaffold, `.uproject`, module files, `Config/*.ini`, core C++ classes, Git repo, and docs created. **Awaiting UE5 + Windows SDK + VS C++ Game Dev workload installation to generate solution and verify C++ compilation.**
- [ ] **Phase 3 — Vehicle Foundation:** Blocked until Phase 2 compiles & verifies in Unreal Editor.
- [ ] **Phase 4 — Test Circuit**
- [ ] **Phase 5 — Racing System**
- [ ] **Phase 6 — AI Opponents**
- [ ] **Phase 7 — Graphics**
- [ ] **Phase 8 — Multiplayer**
- [ ] **Phase 9 — Expansion**

---

## 3. Verification & Build Log

| Date | Milestone | Build Status | Notes |
| :--- | :--- | :--- | :--- |
| 2026-12-17 | Phase 1 Inspection | N/A | Inspected Windows 11, RTX 4060, Ryzen 7 7840HS, 15.29 GB RAM, disks, Git, VS BuildTools, Windows SDK, UE5. |
| 2026-12-17 | Phase 2 Project Foundation | **Not Built (Blocked)** | Missing Unreal Engine 5, Windows 10/11 SDK (`Include`/`Lib`), and complete VS 2022 C++ Game Development workload. |
