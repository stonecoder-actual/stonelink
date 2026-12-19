# Heltec consolidation record

Reviewed 2026-12-19: fetched main `cda935c14f9b804d225836f226c17bd3690f49a0`
against Heltec `b50554f0492de49215cd3692d44c637072e9910a`.

Main had one unique commit: ordinary Wi-Fi AP media server, archive selectors,
byte-range parsing, collection/server storage locking, SX1262 LoRa benchmarks,
and associated tests, logs and wiring instructions.

| Item | Disposition |
| --- | --- |
| Archive selector and byte-range parser/test | Preserved under archive/usb-collector for a future HaLow port |
| Storage mutex and collection exclusion helper | Preserved beside collector for future serving/collection coordination |
| Browser pagination, preview and throughput UI | Useful ideas; source recoverable in Git history; current behavior unchanged |
| Ordinary Wi-Fi AP and commands | Excluded from active project: HaLow is the transport |
| SX1262/LoRa implementation and benchmarks | Excluded: no LoRa hardware going forward |
| Wi-Fi/LoRa event classifications | Excluded from active tools; no active producer |
| Old wiring and radio bench docs | Historical, recoverable in original main commit |

Moved retired collector source, components, tests, tools, build configuration
and hardware/results documents into `archive/usb-collector`. Removed generated
retired-board debugger files. Replaced the mixed historical root roadmap and
added architecture, testing and agent guidance. Preserved Heltec references and
third-party notices. Active firmware and sync behavior are unchanged.

The reviewed old main ancestry is joined using an ancestry-only merge; its
obsolete transports are not merged into the active target. Main then fast-forwards
to cleaned Heltec, preserving both histories without force pushing. Main is
canonical; both branch tips are aligned at cleanup publication.
