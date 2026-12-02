# C5 Retro implementation plan

Goal: implement an actual legal-cartridge DMG vertical slice, not placeholder UI.
Spec: ../specs/cym-c5-retro.md. Execution: one source writer; parent publication authorized after verification, no nested agents. Evidence /home/dev/projects/cym-retro-049. Existing project vocabulary retained; no new glossary/ADR needed.

- [x] Verify authority, liveness/worktrees, rules and preserve v3.0.48 apps/ELFs/configs before changes.
- [x] Record approved spec/acceptance matrix and supersede retained Arduboy backlog proposal.
- [x] Compare pinned legacy gnuboy and small maintained portable core; resolve actual core/audio license BEFORE import. Record exact revision/hash/source limits in component provenance.
- [x] tests/test_retro_core.py + tests/retro/: write actual CPU/frame/input/audio fixture assertions first. Run RED, import licensed core under ESP32C5/components/cym_retro/vendor/, implement isolated single-owner adapter. Build synthetic cartridge from reviewed source with valid header/checksums; never package commercial ROM/BIOS.
- [x] Add production validation API retro_validate(header,length), ROM-only cap 32768 and strict checksum/DMG/mapper/size checks. Test all truncations, hostile sizes, unsupported types, cancellation/read/allocation failures and mutation sensitivity. Core ROM reads bounded.
- [x] Before any executable build bump all three PROJECT_VER and nine current manifests/tests to v3.0.49. Preserve matching old packages and source; refresh allocation-class memory ledger.
- [x] Host real core first; then early WS35 compile. Core component sources gated WS35/WS28 only. No static state on seven other profiles.
- [x] Add explicit GAME_RETRO=3 and new versioned wire value, preserve old mode/reserved value and unknown rejection. Extend tests/test_game_mode.py fault cases without weakening existing assertions. Trace actual main admission including pending Chat before reboot; no live takeover.
- [x] Add bounded browser /sdcard/retro/gb/ using worker-owned SD reads, canonical root/regular files and paginated filenames, cancellation and errors. Test paths/symlinks/short reads and actual UI widgets in both orientations.
- [x] Add worker-owned core session/frame mailbox, native 160x144 indexed PSRAM frame, existing completion-owned display stages. Implement source-derived touch mapping/clear and Pause/Resume/Exit. Test CPU remains paused, input changes real frame and lifecycle drains/reopen.
- [x] Add actual core PCM adapter through existing verified WS codec routing; independent session ownership, copied bounded queue, cancel/drain/join before free, timeout retain. Test actual nonzero samples and ownership mutation; hardware audible NOT_RUN.
- [ ] Register maintained harness/prerequisites/license; run portable+sdk-native, tracked-only export, broad/40 standalones with authentic generated-artifact isolation/restoration.
- [ ] Freeze final source/dependencies/configs; guarded sequential or max two profiles, verified Ninja -j2, nine distinct profiles/36 exact artifacts, chip/version/partition/merged checks. No source edits while builds run.
- [ ] Private operator/checklist + staged Wiki, exact-source Handoff.md/final-verification.json/lease release, physical gates separate, parent review/publication only.

Review focus: malformed hostile ROM; no silent internal fallback; stale reserved intent; Chat storage/radio owner; audio/display completion versus task quiescence; no freeing live workers. Related regression exposure: startup/mode/storage/selector shared main; existing game byte-protected; ordinary Chat unchanged; all nine shared consumers compile.

## Checkpoint completed / next dependency chain
Completed: pinned licensed portable core/APU, original valid synthetic ROM; actual CPU/frame/input/PCM tests and checksum/input/ownership mutants; strict ROM-only validator; worker-only portable session and POSIX paginated library; early WS35 C5 cross-compile; shared version/current tests and maintained harness wiring.
Integration now implements and host-tests (1)-(4): explicit mode/selection NVS, real Chat admission, PSRAM-only bounds, internal 4096-byte worker, copied mailbox/PCM, actual LVGL controls/browser and retained stop joins. This is source integration, not hardware qualification. Next dependency: frozen full requalification, exact linked WS ELFs and parent review; hardware only on separate authorization. See private operator guide and evidence Handoff.md for commands and exact identities.

Current integration evidence uses /home/dev/projects/cym-retro-049-integration; original checkpoint outputs remain immutable. No renewed core discovery. Main -> retro_target_boot -> start_job -> worker -> retro_session_tick -> retro_core_frame is the production caller chain; final ELF evidence must verify retained engine symbols.
