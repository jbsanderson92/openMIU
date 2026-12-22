# openMIU — 2003–2011 Saab 9-3 (9440) Main Instrument Unit Protocol & Specification

<p>
  <a href="https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD"><img src="https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate via PayPal" /></a>
  <a href="#table-of-contents"><img src="https://img.shields.io/badge/Docs-Table_of_Contents-1f6feb?style=for-the-badge" alt="Table of Contents" /></a>
  <a href="include/open_miu.h"><img src="https://img.shields.io/badge/C99_Header-open__miu.h-238636?style=for-the-badge" alt="C99 Reference Header" /></a>
  <a href="images/ng93_bus_architecture.jpg"><img src="https://img.shields.io/badge/Bus_Diagram-Click_to_Zoom-8957e5?style=for-the-badge" alt="Zoomable Bus Architecture Diagram" /></a>
  <a href="https://github.com/jbsanderson92/openLAN93ng"><img src="https://img.shields.io/badge/Suite-27_Open_Specs-30363d?style=for-the-badge" alt="openLAN93ng 27-Repo Suite" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-d29922?style=for-the-badge" alt="MIT License" /></a>
</p>

> ### A Quick Note From My Workbench
>
> Hey everyone — if you've ever chased a weird electrical gremlin on a 2003–2011 Saab 9-3, stared at a dead module wishing these networks weren't locked inside a black box, or wanted to build your own hardware for this platform, you already know why I started mapping all of this out. Every bitfield, memory table, pinout, and C99 header across these 27 `open*` repositories came out of hundreds of late nights and 3 AM sessions in the garage and at the bench—probing harnesses, logging CAN frames one switch press at a time, and buying spare modules from salvage yards so the Saab community never loses these cars to undocumented electronics.
>
> Everything here is 100% free and open-source—no paywalls, no gatekeeping, just the real numbers. If these specs saved your weekend, helped you rescue a car, or gave your own build a head start, please consider tossing a few bucks into the tip jar below. It goes straight toward coffee, spare bench modules, test leads, and keeping more 3 AM Saab projects coming. Seriously—thank you for reading, tinkering, and helping keep these cars on the road.
>
> [![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

---

Open-source, clean-room technical specification for the **Main Instrument Unit (`MIU`, I-Bus `0x246`)** instrument cluster on the **2003–2011 Saab 9-3 (`9440`)** (`SW Rev. 12763132 AA` & `12759341 AA`, Freescale `MC9S12DG128`). Defines all `8` I-Bus TX & `27` RX handles, `0x450` odometer broadcast, **`0x535` `2.6 mL/tick` cumulative fuel integration**, Night Panel gauge blanking (`0x460`), `MY07+` cluster-SID vs. `MY03–06` [`openSID`](https://github.com/jbsanderson92/openSID) architecture, HCS12 SPS flash manifests (`248 B` chunks, opaque `$27` ID `0x0374`), `36` verified `$1A` DIDs, `8` `$AE` gauge/telltale CPIDs, and all `67` `$3B` `THALIS` cluster configurations.

> [!CAUTION]
> **Safety & Alternator Excitation Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. The `MIU` drives primary driver-facing safety gauges, brake/SRS/ABS/oil warning telltales, and provides alternator `L`-terminal excitation supervision alongside `CIM`/`ECM`. Never operate a vehicle on public roads with cluster warning telltales overridden via `$AE`.

---

## Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)

<p align="center">
  <a href="images/ng93_bus_architecture.jpg">
    <img src="images/ng93_bus_architecture.jpg" alt="Saab 9-3 (9440) Complete P-Bus, I-Bus, and O-Bus Vehicle Network Architecture Diagram" width="100%" />
  </a>
  <br />
  <sub><b>Saab 9-3 (9440) Master Vehicle Bus Architecture (<code>P-BUS</code> · <code>I-BUS</code> · <code>O-BUS</code>)</b> — <a href="images/ng93_bus_architecture.jpg"><b>Click the diagram (or click here) to open the full-resolution zoomable view</b></a></sub>
</p>

---

## Table of Contents

- [Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)](#vehicle-network-architecture-diagram-click-to-blow-up--zoom)
- [1. System Architecture & Node Identity](#1-system-architecture--node-identity)
- [2. MCU Architecture & Memory Map (`12763132 AA`)](#2-mcu-architecture--memory-map-12763132-aa)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Transmit Matrix — MIU → I-Bus (`0x4BCA`, 8 Handles)](#31-transmit-matrix--miu--i-bus-0x4bca-8-handles)
  - [3.2 Receive Matrix — I-Bus → MIU (`0x4C79`, 27 Handles)](#32-receive-matrix--i-bus--miu-0x4c79-27-handles)
- [4. Bit-Level Frame & Signal Definitions](#4-bit-level-frame--signal-definitions)
  - [4.1 `0x450` — Odometer & Trip Counter (`MIU → I-Bus`, `DLC = 5`)](#41-0x450--odometer--trip-counter-miu--i-bus-dlc--5)
  - [4.2 Gauge & Telltale Input Scaling](#42-gauge--telltale-input-scaling)
- [5. Behavioral State Machine & Hardware Notes](#5-behavioral-state-machine--hardware-notes)
  - [5.1 VNMF (`0x626`), Node-Alive (`0x576`) & Sleep Compliance](#51-vnmf-0x626-node-alive-0x576--sleep-compliance)
  - [5.2 Tech 2 Diagnostics (`0x246` → `0x646` / `0x546`)](#52-tech-2-diagnostics-0x246--0x646--0x546)
  - [5.3 Alternator Excitation & Harness Checks](#53-alternator-excitation--harness-checks)
- [6. Platform-Agnostic C99 Reference Implementation (`openmiu.h`)](#6-platform-agnostic-c99-reference-implementation-openmiuh)
- [7. `0x535` (`2.6 mL/tick`) Fuel Integration, SPS Flash Map & Complete GMLAN Catalog (`0x246` → `0x646`)](#7-0x535-26-mltick-fuel-integration-sps-flash-map--complete-gmlan-catalog-0x246--0x646)
  - [7.1 `0x535` Fuel Tank & Cumulative Consumption Encoding (`DLC = 8`)](#71-0x535-fuel-tank--cumulative-consumption-encoding-dlc--8)
  - [7.2 HCS12 SPS Flash Memory Map (`12763132 AA` & `12759341 AA`)](#72-hcs12-sps-flash-memory-map-12763132-aa--12759341-aa)
  - [7.3 Verified `$1A` Live-Data & Cluster Identification DIDs (`36` Entries)](#73-verified-1a-live-data--cluster-identification-dids-36-entries)
  - [7.4 Verified `$AE` (`DeviceControl`) Gauge Sweep, LCD & Telltale CPIDs (`8` Entries)](#74-verified-ae-devicecontrol-gauge-sweep-lcd--telltale-cpids-8-entries)
  - [7.5 Verified `$3B` (`THALIS`) Cluster, Market, Chime & Service Configurations (`67` Entries)](#75-verified-3b-thalis-cluster-market-chime--service-configurations-67-entries)
- [8. Saab 9-3 (9440) Open-Source Ecosystem](#8-saab-9-3-9440-open-source-ecosystem)
- [9. Support, Legal Notice & Disclaimer](#9-support-legal-notice--disclaimer)

---

## 1. System Architecture & Node Identity

The factory MIU is a **Single-Wire CAN (`I-Bus`) only** module. It has no physical connection to the `500 kbps` P-Bus; CIM bridges Trionic 8 / ESP / TCM telemetry onto I-Bus (`0x108`, `0x170`, `0x230`, `0x535`). *(A custom replacement dash may optionally tap P-Bus in listen-only mode for `10 ms` racing telemetry while answering MIU contracts on I-Bus.)*

| Parameter | Value |
| :--- | :--- |
| **Component Reference** | `540` (MIU — I-Bus pass-through on `Pin 8` ↔ `Pin 7`) |
| **MCU** | **Freescale `MC9S12DG128`** (`HCS-12`, 16-bit Big-Endian, `128 KB` banked flash, MSCAN0) |
| **Software Revision** | **`12763132 AA`** (MY06, supersedes `12759341 AA`) |
| **Physical Bus** | **I-Bus** (`33.333 kbps` GMLAN SWCAN + HVWU, 11-bit standard IDs) |
| **VNMF Node ID** | `0x06` (**`0x626`** heartbeat — address `0x4BCE`) |
| **Node-Alive ID** | **`0x576`** (`DLC = 1`, `0x20` healthy — address `0x4BD0`) |
| **GMLAN Diagnostics** | Physical RX **`0x246`** → USDT **`0x646`**, UUDT **`0x546`**, Ext **`0x746`**; Functional **`0x101`** |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 2. MCU Architecture & Memory Map (`12763132 AA`)

On the `MC9S12DG128`, standard 11-bit CAN IDs are stored in unpaged Block 0 left-shifted by 5 bits (`stored_u16_be = can_id << 5`):

| Flash Block | Address Range | Length | Contents |
| :--- | :--- | :---: | :--- |
| **Block 0 (Unpaged)** | `0x00004000`–`0x00005F62` | `8,035 B` | **I-Bus TX Table (`0x4BCA`)**, **TX DLCs (`0x4BD8`)**, **I-Bus RX Table (`0x4C79`)**, **RX DLCs (`0x4CB1`)**, stepper microstep sine LUT (`0x5040`), LCD font (`0x5140`) |
| **Block 1 (Entry)** | `0x0000C000`–`0x0000C31B` | `796 B` | Startup `_start` (`0xC000`) & MSCAN0 ISR trampolines (`0xC308`–`0xC31B`) |
| **Blocks 2–4 (Banked)** | `0x00388000`–`0x003AB9B1` | `~46.9 KB` | Gauge damping, warning evaluation & odometer logic (`PPAGE 0x38`–`0x3A`) |
| **Block 5 (MSCAN0)** | `0x003B8000`–`0x003BB82A` | `14,379 B` | MSCAN0 driver (`0x3B9756`–`0x3B98C0`) & `0x626` VNMF state machine (`0x3BB135`) |
| **Block 6 (Diag)** | `0x003C8000`–`0x003CB8F7` | `14,584 B` | GMLAN ISO-TP / `0xAE` `DeviceControl` handlers (`0x246` → `0x646` / `0x546`) |
| **Block 7 (Vectors)** | `0x003FDE40`–`0x003FDEFF` | `192 B` | Relocated vector table + application-valid marker (`0xAA`) |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 3. CAN Protocol Specification (TX & RX Matrices)

### 3.1 Transmit Matrix — MIU → I-Bus (`0x4BCA`, 8 Handles)

| CAN ID | `sh5BE` | DLC | Period / Trigger | Role & Consumers | Example Payload (Hex) |
| :--- | :---: | :---: | :--- | :--- | :--- |
| **`0x100`** | `0x2000` | 0 | Event (Wake) | **SWCAN High-Voltage Wake-Up (`HVWU`)** empty frame | *(empty, DLC 0)* |
| **`0x390`** | `0x7200` | 4–8 | Periodic / Event | **Cluster Warning, Fuel Sensor & Status Broadcast** (to ICM2, BCM) | `00 01 00 00` |
| **`0x450`** | `0x8A00` | 5–8 | `1000 ms` / Event | **Vehicle Odometer & Trip Counter** (`b0[7]=1` valid, `b1..b4` 32-bit BE) | `80 00 02 49 F0` |
| **`0x546`** | `0xA8C0` | 8 | On `0xA9` / `0xAA` | **GMLAN UUDT Diagnostic Stream** (DTCs & DPIDs) | `81 00 00 00 7E 00 00 00` |
| **`0x576`** | `0xAEC0` | 1 | Periodic | **MIU Node-Alive Monitor** (`b0 >> 5 == 1` → `0x20` healthy) | `20` |
| **`0x626`** | `0xC4C0` | 8 | `3000 ms` (Awake) | **VNMF Network Management Heartbeat** — Node `0x06` | `00 00 00 00 00 00 00 00` |
| **`0x646`** | `0xC8C0` | 8 | On `0x246` RX | **GMLAN USDT Diagnostic Response** (ISO-TP for Tech 2) | `01 7E 00 00 00 00 00 00` |
| `0x746` | `0xE8C0` | 8 | On Cal / Eng | Extended engineering / calibration response | `00 00 00 00 00 00 00 00` |

### 3.2 Receive Matrix — I-Bus → MIU (`0x4C79`, 27 Handles)

| Idx | CAN ID | DLC | Source | Role & Decoded Gauge / Telltale Signals | Example Payload (Hex) |
| :---: | :--- | :---: | :--- | :--- | :--- |
| `00` | `0x740` | 6 | ICM2 | Infotainment / menu configuration broadcast | `00 00 00 00 00 00` |
| `01` | **`0x535`** | 3–4 | BCM / REC | **Fuel Level:** `b1` (`0x00` = Empty + low-fuel lamp, `0x80` = 50%, `0xFF` = Full) | `20 C0 00` |
| `02` | `0x530` | 7 | TPMS | 4-corner tire pressure status & fault indicator | `01 01 00 00 00 00 00` |
| `03` | **`0x520`** | 6 | BCM | Master vehicle clock & date (`YY MM DD HH Min Sec`) | `1A 0C 06 0E 1E 2D` |
| `04` | `0x500` | 3 | SPA / BCM | Audible chime / park-assist indicator sync | `00 00 00` |
| `05` | **`0x460`** | 5 | ICM2 | **Dimmer & Night Panel:** `b0[6]` Night Panel, `b1` cluster PWM, `b4` LCD PWM | `00 FF FF 03 FC` |
| `06` | `0x445` | 4 | BCM | Ambient outside temperature (`(b1 / 2) - 40 °C`) | `00 64 00 00` |
| `07` | **`0x380`** | 6 | REC | **Brake / Handbrake Warning** (`b0 & 0x20`) & rear lamp status | `00 00 00 00 00 00` |
| `08` | **`0x370`** | 3 | UEC | **Backlight Gate & Fogs:** `b1 & 0x80` Lights ON, `b1 & 0x04` Front Fog, `b1 & 0x02` Rear Fog | `00 80 00` |
| `09` | `0x340` | 3–5 | RLDM | Rear door / body lock status | `01 00 00` |
| `10` | `0x310` | 8 | ICM2 | Unit preferences (`b0[5:4]`), Service Reset (`b0[0]`), ESP OFF (`b1[0]`) | `00 00 00 42 40 00 00 00` |
| `11` | **`0x300`** | 2 | BCM | **High-Beam Telltale:** `b1 = 0x20` High Beam ON (`0x10` Low Beam, `0x00` Off) | `02 20` |
| `12` | `0x290` | 5 | CIM | Turn-signal stalk state (`b4 & 0x40` Left, `b4 & 0x80` Right) | `00 00 00 80 00` |
| `13` | **`0x246`** | 0* | Tester | **MIU Physical Diagnostic Request (ISO-TP)** — Tech 2 entry point | `01 3E 00 00 00 00 00 00` |
| `14` | `0x220` | 8 | CIM | Steering / comfort status | `10 00 00 00 00 00 00 00` |
| `15` | **`0x211`** | 4 | BCM | **Turn-Signal Arrows:** `b2 = 0xA8` Left, `0x54` Right, `0xFC` Hazards, `0x00` Off | `00 00 A8 43` |
| `16` | **`0x210`** | 8 | BCM / CIM | **ESP/TCS Lamp** (`b0[6:5]` = `1`/`2`) & LHD/RHD (`b5[7]`) | `00 00 00 00 00 00 00 00` |
| `17` | **`0x170`** | 3 | CIM | **Coolant Temp Gauge:** `b1 = T_C + 40` (`90 °C` → `0x82`); oil/temp flags (`b0[1:0]`) | `00 82 00` |
| `18` | `0x160` | 3–4 | CIM | Powertrain / A/C warning flags (`b0[4]`, `b0[0]`) | `00 00 00` |
| `19` | `0x140` | 5 | CIM | Ignition / crank / battery-charging (`D+`) fault lamp | `01 00 00 00 00` |
| `20` | **`0x108`** | 6–7 | CIM | **Tachometer, Speedometer & CEL:** `b0[0]` run, `b1:b2` RPM, `b3:b4` km/h×10, `b5[0]` MIL | `01 03 52 03 E8 00` |
| `21` | `0x101` | 8 | Tester | Functional GMLAN diagnostic broadcast (`FE 01 28`, `FE 01 3E`, `FE 01 20`) | `FE 01 3E 00 00 00 00 00` |
| `22` | `0x100` | 0 | Any | SWCAN High-Voltage Wake-Up (`HVWU`) | *(empty, DLC 0)* |
| `23` | **`0x091`** | 4 | CIM / ESP | **ABS / EBD Warning Lamps:** `b0 & 0x0C` / `b1 & 0x13`; `b1 & 0x80` brake active | `00 00 00 00` |
| `24` | `0x090` | 1 | ISM | Ignition Switch Module status *(distinct from `726 SLM`)* | `80` |
| `25` | **`0x070`** | 2 | ACM (SDM) | **Airbag / SRS Warning Lamp** (`b0 & 0xA0`) | `00 00` |
| `26` | **`0x060`** | 3 | CIM | **Master Ignition & Battery:** `00 00` Sleep, `00 60` On, `00 A0` Run; `b2` battery V | `00 A0 8A` |

*(Note: On automatic cars equipped with LCD PRNDM display, gear position is carried on `0x230` `b0[6:4]`, and 2.0T/Aero boost gauge scaling reads manifold pressure via `0x108`/`0x180`.)*

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 4. Bit-Level Frame & Signal Definitions

### 4.1 `0x450` — Odometer & Trip Counter (`MIU → I-Bus`, `DLC = 5`)

| Byte | Bits | Field | Encoding |
| :---: | :---: | :--- | :--- |
| **0** | `7` (`0x80`) | `OdometerValid` | `1` (`0x80`) = odometer value valid |
| **1–4** | `31:0` | `DistanceValue` | 32-bit Big-Endian cumulative distance counter |

### 4.2 Gauge & Telltale Input Scaling

- **Tachometer (`0x108` `b1:b2`):** Unsigned 16-bit Big-Endian `RPM` (`0`–`8000`), active when `b0 & 0x01`.
- **Speedometer (`0x108` `b3:b4`):** Unsigned 16-bit Big-Endian `km/h × 10` (`100.0 km/h` = `1000` = `0x03E8`).
- **Coolant Temperature (`0x170` `b1`):** `raw = temp_C + 40` (`90 °C` = `130` = `0x82`; `120 °C` = `0xA0` red zone).
- **Fuel Gauge (`0x535` `b1`):** `0x00` = `0%` (illuminates low-fuel amber lamp), `0x80` = `50%`, `0xFF` = `100%`.
- **Night Panel (`0x460` `b0 & 0x40`):** Extinguishes non-essential gauges above `140 km/h` (`90 mph`) unless a threshold/fault event occurs.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 5. Behavioral State Machine & Hardware Notes

### 5.1 VNMF (`0x626`), Node-Alive (`0x576`) & Sleep Compliance
- **Wake:** On `0x060` leaving `00 00`, send `0x626` (`01 00 00 00 00 00 00 00`), then transmit `00 00 ...` every **3000 ms** and `0x576` (`20`) periodically.
- **Sleep:** When `0x060` returns to `00 00` (or disappears > `5 s`), **immediately stop all CAN transmissions** so I-Bus sleeps after `8 s` without draining the battery.

### 5.2 Tech 2 Diagnostics (`0x246` → `0x646` / `0x546`)
- Respond to ISO-TP requests on `0x246` via `0x646` (`0x3E` → `0x7E`, `0x10` → `0x50`, `0x20` → `0x60`, `0x04` → `0x44`, `0x28` → `0x68`), and answer `0xA9` (`ReadDTC`, `03 A9 81 10`) on `0x546` with **`81 00 00 00 7E`** (0 DTCs). Supporting `0xAE` (`DeviceControl`) enables Tech 2 needle-sweep and telltale tests.

### 5.3 Alternator Excitation & Harness Checks
1. **Alternator `D+`/`L` Pull-Up:** Verify `~14.2V` charging with the stock MIU unplugged; if unexcited (`~12.4V`), install a `470 Ω` `1W` resistor from switched `+15` (`+12V`) to the alternator exciter pin.
2. **Pass-Through & Direct Switches:** Bridge I-Bus `Pin 8 ↔ Pin 7` on the MIU plug and route any hardwired brake-fluid or handbrake contact to your controller.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 6. Platform-Agnostic C99 Reference Implementation (`openmiu.h`)

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    bool     bus_awake;
    bool     comm_muted;
    uint32_t odometer_km;
    uint32_t last_060_rx_ms;
    uint32_t last_1000_tx_ms;
    uint32_t last_vnmf_tx_ms;

    /* Decoded Gauge & Indicator State */
    uint16_t rpm;
    uint16_t speed_kmh_x10;
    int16_t  coolant_c;
    uint8_t  fuel_raw;
    uint8_t  dimmer_cluster;
    uint8_t  dimmer_lcd;
    bool     night_panel;
    bool     turn_left;
    bool     turn_right;
    bool     high_beam;
    bool     warn_cel;
    bool     warn_abs;
    bool     warn_esp;
    bool     warn_brake;
} openmiu_t;

extern void openmiu_ibus_tx(uint16_t can_id, const uint8_t *data, uint8_t dlc);
extern void openmiu_ibus_sleep(bool enter_sleep);

static inline void openmiu_init(openmiu_t *m) {
    memset(m, 0, sizeof(*m));
    m->dimmer_cluster = 0xFFu;
    m->dimmer_lcd     = 0xFFu;
}

static inline void openmiu_handle_0x246(openmiu_t *m, const uint8_t d[8], uint8_t dlc) {
    if (dlc < 2u || (d[0] & 0xF0u) != 0x00u) return;
    uint8_t sid = d[1];
    uint8_t resp[8] = {0};

    if (sid == 0xA9u) {
        const uint8_t no_dtcs[5] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu };
        openmiu_ibus_tx(0x546u, no_dtcs, 5u);
        return;
    }
    switch (sid) {
        case 0x3Eu: resp[0] = 0x01u; resp[1] = 0x7Eu; break;
        case 0x10u: resp[0] = 0x01u; resp[1] = 0x50u; break;
        case 0x20u: resp[0] = 0x01u; resp[1] = 0x60u; m->comm_muted = false; break;
        case 0x04u: resp[0] = 0x01u; resp[1] = 0x44u; break;
        case 0x28u: resp[0] = 0x01u; resp[1] = 0x68u; m->comm_muted = true;  break;
        default:    resp[0] = 0x03u; resp[1] = 0x7Fu; resp[2] = sid; resp[3] = 0x11u; break;
    }
    openmiu_ibus_tx(0x646u, resp, 8u);
}

static inline void openmiu_on_ibus_rx(openmiu_t *m, uint16_t id,
                                      const uint8_t *d, uint8_t dlc, uint32_t now_ms) {
    switch (id) {
        case 0x060u:
            if (dlc >= 2u) {
                m->last_060_rx_ms = now_ms;
                bool awake = (d[0] != 0x00u || d[1] != 0x00u);
                if (awake && !m->bus_awake) {
                    m->bus_awake = true;
                    openmiu_ibus_sleep(false);
                    const uint8_t vnmf_init[8] = { 0x01u, 0, 0, 0, 0, 0, 0, 0 };
                    openmiu_ibus_tx(0x626u, vnmf_init, 8u);
                    m->last_vnmf_tx_ms = now_ms;
                } else if (!awake && m->bus_awake) {
                    m->bus_awake = false;
                    openmiu_ibus_sleep(true);
                }
            }
            break;
        case 0x101u:
            if (dlc >= 3u && d[0] == 0xFEu && (d[1] & 0xF0u) == 0x00u) {
                if (d[2] == 0x28u) m->comm_muted = true;
                if (d[2] == 0x20u) m->comm_muted = false;
            }
            break;
        case 0x108u:
            if (dlc >= 6u) {
                m->rpm           = (uint16_t)((d[1] << 8) | d[2]);
                m->speed_kmh_x10 = (uint16_t)((d[3] << 8) | d[4]);
                m->warn_cel      = (d[5] & 0x01u) != 0u;
            }
            break;
        case 0x170u: if (dlc >= 2u) m->coolant_c  = (int16_t)d[1] - 40; break;
        case 0x211u:
            if (dlc >= 3u) {
                m->turn_left  = (d[2] == 0xA8u || d[2] == 0xFCu);
                m->turn_right = (d[2] == 0x54u || d[2] == 0xFCu);
            }
            break;
        case 0x300u: if (dlc >= 2u) m->high_beam  = (d[1] == 0x20u); break;
        case 0x380u: if (dlc >= 1u) m->warn_brake = (d[0] & 0x20u) != 0u; break;
        case 0x091u: if (dlc >= 1u) m->warn_abs   = (d[0] & 0x0Cu) != 0u; break;
        case 0x210u: if (dlc >= 1u) m->warn_esp   = ((d[0] >> 5) & 0x03u) != 0u; break;
        case 0x460u:
            if (dlc >= 5u) {
                m->night_panel    = (d[0] & 0x40u) != 0u;
                m->dimmer_cluster = d[1];
                m->dimmer_lcd     = d[4];
            }
            break;
        case 0x535u: if (dlc >= 2u) m->fuel_raw = d[1]; break;
        case 0x246u: openmiu_handle_0x246(m, d, dlc);   break;
        default: break;
    }
}

static inline void openmiu_tick(openmiu_t *m, uint32_t now_ms) {
    if (!m->bus_awake) return;
    if ((now_ms - m->last_060_rx_ms) > 5000u) {
        m->bus_awake = false;
        openmiu_ibus_sleep(true);
        return;
    }
    if (m->comm_muted) return;

    if ((now_ms - m->last_1000_tx_ms) >= 1000u) {
        const uint8_t alive = 0x20u;
        openmiu_ibus_tx(0x576u, &alive, 1u);
        uint8_t odo[5] = {
            0x80u,
            (uint8_t)(m->odometer_km >> 24), (uint8_t)(m->odometer_km >> 16),
            (uint8_t)(m->odometer_km >> 8),  (uint8_t)(m->odometer_km & 0xFFu)
        };
        openmiu_ibus_tx(0x450u, odo, 5u);
        m->last_1000_tx_ms = now_ms;
    }
    if ((now_ms - m->last_vnmf_tx_ms) >= 3000u) {
        const uint8_t vnmf_cont[8] = {0};
        openmiu_ibus_tx(0x626u, vnmf_cont, 8u);
        m->last_vnmf_tx_ms = now_ms;
    }
}
```



<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 7. `0x535` (`2.6 mL/tick`) Fuel Integration, SPS Flash Map & Complete GMLAN Catalog (`0x246` → `0x646`)

### 7.1 `0x535` Fuel Tank & Cumulative Consumption Encoding (`DLC = 8`)
- **`d[1..2]` (`16-bit` Big-Endian):** Wrapping cumulative injected-fuel accumulator scaled at **`2.6 mL / tick`** (`0.0026 L / LSB`), consumed by `MIU` and `ICM2` / [`openSID`](https://github.com/jbsanderson92/openSID) (`MY03–06` dash-top HPD; integrated directly inside `MIU` LCD on `MY07–11`) for distance-to-empty (`DTE`) and average fuel consumption.
- **`d[3]` (`8-bit` unsigned):** Filtered fuel sender level (`0..100 %`), driving the `MIU` fuel stepper gauge and low-fuel reserve telltale.

### 7.2 HCS12 SPS Flash Memory Map (`12763132 AA` & `12759341 AA`)

| SPS Package | Part Number | Bus & CAN IDs (`TX` / `RX`) | Diag Addr | Protocol | Chunk (B) | `$27` Algo ID | Segments (Order: Role @ Base, Size) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `MIU_12763132AA_SPS` | **`12763132AA`** | `I-BUS` (`0x246` / `0x646`) | `0x60` | `HCS12_GBF_STREAM` | `248` | **`0x0374`** | `M0` utility (`522 B`); `M2` driver @ `0x003000` (`1654 B`); `M1` app @ `0x004000` (`8035 B`); `M1` app @ `0x00C000` (`796 B`); `M1` app @ `0x388000` (`16342 B`); `M1` app @ `0x398000` (`15820 B`); `M1` app @ `0x3A8000` (`14770 B`); `M1` app @ `0x3B8000` (`14379 B`); `M1` app @ `0x3C8000` (`14584 B`); `M1` app @ `0x3FDE40` (`192 B`) |
| `MIU_12759341AA_SPS` | **`12759341AA`** | `I-BUS` (`0x246` / `0x646`) | `0x60` | `HCS12_GBF_STREAM` | `248` | **`0x0374`** | `M0` utility (`522 B`); `M2` driver @ `0x003000` (`1654 B`); `M1` app @ `0x004000` (`8015 B`); `M1` app @ `0x00C000` (`796 B`); `M1` app @ `0x388000` (`16342 B`); `M1` app @ `0x398000` (`15827 B`); `M1` app @ `0x3A8000` (`13569 B`); `M1` app @ `0x3B8000` (`14435 B`); `M1` app @ `0x3C8000` (`14750 B`); `M1` app @ `0x3FDE40` (`192 B`) |

### 7.3 Verified `$1A` Live-Data & Cluster Identification DIDs (`36` Entries)

| Service | DID / PID | Parameter Name | Byte.Bit | Width (b) | Sign | Scaling / Decode | Unit |
| :---: | :---: | :--- | :---: | :---: | :---: | :--- | :---: |
| `0x1A` | **`0x90`** | Vehicle Identification Number (VIN) | `0.0` | `136` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x97`** | System Name / Engine Type | `0.0` | `128` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xC1`** | Hardware Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCB`** | End Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xC2`** | Software Module Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCC`** | Base Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xDB`** | Calibration Alpha Code | `0.0` | `16` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x99`** | Programming Date | `0.0` | `32` | `U` | `bcd_date` | — |
| `0x1A` | **`0x98`** | Repair Shop / Tester Serial | `0.0` | `80` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x9A`** | Diagnostic Data / State | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB0`** | ECU GMLAN Diagnostic Address | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x41`** | Odometer Value | `0.0` | `24` | `U` | `x` | km |
| `0x1A` | **`0x0D`** | MIU RoofV ($0D) | `0.5` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x04`** | MIU Head Lamp Light Symmetry ($04) | `3.0` | `4` | `U` | `enum` | — |
| `0x1A` | **`0x02`** | MIU Brake System ($02) | `1.5` | `2` | `U` | `enum` | — |
| `0x1A` | **`0x03`** | MIU Brake System ($03) | `1.5` | `2` | `U` | `enum` | — |
| `0x1A` | **`0x2C`** | MIU Engine Fuel Type ($2C) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x2D`** | MIU Engine Fuel Type ($2D) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x30`** | MIU Engine Fuel Type ($30) | `2.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x30`** | MIU Engine Fuel Type ($30) | `3.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x30`** | MIU Engine Fuel Type ($30) | `4.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x36`** | MIU Engine Fuel Type ($36) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x38`** | MIU Engine Fuel Type ($38) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x02`** | MIU Head Lamp Type ($02) | `1.3` | `2` | `U` | `enum` | — |
| `0x1A` | **`0x02`** | MIU Head Lamp Type ($02) | `1.4` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x03`** | MIU Head Lamp Type ($03) | `1.4` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x0D`** | MIU Head Lamp Type ($0D) | `5.0` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x0D`** | MIU Head Lamp Type ($0D) | `13.4` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x02`** | MIU Ultrasonic Sensor ($02) | `0.5` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x02`** | MIU Navigation System ($02) | `0.1` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x03`** | MIU Navigation System ($03) | `0.3` | `5` | `U` | `enum` | — |
| `0x1A` | **`0x03`** | MIU Navigation System ($03) | `0.5` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x03`** | MIU Navigation System ($03) | `0.4` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x05`** | MIU Navigation System ($05) | `0.3` | `5` | `U` | `enum` | — |
| `0x1A` | **`0x07`** | MIU Navigation System ($07) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x08`** | MIU Navigation System ($08) | `0.0` | `8` | `U` | `enum` | — |

### 7.4 Verified `$AE` (`DeviceControl`) Gauge Sweep, LCD & Telltale CPIDs (`8` Entries)

| CPID | Actuator / Control Function | `param_len` | Activate Bytes | Release Bytes | Session | `$27` Gate | `0x3E` Keep-Alive |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`0x01`** | MIU All Cluster Warning Telltales ON | `4` | `0xFF9F9F00` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | MIU Speedometer Gauge Sweep (100 km/h) | `2` | `0x03E8` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x04`** | MIU Tachometer Gauge Sweep (3000 RPM) | `2` | `0x0BB8` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x05`** | MIU Turbo Boost Gauge Midscale (50%) | `1` | `0x32` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x06`** | MIU Fuel Level Gauge Test (40 L) | `2` | `0x0190` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x07`** | MIU Coolant Temp Gauge Midscale (90 C) | `1` | `0x5A` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x08`** | MIU Main Odometer LCD Segment Test | `4` | `0x03640E00` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x09`** | MIU Trip Odometer LCD Segment Test | `3` | `0x0D9032` | `0x000000` | `0x10:0x02` | No | `2000 ms` |

### 7.5 Verified `$3B` (`THALIS`) Cluster, Market, Chime & Service Configurations (`67` Entries)

| DID | Len (B) | Byte | Mask (`Shift`) | Configuration Parameter | Encoded Option Values | Session | `$27` Gate |
| :---: | :---: | :---: | :---: | :--- | :--- | :---: | :---: |
| **`0x0D`** | `17` | `0` | `0x20` (`>>5`) | MIU RoofV | `0x00` = Sunroof, `0x20` = Convertible | `0x10:0x02` | No |
| **`0x04`** | `7` | `3` | `0x0F` (`>>0`) | MIU Head Lamp Light Symmetry | `0x00` = Left Asymmetric Light / Right Asymmetric Light, `0x01` = Symmetric Light | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x60` (`>>5`) | MIU Brake System | `0x00` = TCS - ABS-M / ESP, `0x20` = ESP+ | `0x10:0x02` | No |
| **`0x03`** | `2` | `1` | `0x60` (`>>5`) | MIU Brake System | `0x20` = ESP+, `0x60` = TCS - ABS-M / ESP | `0x10:0x02` | No |
| **`0x2C`** | `1` | `0` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x00` = BioPower E85 for A20NFT, `0x01` = Petrol for A20NFT | `0x10:0x02` | No |
| **`0x2D`** | `1` | `0` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x00` = BioPower E85 for A20NFT, `0x01` = Petrol for A20NFT | `0x10:0x02` | No |
| **`0x30`** | `5` | `2` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x02` = Petrol for A20NFT, `0x03` = BioPower E85 for A20NFT | `0x10:0x02` | No |
| **`0x30`** | `5` | `3` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x02` = Petrol for A20NFT, `0x03` = BioPower E85 for A20NFT | `0x10:0x02` | No |
| **`0x30`** | `5` | `4` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x02` = Petrol for A20NFT, `0x03` = BioPower E85 for A20NFT | `0x10:0x02` | No |
| **`0x36`** | `1` | `0` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x02` = Petrol for A20NFT, `0x03` = BioPower E85 for A20NFT | `0x10:0x02` | No |
| **`0x38`** | `1` | `0` | `0xFF` (`>>0`) | MIU Engine Fuel Type | `0x02` = Petrol for A20NFT, `0x03` = BioPower E85 for A20NFT | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x18` (`>>3`) | MIU Head Lamp Type | `0x00` = Halogen, `0x08` = Xenon, `0x18` = AFL Xenon | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x10` (`>>4`) | MIU Head Lamp Type | `0x00` = Halogen, `0x10` = AFL Xenon / Xenon | `0x10:0x02` | No |
| **`0x03`** | `2` | `1` | `0x10` (`>>4`) | MIU Head Lamp Type | `0x00` = Halogen, `0x10` = AFL Xenon / Xenon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `5` | `0x01` (`>>0`) | MIU Head Lamp Type | `0x00` = AFL Xenon / Halogen, `0x01` = Xenon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `13` | `0x10` (`>>4`) | MIU Head Lamp Type | `0x00` = Halogen / AFL Xenon, `0x10` = Xenon | `0x10:0x02` | No |
| **`0x02`** | `3` | `0` | `0x20` (`>>5`) | MIU Ultrasonic Sensor | `0x00` = With, `0x20` = Without | `0x10:0x02` | No |
| **`0x02`** | `3` | `0` | `0x02` (`>>1`) | MIU Navigation System | `0x00` = Without / With, `0x02` = Prepared for GPS Navigation | `0x10:0x02` | No |
| **`0x03`** | `2` | `0` | `0xF8` (`>>3`) | MIU Navigation System | `0x00` = Without, `0x08` = With, `0x10` = Prepared for GPS Navigation | `0x10:0x02` | No |
| **`0x03`** | `2` | `0` | `0x20` (`>>5`) | MIU Navigation System | `0x00` = Without, `0x20` = With | `0x10:0x02` | No |
| **`0x03`** | `2` | `0` | `0x10` (`>>4`) | MIU Navigation System | `0x00` = Without, `0x10` = With | `0x10:0x02` | No |
| **`0x05`** | `1` | `0` | `0xF8` (`>>3`) | MIU Navigation System | `0x00` = Without, `0x08` = With, `0x10` = Prepared for GPS Navigation | `0x10:0x02` | No |
| **`0x07`** | `1` | `0` | `0xFF` (`>>0`) | MIU Navigation System | `0x00` = Without, `0x01` = Prepared for GPS Navigation, `0x05` = With | `0x10:0x02` | No |
| **`0x08`** | `1` | `0` | `0xFF` (`>>0`) | MIU Navigation System | `0x00` = Without, `0x01` = With / Prepared for GPS Navigation | `0x10:0x02` | No |
| **`0x04`** | `7` | `0` | `0xF0` (`>>4`) | MIU Country setting | `0x30` = Scandinavia, `0x50` = Caribbean, `0x60` = Central America | `0x10:0x02` | No |
| **`0x04`** | `7` | `1` | `0x0F` (`>>0`) | MIU Country setting | `0x03` = Caribbean, `0x04` = Central America | `0x10:0x02` | No |
| **`0x02`** | `3` | `2` | `0x7F` (`>>0`) | MIU Additional Heater | `0x00` = Without, `0x01` = With | `0x10:0x02` | No |
| **`0x0C`** | `8` | `0` | `0xFF` (`>>0`) | MIU Fuel Tank, Volume | `0x00` = Volume 58L / Volume 61L, `0x01` = Volume 61L, saddle tank | `0x10:0x02` | No |
| **`0x0A`** | `1` | `0` | `0xFF` (`>>0`) | MIU Engine denomination | `0x00` = Z19DT, 1.9TiD (8v 120hp) / A20NFT, `0x01` = Z19DTH, 1.9TiD (16v 150hp) / B207E, 1.8t, `0x02` = Z19DTR, 1.9TTiDs (16v 180hp) / B207F, `0x03` = B207L, 2.0t / Z19DTR Euro5, `0x04` = B207M, `0x05` = B207R, 2.0T (AERO) (+7 more) | `0x10:0x02` | No |
| **`0x0D`** | `17` | `6` | `0xFF` (`>>0`) | MIU Engine denomination | `0x00` = Z18XE, 1.8i / A20NFT, `0x01` = B207E, 1.8t, `0x02` = B207F, `0x03` = B207L, 2.0t, `0x04` = B207M, `0x05` = B207R, 2.0T (AERO) (+10 more) | `0x10:0x02` | No |
| **`0x0D`** | `17` | `13` | `0x01` (`>>0`) | MIU Model Year | `0x00` = 2011, `0x01` = 2012 | `0x10:0x02` | No |
| **`0x13`** | `9` | `0` | `0xFF` (`>>0`) | MIU Service Program | `0x00` = US - CA / Z19 - Heavy Duty (10 000 km), `0x01` = WW, `0x02` = EU | `0x10:0x02` | No |
| **`0x13`** | `9` | `1` | `0xFF` (`>>0`) | MIU Service Program | `0x00` = US - CA / Z19 - Heavy Duty (10 000 km), `0x01` = WW, `0x02` = EU | `0x10:0x02` | No |
| **`0x0D`** | `17` | `2` | `0xC0` (`>>6`) | MIU Body Style | `0x00` = Sedan, `0x40` = Wagon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `3` | `0x1F` (`>>0`) | MIU Body Style | `0x00` = Sedan, `0x01` = Wagon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `4` | `0xF0` (`>>4`) | MIU Body Style | `0x00` = Sedan, `0x10` = Wagon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `13` | `0xE0` (`>>5`) | MIU Body Style | `0x00` = Sedan, `0x20` = Wagon | `0x10:0x02` | No |
| **`0x0D`** | `17` | `4` | `0xF8` (`>>3`) | MIU Body Style | `0x00` = Sedan, `0x08` = Wagon | `0x10:0x02` | No |
| **`0x02`** | `3` | `2` | `0x80` (`>>7`) | MIU Fuel Type | `0x00` = Petrol, `0x80` = E85 | `0x10:0x02` | No |
| **`0x0D`** | `17` | `0` | `0x08` (`>>3`) | MIU Fuel Type | `0x00` = Petrol, `0x08` = E85 | `0x10:0x02` | No |
| **`0x2C`** | `1` | `0` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Petrol, `0x01` = Diesel, `0x02` = E85 | `0x10:0x02` | No |
| **`0x2D`** | `1` | `0` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Petrol, `0x01` = Diesel, `0x02` = E85 | `0x10:0x02` | No |
| **`0x30`** | `5` | `2` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Diesel / Petrol, `0x01` = E85 | `0x10:0x02` | No |
| **`0x30`** | `5` | `3` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Diesel / Petrol, `0x01` = E85 | `0x10:0x02` | No |
| **`0x30`** | `5` | `4` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Diesel / Petrol, `0x01` = E85 | `0x10:0x02` | No |
| **`0x36`** | `1` | `0` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Petrol / Diesel, `0x01` = E85 | `0x10:0x02` | No |
| **`0x38`** | `1` | `0` | `0xFF` (`>>0`) | MIU Fuel Type | `0x00` = Diesel / Petrol, `0x01` = E85 | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x18` (`>>3`) | MIU Market | `0x00` = EU, `0x08` = GB, `0x10` = ME / PA, `0x18` = AU / US | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x10` (`>>4`) | MIU Market | `0x00` = EU, `0x10` = GB | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x04` (`>>2`) | MIU Market | `0x00` = US / EU, `0x04` = CA / GB | `0x10:0x02` | No |
| **`0x03`** | `2` | `1` | `0x10` (`>>4`) | MIU Market | `0x00` = EU, `0x10` = GB | `0x10:0x02` | No |
| **`0x03`** | `2` | `1` | `0x60` (`>>5`) | MIU Market | `0x20` = EU, `0x40` = US / GB, `0x60` = CA / ME | `0x10:0x02` | No |
| **`0x05`** | `1` | `0` | `0x04` (`>>2`) | MIU Market | `0x00` = ME / EU, `0x04` = GB | `0x10:0x02` | No |
| **`0x05`** | `1` | `0` | `0x02` (`>>1`) | MIU Market | `0x00` = EU / ME, `0x02` = GB | `0x10:0x02` | No |
| **`0x07`** | `1` | `0` | `0xFF` (`>>0`) | MIU Market | `0x00` = US / EU, `0x01` = CA / GB, `0x02` = ME, `0x03` = AU, `0x04` = PA, `0x05` = LA | `0x10:0x02` | No |
| **`0x08`** | `1` | `0` | `0xFF` (`>>0`) | MIU Market | `0x00` = EU / US, `0x01` = GB / CA, `0x02` = ME, `0x03` = AU, `0x04` = PA, `0x05` = LA | `0x10:0x02` | No |
| **`0x0D`** | `17` | `15` | `0xC0` (`>>6`) | MIU Market | `0x00` = EU / US, `0x40` = GB / CA, `0x80` = ME, `0xC0` = AU | `0x10:0x02` | No |
| **`0x02`** | `3` | `2` | `0x7F` (`>>0`) | MIU Park Heater | `0x00` = With, `0x01` = Without | `0x10:0x02` | No |
| **`0x02`** | `3` | `0` | `0x40` (`>>6`) | MIU Telephone | `0x00` = Prepared without Microphone, `0x40` = Prepared with Microphone | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x80` (`>>7`) | MIU Telephone | `0x00` = Prepared without Microphone / OnStar, `0x80` = Prepared with Microphone | `0x10:0x02` | No |
| **`0x04`** | `7` | `0` | `0x0F` (`>>0`) | MIU Country setting | `0x00` = South Africa / Irland / United States of America, `0x01` = China / Malta, `0x02` = Korea / England, `0x03` = Taiwan, `0x04` = Cyprus, `0x05` = Greece (+10 more) | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x08` (`>>3`) | MIU Model Series | `0x00` = Linear / Turbo X, `0x08` = Vector | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x02` (`>>1`) | MIU Model Series | `0x00` = Linear / Turbo X, `0x02` = Vector | `0x10:0x02` | No |
| **`0x02`** | `3` | `2` | `0x80` (`>>7`) | MIU Model Year | `0x00` = 2007, `0x80` = 2008 | `0x10:0x02` | No |
| **`0x05`** | `2` | `0` | `0x01` (`>>0`) | MIU Model Year | `0x00` = 2007, `0x01` = 2008 | `0x10:0x02` | No |
| **`0x0D`** | `17` | `0` | `0x08` (`>>3`) | MIU Model Year | `0x00` = 2007, `0x08` = 2008 | `0x10:0x02` | No |
| **`0x02`** | `3` | `1` | `0x08` (`>>3`) | MIU Independence Edition | `0x00` = Yes, `0x08` = No | `0x10:0x02` | No |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 8. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite (27 public repositories):

| Repository | Target Module / Specification | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | Master Vehicle Network & Diagnostic Guide | P + I + O + HPD | Topology, Tech 2 / CANdi architecture, GMLAN timing, `$27` flow & full CAN signal matrix |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `0x310` customization, `0x535` fuel & Virtual O-Bus coexistence |
| **[`openSID`](https://github.com/jbsanderson92/openSID)** | Saab Information Display (`SID` / `SID-HPD`) | I-Bus + HPD | Pre-MOST `0x241` I-Bus SID & `115.2 kbps` differential UART `SID-HPD` display protocol |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P/I gateway, `M16C` 3-bank CRC, `93LC66A` NVM architecture, SAS `0x130` & stalks |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 Engine Control Module (`55569581`) | P-Bus | Dual-`MC68332` T8 telemetry, `0x301` boost, `$23` SRAM / Mode `$01` polling & `$AE` CPIDs |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` / `AF40` TCM (`55560822 AA`) | P-Bus | `SH7055` 512 KB map, `0x070000` shift/TCC calibration spec, `0x020B60` checksum & Module-03 flash |
| **[`openTCS`](https://github.com/jbsanderson92/openTCS)** | ABS / TCS / ESP Stability Module (`0x243`) | P-Bus | `0x280` wheel speeds, `0x380`/`0x091` brake/ESP telemetry & `0x210`/`0x310` ESP-OFF handshake |
| **[`openEHPS`](https://github.com/jbsanderson92/openEHPS)** | Electro-Hydraulic Power Steering (`0x244`) | P-Bus | Vehicle-speed & steering-angle pump current/RPM regulation & 15 `$1A` DIDs |
| **[`openAHL`](https://github.com/jbsanderson92/openAHL)** | Automatic Headlamp Leveling / AFL (`0x249`) | P-Bus | Bi-Xenon axle height & steering swivel telemetry, `CPID 0x01` (`0x0102` release) & `$3B` coding |
| **[`openRDCM`](https://github.com/jbsanderson92/openRDCM)** | Haldex XWD Rear Diff & `SCM` (`0x24F` / `0x7E3`) | P-Bus | XWD clutch / eLSD hydraulic pressure telemetry, 17+17 `$1A` DIDs & `$3B` coding |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I + P | Exterior lamps `0x300`, blink master `0x211`, RTC `0x520`, active-low `0xFF` `$AE` release & 20 `$3B` |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | *(This repository)* Cluster gauges, odometer `0x450`, `0x535` `2.6 mL/tick` fuel integration, 8 `$AE` & 67 `$3B` |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lamps `0x370`, 4-stage `78K0` output pipeline, 20 `$AE` (`$AE F0` reset) & 13 `$3B` |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake `0x380`, `PROFET` PWM banks, 22 `$AE` (`$AE F0` reset) & 4 `$3B` |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | `0x310` `DLC=7` getters, auto heated-seat engine (`0x070` SRS), `0x400`/`0x545` & 63-entry `$AE` table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master window/mirror/lock arbitration `0x320`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger window/curb-mirror/lock status `0x330`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openRDM`](https://github.com/jbsanderson92/openRDM)** | Rear Left & Right Door Modules (`0x24A` / `0x24B`) | I-Bus | `RLDM` (`0x340`) & `RRDM` (`0x350`) anti-pinch window/lock nodes, 31/30 DIDs & 6 `$AE` CPIDs |
| **[`openDSM`](https://github.com/jbsanderson92/openDSM)** | Driver & Passenger Seat Modules (`0x244` / `0x25A`) | I-Bus | Memory/power seat hall positioning, `AC3=0x20` 2-byte `$34` SPS quirk & 10 `$AE` motor CPIDs |
| **[`openSPA`](https://github.com/jbsanderson92/openSPA)** | Saab Parking Assistance (`12782474 AA`) | I-Bus | HCS12 `rd34_size=0`/`td36_sub=0x00` GBF stream, `0x500`/`0x183` distance/chime & `$AE` actuators |
| **[`openACM`](https://github.com/jbsanderson92/openACM)** | Airbag / Sensing & Diagnostic Module (`0x257`) | I-Bus | `0x070` SRS telltale & `b0[5]` passenger occupancy, 36 squib/sensor DIDs & 52 `$3B` `THALIS` configs |
| **[`openSRM`](https://github.com/jbsanderson92/openSRM)** | Sunroof Module (`12755983 EA`, `0x24D`) | I-Bus | `0x470` roof position/comfort-close broadcast, 28 `$1A` DIDs, 5 `$AE` CPIDs & HCS12 SPS map |
| **[`openSTC`](https://github.com/jbsanderson92/openSTC)** | Convertible Soft-Top Controller (`0x24E`) | I-Bus | Hydraulic pump/tonneau/bow latch state machine, 20 `$1A` DIDs, 2 `$AE` CPIDs & 7 `$3B` configs |
| **[`openTPMM`](https://github.com/jbsanderson92/openTPMM)** | Tire Pressure Monitoring Module (`0x25F`) | I-Bus | `0x530` 4-corner RF sensor ID/pressure/temp/battery telemetry, 24 `$1A` DIDs & 9 `$3B` placard configs |
| **[`openSLM`](https://github.com/jbsanderson92/openSLM)** | Shift Lock / Selector Lever Module (`0x25C`) | I-Bus | `0x230` PRNDM & Sentronic `M`/`+`/`-` gate broadcast, key/shift-lock solenoids & 2 `$AE` CPIDs |
| **[`openEHU`](https://github.com/jbsanderson92/openEHU)** | Entertainment Head Unit & Telematics (`0x258`+) | I-Bus + O-Bus | MY07+ `EHU` (`0x258`), `UHP` (`0x259`), `SDAR` (`0x253`), `OnStar` (`0x24D`/`0x25D`) & MOST coexistence |
| **[`openAHM`](https://github.com/jbsanderson92/openAHM)** | Additional / Parking Heater Module (`0x25E`) | I-Bus | Fuel-fired combustion fan/glow-pin/metering-pump/coolant-pump telemetry, ACC wake & 15 `$1A` DIDs |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 9. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **License:** Released under the **[MIT License](LICENSE)** — free to use, study, modify, and redistribute with attribution.
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, seed-to-key algorithms, and immobilizer access-control secrets are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `TIS2000`, `GlobalTIS`, `Trionic`, `Aisin`, `Haldex`, `Valeo`, `Delphi`, `Bosch`, `Lear`, `Continental`, `Hella`, `Webasto`, `Eberspächer`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/restraint/brake regulations, and off-road or bench validation before operation. Comply with all applicable odometer disclosure and motor-vehicle safety regulations.
