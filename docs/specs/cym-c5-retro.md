# C5 Retro - approved first implementation direction

Authority: Jim corrected the target to C5 lineage with PSRAM and approved: proceed with a first version be sure to record direction so we can complete this feature development. Input: /home/dev/projects/cym-retro-049/input/cym-c5-retro-feasibility.md at baseline 0294bfa4cc5224c4887eed477390c2e9ec8bfa44. Latest implementation approval supersedes ONLY the old research-only boundary. Owner subsequently explicitly directed completion of the Development publication cycle so the web flasher can use this candidate. Parent commits/pushes to Jimgat_Dev are authorized; no flashing, RF, hardware test or Stable promotion.

## Scope and preservation
First monochrome Game Boy on WS-C5-35, then WS-C5-28. Existing hidden selector second option Retro; no public tile/splash. NM-CYD-C5 and Pancake-C5 adapters deferred to independent qualification. Classic excluded from feature; all nine profiles compatibility built when final integrated source is ready. Chat v3.0.48 and existing game implementation/assets unchanged. Shared patch version v3.0.49 before first binary-producing build, all three families/nine manifests. No partition/bootloader/app offset/OTA changes, provider changes, AGENTS edits, cache deletion, NVS repair, SD format, live task deletion or new normal input delays.

## Behavioral contracts / acceptance matrix
States recorded separately: Planned, Implemented, Host-tested, Built, Physically-qualified. None implies the next.

| ID | Observable acceptance | Current state | Evidence |
|---|---|---|---|
| R01 | Exact portable core revision, per-file notices/license, legal source-built cartridge with hashes | Implemented / Host-tested | component provenance and native-checkpoint/results.json |
| R02 | Actual CPU milestones, deterministic frame changes/input effects and nonzero real PCM, no proprietary BIOS | Implemented / Host-tested | native-checkpoint actual CPU, frames, input, PCM |
| R03 | Header/checksum/length/mapper/ROM-size bounds reject malformed/truncated/unsupported files before allocation | Implemented / Host-tested | strict ROM-only bounds, ASan/UBSan, checksum mutant |
| R04 | Capped PSRAM ROM/CPU/frame state, no internal fallback; bounded internal stack/DMA/audio, free/largest/reserve admission | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R05 | Versioned consumed same-image software-reset intent, old mode preserved, reserved/corrupt/unknown rejected, read/set/commit fail closed | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R06 | Existing storage/radio admission refuses busy persistent Chat/owners without losing active messages; isolated boot has no normal workers | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R07 | Async bounded paginated regular-file .gb browser confined to /sdcard/retro/gb/, no archives/download/autoformat; cancel/read/alloc failure recovery | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R08 | Actual 160x144 video, aspect-fit WS35/WS28 geometry, Dpad/A/B/Start/Select/Pause/Exit outside viewport; current multi-touch adapters; lost touch clears holds | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R09 | Real core PCM through independently owned existing WS codec/pins/bus/amp adapter, existing 22050Hz policy unchanged | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R10 | Pause preserves engine state; Exit cancels, drains audio/DMA, joins tasks before free; timeout retains resources; reopen and normal CYM recovery | Implemented / Host-tested / Built (physical qualification pending) | integration production mode/NVS + real target worker/core/FAT + actual LVGL harness; SDK/RTOS/codec mocked |
| R11 | Maintained registered portable/sdk-native tests, tracked-source export, broad +40 standalone gates, final frozen nine builds/36 packages | Host-tested / Built | final connected-candidate receipts below; physical qualification NOT_RUN |
| R12 | WS35 then WS28 physical SD/input/audio/FPS/watchdog/reentry/heap/stack/Chat recovery | Planned | NOT_RUN: no hardware authority |


### Current software receipt reconciliation (2026-12-09)

R04-R11 above reflect the final connected candidate published as Development commit
`d8765d47164b3cbaa9ab6b67b3a0f7e9a8365a44`, not the earlier native-only checkpoint.
See [ledger: Parent verified connected candidate](../plans/cym-c5-retro-ledger.md#parent-verified-connected-candidate--supersedes-pending-gates-above).
Exact retained receipts on ESP32-Dev under `/home/dev/projects/cym-retro-049-integration/`:
`matrix-results.json` (nine final-source builds), `package-verification.json` (36 artifacts),
`linked-retro-verification.json` (called boot/session/core paths on WS35/WS28 only),
`parent-resume-gates-progress.json`, `parent-portable/`, `parent-sdk-native/` and
`parent-clean-portable/` (final maintained/export gates), `unittest-summary.json`
(778 executed, 777 passed, one optional private-capture skip, no failure/error),
`legacy-standalone-results.json` (40 passing invocations), and
`publication-remote-verification.json` (published source/package identity).
The ledger records 74 portable, 22 SDK-native and 74 clean-export portable gates.
These are existing software receipts, not builds/tests rerun by this correction.
SDK/RTOS/codec doubles do not prove physical SD, touch, audio, timing, runtime
heap/stack margins or recovery. R12 remains NOT_RUN; no Stable promotion or new
owner acceptance. Historical checkpoints and generated-output preservation audit
exception remain unchanged below and in the ledger.

## Cartridge contract
Begin DMG ROM-only (type 00, exactly 32KiB, no external RAM). MBC1 is optional only after real bank-switch tests; reject rather than pretending universal support. GBC/NES/other systems, archive libraries, save states, battery-backed saves, external controllers, artwork, NM/Pancake adapters deferred. /sdcard/retro/saves/ is reserved future layout, never claim Saved. No proprietary boot ROM; document actual post-boot initialization and compatibility limitations. ROM/state/CPU-only frames belong in capped PSRAM; no two full DMA frames. Timing uses installed IDF portable APIs with bounded cooperative yield, no core1 or Xtensa intrinsics. Host performance is not target FPS.

## Integration/lifecycle
Reuse same-image boot isolation and storage freeze, preserve old intent bytes. Add deliberate new explicit version/mode, not reinterpret old reserved records. Software reset only, existing BOOT bypass; power/watchdog fallback normal. SD validation/loading/hashing/CPU off main UI. Worker owns core/audio queues and publishes bounded video. Touch loss/rotation/pause/error/exit clear holds. No wireless controllers/radio workers. Existing display completion/palette/rotation and WS codec paths are source authority. Exit distinct from pause, retained resources on unjoined timeout.

## Risk, rollback and completion
Baseline ELFs/apps/configs and current packages preserved before build under evidence baseline/files. Runtime heap/free/largest/stack/DMA margins unknown without physical captures. No pin, SD speed, stack-size or external-stack fit workarounds. Compatibility compilation never qualifies new boards or Stable. Exact source hashes, legal dependencies, failed attempts and pending gates in ledger/handoff. If budget ends, checkpoint a real runnable core and bounded remaining integrations; do not ship an empty selector as the feature.

## Historical native checkpoint boundary
The original cym-retro-049 packages had no board entry and must NOT be published as Retro. The subsequent integration below supersedes that source-state description, not its immutable evidence.

## Connected target integration (same unpublished v3.0.49)
Evidence: /home/dev/projects/cym-retro-049-integration. Current code path is hidden selector configure callback -> async eight-name browser -> worker root/file/header validation -> bounded separate NVS basename selection + consumed versioned intent -> software-reset-only isolated boot -> file/header revalidation -> PSRAM core/session worker -> copied indexed mailbox + LVGL RGB565 surface -> source-gated dual-touch snapshots -> Pause/Resume/Exit -> sink drain, suspended-task join, free -> normal CYM reboot. Ordinary mode and normal Chat remain separate.

R04-R10 source and focused host tests are connected; physical qualification remains NOT_RUN. R11 frozen source, clean export/broad/standalones/matrix must be read from final integration receipts, not old cym-retro-049 counts. C5 source uses an internal 4096-byte worker stack, not a hardware-qualified stack high-water. No MBC1, archives, downloads, save claims, normal radio tasks, public tile, or other-board feature expansion.
