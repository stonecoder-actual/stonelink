# StoneLink product requirements

Confirmed by the user on 2026-12-19. This describes the intended product;
it does not claim the current prototype implements it.

## Purpose and hardware

Replace the function of a SPYPOINT Cell-Link using HaLow instead of cellular.
An existing trail camera captures images onto the SPYPOINT SD-card-to-Micro-USB
adapter. A Heltec HT-HC33 V2 uses USB host access to periodically move those
images onto its separate local microSD. The Heltec's onboard camera is not the
selected acquisition path. Current MP4 support remains in the prototype;
required video behavior should be specified separately.

All devices use the same Heltec hardware with a selectable role. HaLow is the
inter-node transport. Ordinary 2.4 GHz Wi-Fi is allowed at the home node for
phone/computer access. No cellular service or LoRa transport is planned.
Bluetooth remains a possible future feature.

## Roles

| Role | Required function |
| --- | --- |
| Camera | USB adapter acquisition, periodic local archival, verified source cleanup, and access to media over HaLow |
| Repeater | Forward mesh traffic to extend reach; support one or multiple intermediate repeaters |
| Home | Join/anchor the HaLow network, automatically retain camera media on local microSD, and host the browser interface over ordinary Wi-Fi |

Role selection should be configuration of one firmware product, not separate
board targets. Combined roles are not yet a requirement. A repeater must not
need to store every image simply to forward traffic. Camera collection must
continue while the home node or mesh is unavailable, subject to available SD space.

## User experience

At home, users connect through Wi-Fi and open the home node's webpage to browse
camera-node images and copy/download, share and delete them. The interface
should show which camera owns an image and whether that camera is reachable.
The mesh may contain several camera nodes and multiple forwarding hops.
Local operation must not require cellular or an internet service.

The home node must support both creating its own Wi-Fi hotspot and joining the
household Wi-Fi network. Both access modes are required; simultaneous AP+STA
operation is not yet specified. Concurrent operation of the chosen Wi-Fi mode
with HaLow mesh still requires hardware validation.

The home node automatically retrieves and durably retains full image copies on
its own microSD, rather than relying only on previews or on-demand camera access.
Successfully replicated images remain browsable when camera nodes are offline.
Transfers must verify content before publishing a local copy and retry after
interruptions without creating duplicate assets. Home replication does not
implicitly delete the camera-node copy. Replication backlog and home storage-full
conditions must be visible; a network receipt alone is not durable completion.

Sharing means a user-facing share/export workflow. An internet-accessible link
or cloud storage is not implied; native browser sharing needs a supported
browser/security context and a download fallback.

## Acquisition and removal contract

The user requests periodic copy-and-remove, not indefinite source retention.
This is a required feature, but it is not implemented by the current firmware.

1. Obtain a safe source-access window; camera/source ownership and electrical
   behavior must be established before permitting source writes.
2. Copy eligible complete images into durable local staging and record identity.
3. Flush/sync and read back the local copy, checking size and content digest.
4. Commit a recoverable local archive record before requesting source removal.
5. Remove only the exact, unchanged source object corresponding to that verified
   archive, through a validated ownership/write workflow. A reused source name
   must not cause deletion of a newer capture.
6. Record cleanup outcome durably and recover conservatively after interruption.

Never clear or format the whole source blindly. Copy/verification failure, full
destination SD, uncertain source identity or uncertain ownership leaves the source
intact. HaLow/home availability is not required for local archival; source removal
follows verified local persistence, not a mere network transfer acknowledgment.
The existing source write barrier must stay in place until scoped cleanup is
implemented and validated. Existing read-only source behavior is a migration
constraint, not the final product requirement.

Browser deletion of archived media is separate from automatic adapter cleanup.
It needs an authenticated, explicit action against a stable node/asset identity,
coordination with transfers/collection, and a clear scope across any replicas.
Queue offline requests only if their identities and confirmation semantics are
designed; otherwise report the node unavailable rather than claim deletion.

## Open design decisions

- Does browser delete remove only the camera archive or every managed replica?
- Wi-Fi mode selection/fallback and whether simultaneous hotspot/router access is needed.
- Collection cadence, JPEG/video policy, SD capacity behavior and retry limits.
- Target camera/repeater count, number of hops, power sources and sleep behavior.

These choices should be settled before their dependent implementation. Multi-hop
capacity, routing recovery and concurrent Wi-Fi/HaLow operation need physical
validation; no node-count, hop-count, range or power guarantee is established.
