# CYM Backlog

Consolidated backlog for CYM-NM28C5. This is the single tracked list of planned features,
integrations, hardware directions, and known tech debt. Detailed design notes for larger
items live in commit history, the wiki, and the maintainer's working notes; this file is the
index and status tracker.

Status key: **IDEA** (captured, not scoped) · **PLANNED** (scoped, ready to start) ·
**IN PROGRESS** · **BLOCKED** · **TABLED** (deliberately deferred).

Last updated: 2026-09-23.

---

## Owner priority: revisit next

- **PN532 investigation** — TABLED for this display integration, but first deferred
  backlog item to revisit at Jim's request. Root cause remains unproven; collect
  targeted evidence before choosing a fix. No PN532 implementation in v3.0.41.

## Historical FSD findings requiring current-artifact retest

- **OPEN — historical report reconciliation, not current reproduced defects.**
  Co-developer @birolt29 reports two crashes in the 2026-10-28 FSD runs (NM-CYD-C5
  landscape and Hosyond S3-35), Bluetooth/Infrared NOK rows, thirteen Hosyond
  INCOMPLETE rows, Blackout missing-warning findings, and a failed NFC/RFID Home
  check. No v3.0.44 rerun is supplied. Inspect original evidence and safely retest;
  do not assume a NOK row caused its report's crash. Wardrive TX-warning rows were
  tool false findings, and the cited Clock image depicts Settings, not Mode.
  [Evidence corrections and exclusions](docs/testing/evidence-corrections.md).
  This does not displace Jim's PN532-first deferred-investigation priority.

## Features (firmware)

- **Audio RTA (WS-C5-35 first)** — PLANNED; owner-approved direction, design only.
  On-demand 24 logarithmic bands, landscape-primary plus full portrait support,
  Modern Tools & System and Classic main-menu tiles, dedicated UI include/backend,
  microphone capability gating and complete Back/Home teardown. No SPL calibration
  or ultrasonic claim. Hosyond/Waveshare S3 microphone qualification and ultrasonic
  leak investigation are later phases. Specification:
  [Audio RTA design](docs/superpowers/specs/2026-10-18-audio-rta-design.md).

- **Clock mDNS deterministic internal headroom — OPEN, v3.0.20 candidate.**
  Existing semaphore-OOM safety and internal 4096-byte stack remain unchanged.
  A task-only retained table now uses PSRAM on capable boards, saving exactly
  5120 linked internal bytes; Classic/HackerBox stay unchanged and Disabled.
  Live contiguous gain, external discovery/UDP123, debug ON/OFF and repeated
  lifecycle/cache-safety acceptance still require physical evidence.
  Manual: `docs/operators/clock-mdns-headroom-v3.0.20.md`.

- **All-board startup SD sentinels / consent** — DEVELOPMENT CANDIDATE v2.15.86.
  Three read-only directory checks after initial mount; Later is non-provisioning,
  Provision reuses non-formatting Validate & Provision. Host consent/geometry tests
  pass; all-board native gates and device acceptance remain release requirements.
- **Shared SPI batching/watchdog and WS-C5-28 battery visibility** — DEVELOPMENT
  CANDIDATE v2.15.86. Owned 4096-byte DMA stage, actual-subscription watchdog guard,
  honest unknown battery badge, bounded publication retries. Physical speed/readout
  and ADC accuracy remain unproven. `docs/startup-sd-display-regression.md`.


- **WS after-hours selector / reboot-isolated beta** — DEVELOPMENT BETA
  v2.15.80; physical qualification pending. Five Hardware taps opens
  PinZero LABS selector; enabled engine uses consumed one-shot same-image restart,
  not live subsystem handover. Busy SD owners refused; no partition/OTA change.
  SFX only. Physical checks pending. `docs/ws-c5-game-beta.md` is the operator manual.
- **GATT metadata correlation hint / issue #23** — DEVELOPMENT INTEGRATION v2.15.80,
  shared by all eight release profiles. Legacy layout/filenames unchanged; secondary
  SHA-256, source/presence/read uncertainty and result rows. Private nine-capture
  host regression separates metadata hints; physical tester qualification pending.
  Contract: `docs/gatt23-metadata.md`.
- **WS loading/redraw/startup diagnostics** — DEVELOPMENT v2.15.80; visible phases,
  full hash progress, completion-owned display transfers, elapsed-budget yields
  and interval PERF diagnostics. Physical speed/audio confirmation pending.
- **Arduboy SD library / AVR feasibility** — UNDER INVESTIGATION. Disabled
  COMING SOON selector card only; no emulator delivered this cycle.
  Superseded for first implementation by owner-approved C5 Retro / monochrome
  Game Boy direction (WS35 then WS28), not erased AVR history. See
  [approved spec](docs/specs/cym-c5-retro.md),
  [plan](docs/plans/cym-c5-retro.md) and [ledger](docs/plans/cym-c5-retro-ledger.md).
  Implementation in progress; no physical qualification or public promotion.

- **BLE / WiFi Chat / CYM Messenger** — DEVELOPMENT v3.0.47; physical acceptance pending.
  Off-grid direct single-peer ESP-NOW implementation exists with encrypted
  unicast, HMAC-authenticated session/DATA/ACK, bounded retries/inbox and one
  protocol-selecting Classic/Modern UI. All nine builds and 36 packages verified;
  Classic static-memory blocker corrected. Physical gates remain NOT_RUN.
  BLE, LocalSend, LoRa/Reticulum and IR/CardputerZero remain unimplemented.
  No discovery, broadcast chat, mesh, bridging, persistent logs or IR wire
  compatibility claim. Radio handoff uses existing B/D boundaries; further
  scheduling/physical verification remains mandatory. See
  [plan](docs/plans/cym-messenger-espnow.md) and
  [operator record](docs/operators/cym-messenger.md).

- **ESP-NOW Listener / Debugger** — PLANNED. Passive ESP-NOW traffic detection + a
  device/session table and live packet log; channel-hop discovery vs fixed-channel capture;
  CSV/JSON export to `/sdcard/lab/espnow/`; known-key (LMK) decode for Jim's own devices.
  Staged: passive detect → known-key profiles → native RX/decode → advanced passive decrypt.
  Dedicated listener mode must suspend normal WiFi while channel-hopping (single shared radio).
  Full spec in CLAUDE.md "Next Feature Idea".

- **BLE Spoof Honeypot** — PLANNED. Connectable spoofed device that logs connection attempts
  (who is seeking the cloned device). Extends the existing BLE spoof/clone work.

- **CC1101 high-band support** — IN PROGRESS. `g_cc1101_highband` flag is in place; still needs
  NVS wiring + a Settings tile. Note: the NM-RF-HAT LC filter is only rated 315/433 MHz.

- **BT Lookout — OUI Groups screen** — PLANNED. OUI system is done; add an OUI Groups UI and
  more vendor groups.

- **BMorcelli Launcher support (NM-CYD-C5)** — DONE. CYM is compatible with
  [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) and available in its Beta Release
  channel (CYD → NM-CYD-C5); the app-only `CYM-NM28C5.bin` runs from `app1` (ota_0), no
  conversion needed. *(corrected 2026-09-23 — was wrongly tabled as incompatible)*

- **Launcher support — WS-C5-28 & CYD2USB** — PLANNED. Both are **binary-compatible** with
  bmorcelli/Launcher (app-only bins run from the Launcher's OTA slot, same model as NM-CYD-C5).
  Only remaining step is getting them **added to the Launcher Beta channel** so they're
  selectable there — no firmware work needed. *(new 2026-09-23)*

---

## Satellite / external-device integration

Owner direction: these are added CYM tools; ESM is a separate independently developed product.
Read `.claude/rules/cym-project-direction.md` for scope, current protocol references and evidence limits.

Detailed protocol/phasing plan exists (Biscuit GATT UUIDs, JANOS command set, coexistence
rules). Start ONE track at a time; do not run all simultaneously.

- **Biscuit wireless support (BLE satellite)** — PLANNED. NimBLE GATT central to a Biscuit
  Pro/Ultra: time-sync from CYM GPS, request 5GHz wardrive from Biscuit while CYM does 2.4GHz
  (zero band overlap), GPS-stamp + merge Biscuit AP records into the wardrive table (source-tag
  'B' vs 'C'). Needs on-hardware coexistence validation (BLE connection + WiFi promiscuous).

- **Biscuit multi-node C5 mesh** — IDEA. Use the Biscuit ESP-NOW mesh (Pro/Ultra hub + multiple
  ESP32-C5 DIY nodes) as a distributed multi-C5 radio array aggregated to CYM over one BLE pipe.
  Because Biscuit DIY nodes are ESP32-C5 (dual-band 2.4+5GHz), this also gives CYM distributed
  5GHz coverage — the complement to the S31 (2.4GHz-only) direction below. *(new 2026-09-23)*

- **MonsterC5 / JANOS via UART** — PLANNED. UART link (CYM GPIO8/9 JST while no RF-HAT is
  installed) to a Lab5 MonsterC5 running JANOS/projectZero: `ping`/`version`/`scan_networks`,
  independent wardrives merged post-session via JANOS admin-portal HTTP download (identical
  WiGLE CSV schema). Monster has its own radio → zero coexistence conflict. Later: relay
  jammer/Zigbee/RF commands.

- **MonsterM5 support** — IDEA. **Needs clarification: distinct device from MonsterC5?** Likely
  the M5Stack-format "M5 Monster" (not the ESP32-C5-WROOM MonsterC5). If so its MCU/firmware and
  command interface may differ from JANOS — confirm before reusing the MonsterC5 UART plan.
  *(new 2026-09-23)*

- **JANOS-RF / MonsterRF tool** — IDEA (owner-requested, not implemented). CYM is the control
  head through the accessory's confirmed UART or SPI host interface. Reference:
  https://janosrf.neocities.org/ — binary-only, hardware-specific; advertises 72 registry entries
  with unimplemented/RX-only exceptions. A complete command contract, wiring and license remain
  unqualified. Do not mistake the module's internal RF-chip SPI for a CYM-facing SPI protocol.

---

## Hardware / boards

- **WS-C5-35 external antenna / 3D-printed rear plate** — IDEA (owner-requested).
  For Waveshare ESP32-C5-Touch-LCD-3.5-C / SKU 35419, explore replacing or relocating
  the supplied cabled FPC antenna using a properly protected pigtail/bulkhead and a
  printed back plate. Manufacturer calls the module connector IPEX Gen 1; exact
  mating parts, dual-band RF suitability, regulatory/gain limits, battery/camera
  clearance and measured performance remain unqualified. No CAD or hardware mod
  delivered. See `docs/hardware/waveshare-c5-touch-lcd-35.md`.

- **CYM Adapter Carrier Board** — PLANNED (design). Carrier connecting a Lab5 MonsterC5/MonsterRF
  to CYM, with onboard battery + charging. CYM becomes the display/UI/WiFi front-end; Monster
  handles RF. Supersedes the earlier "custom CYM HAT" idea.

- **Terminal Screen** — IDEA. Raw terminal UI on CYM for direct Monster command/output — debug
  and pre-UI features.

- **Flipper expansion-board adapters** — IDEA. Adapters to use Flipper Zero expansion modules via
  CYM/Monster GPIO/UART passthrough.

- **ESP32-S31 evaluation** — IDEA. New dual-core RISC-V 320MHz SoC with WiFi6(2.4GHz-only) +
  BT5.4(Classic+LE) + 802.15.4 + Gigabit Ethernet MAC. NOT supported by our pinned IDF v6.0.2
  (preview/master-branch only) — evaluate in an isolated IDF install; do NOT move CYM's main IDF
  to master. Does NOT replace the C5 (2.4GHz-only WiFi; C5 remains the only dual-band 2.4+5GHz
  part), so a full-capability S31 CYM = S31 + C5. Dual-core could fix the single-core jammer
  timing limit. Board on order (2026-09-23).

- **Physically qualify the promoted ES3C35P shared-CYM target** — IN PROGRESS. The 3.5-inch
  `hosyond-s3-35` target now compiles the canonical `ESP32C5/main/` application, packages v2.15.27,
  and is integrated with the shared web flasher. Display, orientation, RGB565 colors, and touch were
  physically qualified during bring-up. Still validate SD read/write, RGB LED, battery voltage,
  external UART GPS, 2.4-GHz Wi-Fi, BLE, and a bounded no-panic soak on the shared-CYM image.
  Audio, vibrator, RF-HAT, 5 GHz, and IEEE 802.15.4 remain unavailable by design. Hosyond 2.8-inch
  and 4.0-inch ports remain experimental. See `docs/hardware/hosyond-s3-family.md`.

- **Multi-board framework — remaining phases** — IN PROGRESS. Phase 1 done (Makefile,
  per-SoC `build_<board>/` dirs, ESP32/ + ESP32S3/ skeletons). Later phases per the framework
  plan.

- **CYM case print** — TODO. Choose/print a case; verify stack height, display/touch cutout,
  USB-C + SD access, antenna clearance, and whether NM-RF-HAT DIP switches need external access.
  Candidate case links in README.

---

## Tech debt / cleanup

- **Battery ADC** — BLOCKED. `ADC_CHANNEL_5` maps to GPIO6 (also SPI SCK); configuring it breaks
  display/touch. Permanently disabled (`if (false && ...)`); battery UI shows nothing. Needs a
  different sense path or hardware change.

- **SD mount at 20 MHz** — OPEN INVESTIGATION. Mount sometimes fails at 20 MHz on some setups.
  Distinct from the (resolved) flash-confusion stuck-card issue and from the CYD mode-0 ACMD41
  issue. Decision on record (2026-09-23): "let it ride" — no SD-driver change; if it recurs,
  capture the failing SD command from the serial log to pick the fix (freq-fallback vs mode-3).

- **Debug scaffolding removal** — CLEANUP. `DBG-XX` macros and `[MAIN LOOP] Alive` log in main.c
  are safe to remove once no longer needed for diagnostics.

- **ft6336.c/h removal** — CLEANUP. Old capacitive-touch driver on disk but not compiled; remove
  when convenient.

---

## Tabled / not pursued

- **Monster Whisperer integration** — TABLED (2026-04-19). 6-phase ESP32-S3 BLE gateway plan
  superseded by the carrier-board + JANOS-UART direction.


### Audio RTA beta - WS-C5-35 (Development v3.0.21)

- Implemented on-demand 24-log-band uncalibrated dBFS analyzer, dedicated landscape/
  portrait UI, Modern Tools & System and additional Classic tile. All other targets
  remain gated off. Fast/Slow, Freeze/Resume, peaks, manual ES8311 0..42 dB gain.
- Production C host numerical/fault/lifecycle/real-LVGL gates and eight-board build
  evidence are maintained outside the tree; see docs/audio-rta-beta-operator.md.
- Physical microphone input, acoustic response, CPU/overruns, <=500ms hardware stop,
  settled memory/ten-cycle/15-minute soak remain REQUIRED qualification work. No SPL,
  ultrasonic, other-board microphone or calibrated response claim.
- At the mixed-resolution 266.70Hz crossover, tones within +/-23.44Hz are an explicitly
  characterized boundary: adjacent-band sum can differ up to 1.85dB. Away from this
  boundary the numerical acceptance target is <=1dB. Do not interpret boundary bars
  as precision acoustic measurements. Co-developer credit remains @birolt29.
