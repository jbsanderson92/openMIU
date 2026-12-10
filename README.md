# openMIU — 2003–2006 Saab 9-3 (9440) Main Instrument Unit Protocol & Specification

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

Open-source, clean-room technical specification for the **Main Instrument Unit (MIU)** on the **2003–2006 Saab 9-3 (9440)** (`SW Rev. 12763132 AA`, Freescale `MC9S12DG128`), documented from bench diagnostics and live vehicle bus captures. Defines every non-security I-Bus transmit and receive descriptor required to build a custom digital dash, retrofit a 2007–2011 cluster into an early 9440 chassis, or emulate a factory MIU with zero missing-node DTCs.

> [!CAUTION]
> **Safety & Hardware Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. Unplugging the factory MIU opens the I-Bus pass-through loop (`Pin 8 ↔ Pin 7`), halts odometer broadcasts (`0x450`), and on some model years removes alternator `D+`/`L` excitation pull-up. Verify charging voltage (`~14.2V`) and bus continuity before driving.

---

## Table of Contents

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
- [7. Saab 9-3 (9440) Open-Source Ecosystem](#7-saab-9-3-9440-open-source-ecosystem)
- [8. Support, Legal Notice & Disclaimer](#8-support-legal-notice--disclaimer)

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

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite:

| Repository | Target Module / Tool | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | **Master Vehicle Network & DIY Guide** | P + I + O + HPD | Topology, complete CAN ID directory & clean-room analysis / memory-map guide |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `SID-HPD` UART protocol & Virtual O-Bus emulation |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P↔I gateway, `SAS` (`0x130`), stalks (`0x290`/`0x2B0`/`0x2F0`) & ignition (`0x060`) |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 ECM (`55569581`) | P-Bus | Dual-`MC68332` architecture, powertrain telemetry & GMLAN diagnostics |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` TCM (`55560822 AA`) | P-Bus | `SH7055` CAN tables, Sentronic `+/-` shifting & manual-swap emulation |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I-Bus | Exterior lights (`0x300`), blink master (`0x211`), chimes (`0x490`) & RTC (`0x520`) |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | *(This repository)* Cluster gauges, odometer (`0x450`), telltales & `openmiu.h` reference |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lights (`0x370`), 4-stage `78K0` output pipeline & underhood relays |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake (`0x380`), `PROFET` PWM banks & `0xAE` CPID bitmaps |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | Climate requests (`0x400`) & 63-entry `0xAE` CPID table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master door switches (`0x320`), LHD/RHD adaptation & `CPID 0x01` window control |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger door (`0x330`), curb-tilt mirror & `CPID 0x01` window control |
| **[`Saab93miuPCemu`](https://github.com/jbsanderson92/Saab93miuPCemu)** | Standalone MIU Sim-Rig Controller | I-Bus | `ESP32-S3` + `TH8056` `SWCAN` bench wiring, Arduino `TWAI` & SimHub/Python |

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, and access-control protocols are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `Trionic`, `Aisin`, `Valeo`, `Delphi`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, `ESP32`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/odometer regulations, and off-road or bench validation before operation. Verify odometer regulations, warning indicators, and alternator charging before road use.
