# Changelog

## 0.0.7

Update XePlus to 0.0.7 (based on WhateverXe 0.9.0). Pair with XePlus-Graphics 0.0.6 (0.0.2+ compatible).

> **Hardware test warning:** This release has only been tested on an **HP 240 G8** with an **Intel Core i3-1115G4** and **Intel UHD Graphics G4 (`8086:9A78`)**. The Tiger Lake-H GT1 change below is from the Big Sur `16.0.32` donor and the `#15` log after `-wex-skip-pavp`; it has not been confirmed to reach the desktop.

### Fixed

- `#15` follow-up on Tiger Lake-H GT1 (`9A68`, MSI GF63 11UC, Big Sur 11.7.11). `-wex-skip-pavp` in 0.0.7 returns `kIOReturnNoDevice` for the empty PAVP session, and `startGraphicsEngine` continues. The next photographed lines are `TGL accel stage=3 done=0 result=1` (`encodeFailureStack` reason 1) and a write to the PCODE mailbox data register `0x138128`. `done=1` is never logged: the panel is already off and the machine stops answering (Caps Lock dead). That is not the `CR2=0xb8` page fault. With the same boot-arg, a non-zero `encodeFailureStack` after that empty session is not entered. Reason 0, which runs earlier in `IntelAccelerator::start`, still is. Receipt: `TGLFailureStackSkipped` (the reason). The null-session path also logs accelerator `+0x1258`, `+0x1268`, and `+0x1300` once when the object is large enough.
- Same boot-arg, still opt-in: if `startGraphicsEngine+0xC12..+0xC90` contains exactly one `mov rdi, [r13|r15+0x1258]` that falls straight into a direct `call` whose target still begins `push rbp; mov rbp, rsp`, that callee returns 0 when `rdi` is NULL and is unchanged otherwise. A unique `mov rdi, [r13|r15+0x1258]; mov rax, [rdi]; call [rax+disp]` (`disp` 8-aligned and below `0x800`) is patched at the site, because the fault is the vtable load, before the call. Any other encoding, a second copy, or a callee whose prologue does not match is left alone. A live pointer is passed through. The bytes in that window are not in this tree, so a donor that uses a different register or instruction leaves `TGLEngineGuard=0` and only the failure-stack skip runs. Receipts: `TGLEngineGuard` (offset from `startGraphicsEngine`, or 0), `TGLEngineRouted`, `TGLEngineMissing` if the gate fires. The 9A78 path is not patched unless `-wex-skip-pavp` is set. Leave it off unless the `CR2=0xb8` panic is the one you hit.

### Known issues

- Reaching a working desktop on the reported `9A68` machine is still unconfirmed. Skipping the failure stack avoids the mailbox write that froze the photographed boot; `startGraphicsEngine` may still return failure afterwards. If the screen goes black again, photograph the lines after `TGLFailureStackSkipped`, the `+0x1258` qword from the PAVP log, and `TGLEngineGuard`. `0x44128` (the MMIO read printed just before the PAVP guard) is not a mailbox register in this tree.
- Two shutdown stalls were logged on the test machine on 2026-12-23. The cause is unknown.

## 0.0.7

Update XePlus to 0.0.7 (based on WhateverXe 0.9.0). Pair with XePlus-Graphics 0.0.6 (0.0.2+ compatible).

> **Hardware test warning:** This release has only been tested on an **HP 240 G8** with an **Intel Core i3-1115G4** and **Intel UHD Graphics G4 (`8086:9A78`)**. The Tiger Lake-H GT1 change below is from the Big Sur `16.0.32` donor and the #15 panic; it has not been confirmed to reach the desktop.

### Fixed

- `#15` PAVP panic on Tiger Lake-H GT1 (`9A68`, MSI GF63 11UC, Big Sur 11.7.11). After framebuffer registration, `startGraphicsEngine` calls `IntelAccelerator::PAVPCommandCallback` while the PAVP session pointer is NULL. AppleIntelTGLGraphics 16.0.32 then reads `session+0xb8` (`CR2=0xb8`, `PAVPCommandCallback+0x177`) and panics. With `-wex-skip-pavp`, the route arms only when that exact `mov rax, [r15+disp]; mov rax, [rax+0xb8]` pair is still in the donor. A NULL session returns `kIOReturnNoDevice` (`0xe00002c0`), which is what the donor returns when PAVP is off and which `startGraphicsEngine` ignores. A real session is passed through unchanged, so the HP 240 G8 path is not affected. Receipts: `TGLPAVPSessionGuard` (byte offset, `0` if the donor sequence is absent or the boot-arg is off), `TGLPAVPSessionRouted`, and `TGLPAVPSessionMissing` once the guard fires.

### Known issues

- Reaching a working desktop on the reported `9A68` machine is still unconfirmed. The next thing after this guard is the `startGraphicsEngine` call that uses accelerator `+0x1258`.
- Two shutdown stalls were logged on the test machine on 2026-12-23. The cause is unknown.

## 0.0.6

Update XePlus to 0.0.6 (based on WhateverXe 0.9.0). Pair with XePlus-Graphics 0.0.6 (0.0.2+ compatible).

> **Hardware test warning:** This release has only been tested on an **HP 240 G8** with an **Intel Core i3-1115G4** and **Intel UHD Graphics G4 (`8086:9A78`)**. Other GPUs, CPUs, laptops, and configurations are untested; use at your own risk. The Tiger Lake-H GT1 change below has **not** been tested on that hardware by the author.

### Highlights

- Tiger Lake-H GT1 skips the register read that froze boot, without needing a boot argument.
- The Tiger Lake timeout fallback now counts repeated timeouts as they actually arrive.
- Safer handling of the second copy of the package power limit, and an optional sustained power cap.

### Added

- Opt-in `-wex-trace-accel-mmio`: from framebuffer registration on, prints each framebuffer register before its first read or write (400 lines at most), so a hard freeze leaves the last register on screen (`kern_tgl_mmio_trace.hpp`, #15).
- `TGLTimeoutFallbackStatus` gains two words: repeats that came too late to count, and the longest repeat interval that did count.

- Opt-in `wexpl1=<8..28>`: sustained package power cap in watts, kept across sleep and power profiles. If firmware booted a lower configurable-TDP level, it is set back to nominal when unlocked (`WEXConfigTdp`). On an HP 240 G8 caps below 15 W are enforced, but higher ones do not raise power (see Fixed); the configurable-TDP switch has not been exercised on hardware.
- `debug.xepm.mch_pl1_mw` (0 = not reachable) and the `WEXRaplProbe` property show the second copy of the power limit.

### Changed

- The `GPU_TICKS` (`0x2910`) skip is now automatic on Tiger Lake-H GT1 (`9A60`/`9A68`/`9A70`); `-wex-read-gputicks` restores the native read (#15).

### Fixed

- Package power limit: the MCHBAR copy is now also looked up at the DSDT address and through the thermal device, and is only written after its unit register matches MSR `0x606`. A mirror that firmware left switched off (PL1 0) used to be treated as missing. On an HP 240 G8 this does not raise package power: it stayed at 15 W with PL1 at 22 W and PL2 at 35 W in both copies, configurable TDP at nominal, and MSR `0x64F` reporting PL2/PL3 as the active limit. The source of that limit is unknown.
- Tiger Lake timeout fallback: the window for consecutive NULL results was 5 s, but the driver itself waits about 5 s per attempt, so repeats measured on a 9A49 arrived 5.4-6.4 s apart and almost never counted. It is now 20 s (WhateverXe #356). Not yet confirmed to recover a hang on hardware.

### Known issues

- Tiger Lake-H GT1 still does not reach a working desktop on the one machine reported (`9A68`, #15).
- Two shutdown stalls were logged on the test machine on 2026-12-23. The cause is unknown.

### Compatibility

- Pair with XePlus-Graphics 0.0.6 (0.0.2+ compatible). VP9 hardware decode requires Graphics 0.0.2+ and boot-arg `-wex-vp9`.
- macOS support follows WhateverXe 0.9.0: Big Sur (`11.7.11`), Monterey (`12.7.6`), Ventura (`13.7.8`), Sonoma (`14.8.9`), Sequoia (`15.8.x`), Tahoe (`26.7+`).

## 0.0.5

Update XePlus to 0.0.5 (based on WhateverXe 0.9.0) and pair with XePlus-Graphics 0.0.5 (0.0.2+ compatible).

> **Hardware test warning:** This release has only been tested on an **HP 240 G8** with an **Intel Core i3-1115G4** and **Intel UHD Graphics G4 (`8086:9A78`)**. Other GPUs, CPUs, laptops, and configurations are untested; use at your own risk.

### Added

- Opt-in `-wex-skip-gputicks` workaround for Tiger Lake-H GT1 (`9A60`/`9A68`/`9A70`): `wrapTGLRegisterRead` returns `0` for the framebuffer `GPU_TICKS` (`0x2910`) read that machine-checks some TGL-H GT1 parts during boot; publishes `WhateverXeSkipGPUTicks` (#15, upstream #11). Default off.
- Read-only `TGLMediaFuseState` snapshot (`0x9118`, `0x9120`, `0x9138`, `0x913C`, `0x9140`, `0x1C3F10`, `0x1C009C`, `0x1C00C4`) captured under forcewake in `TGLGTWorkarounds::apply` and published to IORegistry (`kern_tgl_gt_wa.hpp`, `kern_xe.cpp`).
- Opt-in `-wex-anv` native Vulkan (Mesa ANV) kernel ABI scaffold and pure-logic validation helpers (`kern_xe_anv.{hpp,cpp}`, `tests/xe_anv.cpp`). Default off.

### Changed

- `WhateverXe/kern_xe_data_policy.hpp`: allow `XeCompilerAdapter.bundle/Contents/MacOS/adapter_orig.dylib` for sandboxed `MTLCompilerService` (mirroring `impostor_orig.dylib`) so wrapper compiler adapters can delegate cleanly to the original adapter.
- `WhateverXe/kern_xe_data_policy.hpp`: strip `/System/Volumes/Data` once and bail out early on non-`/Library/GPUBundles/` paths so Sandbox-denied opens/mmaps elsewhere avoid duplicate prefix scans.
- `WhateverXe/kern_tgl_timeout_fallback.hpp`: use relaxed atomic CAS/load for `calls`, `nulls`, `eligible`, and `channels` so background `tglTimeoutPublish` reads cannot race with `wrapTGLEventTimeout`.

### Fixed

- Force FairPlay's software key path on Intel iGPU systems (`-wexhwgvaid`, auto with `-disablegfxfirmware`): scope `hwgva-id` (`Mac-0000000000000000`) to AppleVPA's adjacent cstring pair and disable AppleGVA's hardware KE1 lookup (`ke1` → `ke0`) so `AVDLoadAllAccelerators` succeeds on multi-session/reopen paths while CoreMedia DRM uses software key exchange. Opt out with `-wexnohwgvaid`; `sysctl debug.wexgvapatched` counts patched pages (port of WhateverXe #48 / iqsanfm's hwgva-id patch).
- Avoid the #356 termination deadlock when Tiger Lake's TGL `IGAccelEventMachine::eventTimeout` returns NULL with every ring disabled/idle: after two consecutive NULL results for the same stamp index within 5 s, retry the lookup with `IOAccelEventMachineFast2::eventTimeout`'s native channel-list scan so a pending FIFO channel can still be restarted instead of `commandQueueStop` spinning under the terminate lock (`TGLTimeoutFallbackStatus`).
- Replace the `com.apple.WebKit.GPU`/Orion identity allowlist in `XeDataPolicy` with a generic valid-code-signature rule for the fixed Tiger Lake MTL/VA GPU bundle images; Safari/WebKit and Chromium/Electron GPU helpers map the drivers without per-app admission while invalid or unsigned clients remain denied and `MTLCompilerService` keeps its exact-path exception.
- Lift the `TGLPowerSample` read cap from 512 samples per boot to `0x7FFFFFFF` so XeMenuBar GPU TOP polling keeps working past the first minutes; the sampler still reads only always-accessible mirror registers.
- Remove fixed GPU frequency floors and caps from XePlus power profiles (650/800 MHz active-frame floors and the 750 MHz Quiet cap); GPU frequency is left on-demand between hardware RPn and RP0, with RC6 gating to 0 MHz at idle.

### Compatibility

- Pair with XePlus-Graphics 0.0.5 (0.0.2+ compatible). VP9 hardware decode requires Graphics 0.0.2+ and boot-arg `-wex-vp9`.
- macOS support follows WhateverXe 0.9.0: Big Sur (`11.7.11`), Monterey (`12.7.6`), Ventura (`13.7.8`), Sonoma (`14.8.9`), Sequoia (`15.8.x`), Tahoe (`26.7+`).

## 0.0.4

Update XePlus to 0.0.4 (based on WhateverXe 0.9.0) and pair with XePlus-Graphics 0.0.2 or newer.

> **Hardware test warning:** This release has only been tested on an **HP 240 G8** with an **Intel Core i3-1115G4** and **Intel UHD Graphics G4 (`8086:9A78`)**. Other GPUs, CPUs, laptops, and configurations are untested; use at your own risk.

### Highlights

- **Hardware VP9 decode on Tahoe:** `-wex-vp9` publishes `IOGVAVP9Decode` and `IOGVAVP9DecodeCapabilities` (profiles 0 and 2) alongside `IOGVAXDecode=2`; the paired Graphics adapter routes VP9 to Tahoe's Ice Lake VA driver with Gen12 HCP conversion while keeping the original Tiger Lake VA driver for H.264/HEVC.
- **WhateverXe 0.9.0 Tiger Lake display fixes:** eDP link training selects rates from the panel DPCD table, preserves qualified rates and capabilities across AUX failures/refreshes, keeps matching firmware links unreset with `-wex-tgl-edp-keep`, and restores backlight PWM after PCH reset.
- **Reset resilience and hang diagnostics:** LNCFCMOCS L3CC record/restore across resets, scanout coherency (`TGLCoherencyApplies`), bounded `eventTimeout` witness, GuC-mode reset routing, and first-capture preservation across repeated hang signatures.
- **Power and GuC scheduler 3:** `-xeguc-modo3` support, sustained PL1 capped at package TDP (28 W on i3-1115G4; manual sysctl ceiling 35 W), active-frame GPU floors in Performance/GpuFocus, and live on-demand scaling telemetry.

### Added

- Hardware VP9 decode (`-wex-vp9`); opt-in `-wex-hevc-enc` IORegistry admission; opt-in `-wex-tglva-pitch-fix` sanitizer; opt-in Tiger Lake eDP recovery controls (`-wex-edp-fix-training`, `-wex-edp-wake-cycle`, `-wex-edp-full-cycle`, `-wex-edp-optional-rate`); GT/VDBox0/engine workarounds with `-wex-tgl-no-gt-wa`, `-wex-tgl-perctx-preempt`, `-wex-tgl-no-posh-cg`; Metal device-name patch properties (`XePlusMetalFamily`, `XePlusMetalProduct`).

### Fixed

- Port Tiger Lake display fixes from WhateverXe 0.9.0 (eDP training, AUX retries, interlane alignment, VBT profile fallback, `-wex-tgl-edp-keep`); enable the ICL-to-TGL CFGCR fix on eDP-only systems.
- Record/restore LNCFCMOCS L3CC across resets (`TGLL3CCRecorded/Table/Restores`, routed independently in GuC modes, opt-out `-wex-no-l3cc`); apply Tiger Lake scanout coherency (#321) at init/wake/reset/accelerator start.
- Recognize `-xeguc-modo3` as GuC scheduling, unlock B0 workarounds there, publish `GraphicsSchedulerSelect=3`, capture native SafeForceWake and fall back when host-scheduler CSB12 installers are inactive.
- Restore eDP backlight PWM period/enable after PCH reset; allocate AppleIntelTGLCompat DSB write-combined and flush GGTT TLB; cache admitted controller.
- Cap sustained PL1 at package TDP and remove fixed frequency tables; preserve immutable framebuffer patch tables in static storage (#334) to keep DEBUG installer stack in budget.
- Preserve first detailed hang capture during a repeated-signature storm (`TGLHangStormStatus`) and record/publish the per-stamp timeout call (`TGLTimeoutWatchStatus`, opt-out `-wex-tgl-no-timeout-watch`).

### Compatibility

- Pair with XePlus-Graphics 0.0.2+ (0.0.4 recommended). VP9 hardware decode requires Graphics 0.0.2+ and boot-arg `-wex-vp9`.
- macOS support follows WhateverXe 0.9.0: Big Sur (`11.7.11`), Monterey (`12.7.6`), Ventura (`13.7.8`), Sonoma (`14.8.9`), Sequoia (`15.8.x`), Tahoe (`26.7+`).

## 0.0.3

Update XePlus to 0.0.3 and keep XePlus-Graphics at 0.0.1 (base update).

### Fixed / Added

- Decode real Tiger Lake RP1/RPe base frequency from `GEN10_FREQ_INFO_REC` (350 MHz on 9A78); expand the RCS indirect-context workaround batch to 12 masked entries; preserve priority-binding accounting; redirect unbalanced CCS0 ForceWake tail on qualified binaries; mirror deferred CSB wake ordering; set HDEF TCSEL=7; scale backlight PWM duty to live period; add no-AUX surface fast path; admit VCS2-only GT1 SKUs.
- Opt-in `-wex-tgl-no-posh` (#267), opt-in `-wex-vbt-conflict-first` (#326), and read-only `DERRMR` capture in hang snapshots (#320).

## 0.0.2

Update XePlus to 0.0.2 and keep XePlus-Graphics at 0.0.1.

### Fixed / Added

- Enable `NoCCS` (`EnableMultiContext=0`) by default on qualified TGL-LP G4 B0 (`8086:9A78` rev `0x01`) under `-disablegfxfirmware` (opt-out `-wex-ccs`; opt-in `-wex-noccs` elsewhere), routing Metal compute to RCS and avoiding dual-context hangs/CCS resets wiping RCS state.
- Bound `checkForProgress` to 200 ms when entered from `eventTimeout`; replay one-shot completion stamps on RCS/Blit resets; stop allocating registry properties in the power timer; keep GSYNC writes scoped to init/reset generations; avoid `executableVnode` queries for platform WebKit GPU binaries; add HBR3 rate 30 (`#289`).
- Decode actual GT frequency from `RPSTAT1`; admit Orion/WebKit.GPU and optional `V9` with opt-in `-wex-vp9`; enable hang-detail capture on Sequoia.

## 0.0.1

Initial XePlus release (based on WhateverXe 0.8.7), paired with XePlus-Graphics 0.0.1.

### Added

- Renamed OpenCore plugin bundle to `XePlus.kext` (`com.tsuchinaka.XePlus`) while preserving `org.b00t0x.AppleIntelTGLCompat` provider ABI `0.5.0`.
- Tiger Lake-U UHD G4 (9A78) caps (6-bank URB, 2880 KiB L3, 100–1250 MHz), opt-in `-wex-pmg4`, live C-state toggles, sensors, dynamic GT floor, FenceKick fix (#130), and unifiedmem override.
- Stability: CSB12 same-context repeat skip (#213/#262), 50 ms teardown barrier, opt-in NoCCS, post-wake GSYNC re-apply, WebKit.GPU allowlist (#277); submit/IRQ hot-path optimizations and `-wex-diag` telemetry.

## Inherited upstream history

Earlier WhateverXe releases `0.2.2`–`0.8.7` (eDP/USB-C/hardware video/GVA/GuC/Z490 display fixes, documented in the original changelog) remain in git history and upstream WhateverXe release notes; fork-specific details are preserved in repository commits.
