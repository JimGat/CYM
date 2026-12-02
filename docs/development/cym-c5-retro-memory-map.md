# C5 Retro allocation-class memory map

Consult every development turn; bind exact board/config/ELF. Baseline 379 exact copies/hashes: /home/dev/projects/cym-retro-049/baseline-hashes.json and baseline/files. Preserve map output placement: existing engine zero93936B is PSRAM, not internal despite archive input summaries.

## Baseline v3.0.48
WS35: IRAM142882, internal data50497, internal BSS87912, PSRAM BSS348160, app4271472 bytes. WS28: IRAM139388, internal data49997, internal BSS94992, PSRAM BSS325792, app3972528 bytes. Values from matching preserved reports; exact ELF/app/config hashes in baseline inventory.

## Early v3.0.49 compile checkpoint, NOT playable target
Core and MiniGB APU cross-compiled single-core RISC-V with installed IDF v6.0.2, verified Ninja -j2. No frontend calls yet: section GC removes unused core from final app. Compile feasibility is not linked-playable proof. Early WS35 app4269600B, unchanged static sections, app partition7340032B. Target ABI state measured separately from compiled object, not borrowed from host.

## Allocation classes / ownership
- ROM32768B CPU-only PSRAM after header/length validation. No mapper RAM/save allocation. Target allocator must be SPIRAM|8BIT, no internal fallback.
- Host core state42768B includes CPU/WRAM/VRAM/APU, native indexed160x144 pixels23040B, mono738B and stereo1476B. Target ABI differs; capture symbol-size evidence.
- Actual MiniGB APU22050Hz,369 mono samples/frame via stereo arithmetic mean. Integer sample-count truncation and frame-quantized APU writes are known timing limitations, not hardware-accurate sound.
- Session metadata caller-owned/single worker. ROM/state freed only after drain certifies all consumers quiescent; refusal retains both. Portable callback test is NOT target DMA/task-join proof.
- Planned frontend copied mailbox23040B plus aspect-fit RGB565 viewport up to184320B WS35, WS28 separately. Existing bounded internal DMA stages/completion ownership only; never two full DMA frames.
- Planned copied PCM queue and existing verified WS codec rate/pins/bus/amp policy. Internal driver DMA/ISR/descriptors, RTOS stacks/TCBs and SD/FATFS allocations need exact installed-source inventory before adapter work. No stack shrink/external-stack/display/pin/SD-speed fit workaround.

## Runtime unknown / physical gate
No hardware authorization: detected PSRAM, internal/DMA/PSRAM free/min/largest/fragmentation, stack high-water, DMA completion/audio drain and actual target FPS unmeasured. Ordinary Chat and existing game implementation untouched. Static builds do not prove admission headroom. See spec R04/R08-R12 before declaring a runnable on-board feature.

## Final native checkpoint / compatibility source freeze
Core, session and library host-tested; target adapters remain absent, so runtime driver/DMA/task budget remains explicitly unimplemented. Final per-profile static ELF/app/config identities and measured section values are recorded outside the checkout in /home/dev/projects/cym-retro-049/final-memory.json alongside matrix-results.json. Existing native tests pass actual core/APU/lifetime boundaries; they do not invent target PSRAM allocation or task joins. No stack/pin/display/SD fit changes.

## Current connected integration allocation inventory
Supersedes the historical target-absent descriptions above. Installed C5 compiler ABI receipt: /home/dev/projects/cym-retro-049-integration/target-allocation-abi.json, compiled with exact WS35 compile_commands flags. Source-owned heap is admitted before starting the single worker: PSRAM-only SPIRAM|8BIT, cap384KiB, reserve512KiB and largest-free-block checks; no fallback. Internal free >=48KiB reserve +16KiB startup reservation, largest >=8192B. Startup reservation is conservative admission, NOT a measured physical minimum. Every allocator/codec/task failure has an error path.

| Allocation | WS35 bytes | WS28 bytes | Class / owner / release |
|---|---:|---:|---|
| Core state (target ABI) |42800|42800|PSRAM; session/worker, only after sink drain|
| ROM |32768|32768|PSRAM; max4096-byte reads, exact32KiB only|
| Indexed frame mailbox |23040|23040|PSRAM; worker copies completed frame, UI never reads live core|
| RGB565 canvas |184320|72000|PSRAM; main/UI, 320x288 or200x180, after worker join/UI deletion|
| Copied PCM queue |4096|4096|PSRAM;8x256x2, existing mutually exclusive sink, after consumer quiescence|
| Known dynamic PSRAM payload total |287024|174704|Excludes preexisting platform/LVGL pools and allocator metadata|
| Retro worker stack / TCB |4096+96|4096+96|INTERNAL FreeRTOS; no external stack, join eSuspended before delete|
| Audio worker stack / TCB |4096+96|4096+96|INTERNAL unchanged sink; suspended ack before delete|
| Audio static stage |512|512|INTERNAL static, unchanged copied sink; not live core PCM|
| Audio static mutex object |84|84|INTERNAL static|
| I2S controller/channel objects |40+152|40+152|INTERNAL SDK allocations|
| I2S message queue / mutex / binary |(84+12)+84+84|(84+12)+84+84|INTERNAL selected desc4 queue3 pointers|
| I2S DMA arrays/descriptors/data |32+48+2048|32+48+2048|INTERNAL/DMA;4 descriptors,4x256 mono16-bit; SDK alignment/heap overhead extra|
| SD VFS context |4740|4740|Preexisting shared mounted SD, worker serialized by sd_spi_mutex|
| SD FIL records max_files3 / FATFS |3x44+60|3x44+60|Preexisting mount; disk/FAT driver buffers/SDK overhead extra|
| Directory handle / FILE |596 /24|596 /24|Worker-only bounded operation; FAT LFN working allocation per installed config|
| Session / paginated library metadata |52 /776|52 /776|Static worker-owned metadata; no browser file IO under LVGL lock|

The two SD operation classes are sequential, not unbounded per-page/per-ROM concurrency. Existing SD driver/RTOS stacks and retained display stages are NOT new Retro stacks; no SD clock/pin/display/stack reductions. RGB canvas is CPU-only PSRAM, not a new full DMA framebuffer: unchanged LVGL renderer/panel completion stages own DMA copies. Driver GDMA/PM/clock/HAL, stdio/dir cache/LFN, LVGL widgets/pools, dynamic heap headers/alignment, baseline services already present before isolation, stack high-water and fragmentation remain additional runtime costs. Thus287024/174704 are known new PS payloads, not total device consumption or admission proof. Internal16KiB startup reservation includes the known8KiB stacks plus SDK/TCB/DMA payloads; allocation failure still refuses playback. Physical free/min/largest/driver stack and timing margins require authorized board captures; no measured total is fabricated.

Single owner and lifetime proof: target SDK-double harness checks PS allocation failures, low free/largest, cancellation, copied framebuffer/PCM, pause, late worker state, sink timeout retention, zero/free only after quiescence; three semantic target mutants killed. Actual installed SDK ABI probe sources/objects retained under integration/abi, not linked into firmware.

## Final integrated source — supersedes unused-core checkpoint
Final linked ELFs contain called Retro boot/session/core paths on both Waveshare C5 profiles and exclude them on seven others. Exact final memory/ELF/app identities and linker-section reports are recorded in /home/dev/projects/cym-retro-049-integration/linked-retro-verification.json and per-board generated memory-budget reports. Runtime heap/largest-block/stack minima and FPS remain unmeasured.
