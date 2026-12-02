# Retro developer/operator guide — Development v3.0.49

Owner-authorized Development candidate; software integrated/built, physical acceptance pending. No public main-menu/splash announcement. Approved scope and acceptance: ../specs/cym-c5-retro.md. New integration JimGat. Retained contributor attribution remains @birolt29 only.

## Actually implemented
Pinned Peanut-GB CPU/PPU and MiniGB APU (component provenance and retained MIT notices), strict DMG type00 ROM-only 32768B/no RAM; post-boot initialization by Peanut-GB, no proprietary boot ROM. Reject CGB flags, MBC1/all other mappers, nonzero external RAM, unsupported sizes and bad header checksum. Proprietary logo is not required or synthesized. ROM global checksum is generated for the synthetic fixture but NOT a validation guarantee. Header acceptance does not establish commercial/homebrew game compatibility. No commercial cartridge/BIOS is supplied.

Actual host native CPU milestones, 160x144 indexed frames and input-controlled scroll, real 22050Hz APU PCM with mono downmix; frame-quantized writes/integer sample count limit accuracy. No target FPS claim. Host session supports bounded reads/cancel, pause/resume, failure unwind, drain refusal retaining resources and reopen. POSIX library supports eight-name pages with a finite scan bound, regular files and confined single-component names; ordering is filesystem order, pages are not stable snapshots, do not claim ESP-IDF VFS/SD race qualification.

## Reproduce on ESP32-Dev as dev

    cd /home/dev/projects/CYM-NM28C5-jarvis-ws35-docs
    export TMPDIR=/home/dev/projects/cym-retro-049/tmp
    export CYM_TEST_OUT=/home/dev/projects/cym-retro-049/operator-native
    mkdir -p "$TMPDIR" "$CYM_TEST_OUT"
    python3 -B -m unittest discover -s tests -p 'test_retro_*.py' -v

Expected: registered core/library/session/mode/layout/admission test methods OK, sanitizer production C cases complete, genuine engine CPU/frame/input/PCM assertions. The fixture comes from tests/retro/make_cartridge.py (MIT original JimGat synthetic code; not an externally validated game). Complete demo/mutation recipe is /home/dev/projects/cym-retro-049/run-native-checkpoint.py; executing it writes task-owned output, not target hardware. Expected three semantic mutants killed, released.pgm != held-A.pgm, actual-apu.wav from real core samples. These files are genuine synthetic-cartridge captures, NOT device photos or broad compatibility demonstrations. Source/fixture hashes are in native-checkpoint/results.json.

## Supported target SD layout

    /sdcard/retro/gb/cym-test.gb
    /sdcard/retro/gb/your-owned-licensed-ROM.gb
    /sdcard/retro/saves/   (reserved; not used)

Do not format a card or change SD speed/pins. Use only owned or explicitly licensed content. No archives/downloads/boot ROM. Do NOT claim Saved: battery saves/save states are unimplemented.

## Board launch/error/recovery status
The private selector Retro card is connected on WS35 and WS28 only. It opens an asynchronous library rooted at /sdcard/retro/gb/. Expected: up to eight names, Next/Previous, truthful validation/error page; Cancel/Back restores the saved orientation. Use only strict supported DMG type00 32KiB/no-RAM files. Unsupported candidates are rejected before reboot and again during isolated boot. Pending Chat/key/send state, persistent SD/write/capture owners and existing radio admission refuse launch; do not terminate foreign work to force entry.

Choosing a valid file stages the exact bounded basename separately from the one-shot intent and requests a same-factory-image software reboot. Normal radios/Chat/GPS/capture/provision services are not started in isolated mode. Corrupt/unknown/old reserved intents, NVS failure, BOOT bypass, power or watchdog reset return normal CYM; no format/erase/OTA. A second boot revalidates SD/root/file/header. Missing media or low memory displays an error. No commercial compatibility claim.

Gameplay has Dpad/A/B/Start/Select, Pause/Resume and separate Exit outside the viewport. Touch loss/rotation/pause/error/exit clear keys. Pause flushes and stops the copied codec queue without destroying CPU state. Exit requests cancellation, waits for sink drain and actual suspended worker quiescence, then frees. A stop timeout displays Waiting/Stopping and retains resources; restart is refused until ownership drains. Normal return clears staged keys and reboots to CYM; commit failure remains isolated. No forced physical BOOT policy changes.

Reproduce the additional production-path harnesses on ESP32-Dev with a NEW CYM_TEST_OUT under /home/dev/projects/cym-retro-049-integration and TMPDIR=.../tmp:

    python3 -B tests/run_retro_boot_host.py
    python3 -B tests/run_retro_target_host.py

Expected: production NVS transaction/consume/reset/bypass/fault assertions PASS; actual core CPU42, frame/input/nonzero PCM and real LVGL framebuffer/control assertions for 320x240 and 480x320 PASS. RTOS/SDK/codec are doubles, not physical proof. The installed FAT adapter branch is compiled separately with ESP_PLATFORM; host POSIX confinement remains separately tested. SDK task-state mocks enforce no free before eSuspended. See integration target-mutation-results.json (three deliberate defects killed).

GBC/NES/other systems, MBC1, NM/Pancake adapters, save states/battery saves and radio controllers remain deferred. Read final integration receipts before selecting a package; original checkpoint packages are NOT feature packages.

## Physical acceptance checklist (NOT_RUN, additional authorization required)
WS-C5-35 first, then WS-C5-28 independently: verify exact candidate hashes/config and configured versus detected PSRAM; capture internal/DMA/PSRAM free/min/largest and stack high-water before entry, load, steady play, pause, SD errors, exit and repeated reentry. Validate ROM limits and low-memory refusal without fallback. Validate correct orientation/aspect/side controls, simultaneous Dpad+A/B, Start/Select, touch-loss/rotation/pause hold clearing. Verify audible actual game PCM, no borrowed-DMA lifetime violation, codec pins/bus/amp/rate unchanged. Check measured target pacing/watchdog, SD removal/cancel/error, worker join timeout retention and retry; deliberate intent errors/old/unknown records/powercycle/watchdog/bypass fail normal. Confirm ordinary Chat pending-send refusal, recovery and all existing features without changing normal UI delays. No Stable/board promotion implied.

## Staged Wiki proposal (parent review only)
Keep hidden-feature documentation private; no main-menu/splash publicity. After target implementation and physical acceptance, merge only reviewed operator behavior into approved private documentation. Do not publish this checkpoint as a finished feature or update live Wiki automatically.
