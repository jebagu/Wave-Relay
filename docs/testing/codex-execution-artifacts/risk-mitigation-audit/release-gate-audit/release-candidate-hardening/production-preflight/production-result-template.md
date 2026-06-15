# Wave Relay Production Result Template

## Session

- Date/time:
- Operator:
- Wave Relay build:
- Git revision:
- Output device:
- Device sample rate:
- Device buffer size:
- DVS/Dante device channel count:
- Sonic Sphere / receiver target:

## Automated Preflight

- Production preflight report path:
- Local qualification report path:
- Debug build result:
- Release build result:
- Realtime guardrail result:
- Fixture verification result:
- Device snapshot path:

## Dante Network

- Wired gigabit network confirmed: yes/no
- Wi-Fi in Dante path: yes/no
- DVS running before Wave Relay launch: yes/no
- Dante Controller route export path:
- DVS sample rate:
- Receiver sample rate:
- Clock master:
- Clock-domain status:
- Pull-up/down status:

## Route Map

| Source Channel | Intended Target | Dante Subscription | Identity Verified | Evidence |
| --- | --- | --- | --- | --- |
| CH001 | Speaker 01 |  |  |  |
| CH002 | Speaker 02 |  |  |  |
| CH003 | Speaker 03 |  |  |  |
| CH004 | Speaker 04 |  |  |  |
| CH005 | Speaker 05 |  |  |  |
| CH006 | Speaker 06 |  |  |  |
| CH007 | Speaker 07 |  |  |  |
| CH008 | Speaker 08 |  |  |  |
| CH009 | Speaker 09 |  |  |  |
| CH010 | Speaker 10 |  |  |  |
| CH011 | Speaker 11 |  |  |  |
| CH012 | Speaker 12 |  |  |  |
| CH013 | Speaker 13 |  |  |  |
| CH014 | Speaker 14 |  |  |  |
| CH015 | Speaker 15 |  |  |  |
| CH016 | Speaker 16 |  |  |  |
| CH017 | Speaker 17 |  |  |  |
| CH018 | Speaker 18 |  |  |  |
| CH019 | Speaker 19 |  |  |  |
| CH020 | Speaker 20 |  |  |  |
| CH021 | Speaker 21 |  |  |  |
| CH022 | Speaker 22 |  |  |  |
| CH023 | Speaker 23 |  |  |  |
| CH024 | Speaker 24 |  |  |  |
| CH025 | Speaker 25 |  |  |  |
| CH026 | Speaker 26 |  |  |  |
| CH027 | Speaker 27 |  |  |  |
| CH028 | Speaker 28 |  |  |  |
| CH029 | Speaker 29 |  |  |  |
| CH030 | Speaker 30 |  |  |  |
| CH031 | LFE 1 |  |  |  |
| CH032 | LFE 2 |  |  |  |

## Channel Walk

- Channel-walk source:
- Start time:
- End time:
- All 32 identities verified: yes/no
- Missing or swapped channels:
- Inactive channels silent: yes/no
- Evidence path:

## Soak

- Duration:
- Production buffer size:
- Dropouts observed:
- Clock warnings:
- Route/subscription warnings:
- Unexpected mutes:
- Memory trend:
- Result:

## Final Label

Choose exactly one label and attach matching evidence:

- Local-ready:
- Multichannel-ready:
- Dante-ready:
- Speaker-proven:

## Stop Conditions

Mark any stop condition that occurred:

- Wi-Fi in Dante path:
- DVS not running before app launch:
- DVS/receiver sample-rate mismatch:
- Clock-domain warning:
- Missing Dante subscription:
- Channel identity mismatch:
- Physical/capture proof missing:
- Soak failed:
- App build/test/guardrail failed:
