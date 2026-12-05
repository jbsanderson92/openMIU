# openMIU — 2003–2006 Saab 9-3 (9440) MIU Master Protocol & Replacement Specification

> [!CAUTION]
> **Disclaimer:** This software is provided "as is", without warranty of any kind. I am not responsible for any damage, data loss, or other consequences resulting from your use of this project. Use at your own risk.

## Support

If you find this project useful and want to fuel more 3AM AI slop builds, consider [buying me a coffee / donating via PayPal](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD).

---

Open-source technical specification for replicating the **Main Instrument Unit (MIU)** on 2003–2006 Saab 9-3 (9440 / Trionic 8) vehicles. Reverse-engineered from factory GlobalTIS firmware (`12763132 AA`, `MC9S12DG128`) and live vehicle bus captures, this document defines everything required to build a hardware-agnostic **openMIU**—whether as a custom digital dash, a racing telemetry controller, or a clean-room replacement cluster—while keeping Trionic 8 (T8), CIM, BCM, REC, and ICM2 completely happy.

Ideally useful if you would like to use a custom or newer generation 9-3 (2007-2011) cluster in an older(better) generation car.

---

## 1. System & Bus Architecture

The factory MIU is a **Single-Wire CAN (I-Bus) only** module. It has no physical connection to the 500 kbps P-Bus; instead, the Column Integration Module (CIM) acts as a gateway, bridging powertrain telemetry from Trionic 8 (T8) onto I-Bus.

| Bus | Standard | Baud Rate | Role in an openMIU Replacement |
| :--- | :--- | :--- | :--- |
| **I-Bus (Required)** | GMLAN Single-Wire CAN (SWCAN + HVWU) | `33.333 kbps` | **Mandatory MIU Emulation:** Network management (`0x623`), security/marriage (`0x043`), diagnostics (`0x24C` $\rightarrow$ `0x64C`/`0x54C`), sleep compliance (`0x060`), and body/lighting/indicator inputs. |
| **P-Bus (Optional)** | High-Speed CAN (ISO 11898) | `500 kbps` | **Direct Racing Telemetry:** Listen-only tap into Trionic 8 (T8), TCM, and ESP for 10–20 ms RPM, wheel speed, boost/MAP, throttle, and gear updates without CIM bridge latency. |

> **Trionic 8 (T8) Compatibility:** T8 does not communicate directly with the MIU on P-Bus. Keeping T8 and the rest of the vehicle happy requires maintaining CIM's expectations on **I-Bus** (valid `0x623` heartbeat, valid `0x043` security response, and clean bus-sleep compliance).

---

## 2. MIU Transmit (`TX`) Protocol Matrix (I-Bus, `33.333 kbps`)

To keep CIM, BCM, ICM2, and Tech 2 satisfied with zero missing-node DTCs (`U2107`), an openMIU must implement these transmit frames:

| CAN ID | DLC | Period / Trigger | Role |
| :--- | :---: | :--- | :--- |
| **`0x623`** | 8 | `3000 ms` (while awake) | **GMLAN Virtual Network Management (`VNMF`)** — MIU Node `0x03` heartbeat. |
| **`0x043`** | 8 | Event (on `0x040`) | **Immobilizer / Marriage Security Response** to CIM's `0x040` challenge. |
| **`0x64C`** | 8 | Event (on `0x24C`) | **GMLAN Physical Diagnostic Response (USDT / ISO-TP)** for Tech 2 & SPS. |
| **`0x54C`** | 5–8 | Event (on `0x24C` `0xA9`) | **GMLAN Diagnostic Data Stream (UUDT)** for DTC reporting and DPIDs. |
| **`0x100`** | 0 | Event (Wake only) | **SWCAN High-Voltage Wake-Up (`HVWU`)** empty frame (only needed if openMIU initiates bus wake). |

---

## 3. MIU Receive (`RX`) Protocol Matrix (I-Bus, `33.333 kbps`)

An openMIU consumes these I-Bus frames to manage power state, security, gauges, indicators, and warning displays:

| CAN ID | DLC | Source | Role & Decoded Signals |
| :--- | :---: | :--- | :--- |
| **`0x040`** | 8 | CIM | **Security / Marriage Challenge:** Triggers MIU response on `0x043`. |
| **`0x060`** | 3 | CIM | **Master Ignition & Battery:** `b0:b1` = `00 00` Off/Sleep, `40 00` Key-In, `00 20` Lock/Acc, `00 60` On, `00 A0` Run/Crank; `b2` = battery voltage. |
| **`0x091`** | 4 | ABS / ESP | Brake switch active (`b1 & 0x80`), ABS/EBD fault lamps (`b0 & 0x0C`, `b1 & 0x13`). |
| **`0x101`** | 8 | Tester / CIM | Functional GMLAN diagnostic broadcast (`0x28` DisableNormalComm, `0x3E` TesterPresent, `0x20` ReturnToNormal). |
| **`0x108`** | 6 | CIM (from T8) | **Bridged Powertrain:** Engine running (`b0 & 0x01`), RPM (`b1:b2` BE), Vehicle Speed (`b3:b4` BE, $\text{km/h} \times 10$), Check Engine / MIL (`b5 & 0x01`). |
| **`0x140`** | 5 | CIM / T8 | Ignition / cranking status and alternator/charging fault flags. |
| **`0x170`** | 3 | CIM (from T8) | Coolant temperature (`b1 = T_C + 40`), service interval flags. |
| **`0x180`** | 5 | CIM (from T8) | Transmission / drivetrain status and turbo boost/load scaling. |
| **`0x210`** | 8 | CIM | ESP/TCS indicator flags (`b0[6:5]`), steering-wheel controls, LHD/RHD flag (`b5[7]`). |
| **`0x211`** | 4 | CIM / BCM | **Turn-Signal Blink Phase:** `b2 = 0xA8` Left, `0x54` Right, `0xFC` Hazards, `0x00` Off; `b3` = blink half-period (`(b3 >> 1) * 10 ms`). |
| **`0x230`** | 1 | TCM / CIM | Automatic transmission gear indicator (`b0[6:4]` = `P/R/N/D/M`). |
| **`0x24C`** | 8 | Tester | **MIU Physical Diagnostic Request (ISO-TP)** — Tech 2 & SPS entry point. |
| **`0x290`** | 5 | CIM | Turn-signal stalk state (`b4 & 0x40` Left, `b4 & 0x80` Right) and wiper status. |
| **`0x300`** | 2 | BCM / UEC | Exterior lighting (`b1 = 0x10` Low Beam, `0x20` High Beam, `0x00` Off). |
| **`0x310`** | 8 | ICM2 | ESP OFF button (`b1 & 0x01`), Service Reset request (`b0 & 0x01`), unit preferences (`b0[5:4]`). |
| **`0x370`** | 3 | BCM / REC | Parking/Headlights ON (`b1 & 0x80`), Reverse (`b0 & 0x08`), Front Fog (`b1 & 0x04`), Rear Fog (`b1 & 0x02`). |
| **`0x380`** | 6 | BCM | Brake / handbrake warning (`b0 & 0x20`) and bulb-out status. |
| **`0x460`** | 5 | ICM2 | **Illumination & Night Panel:** `b0 & 0x40` = Night Panel ON, `b1` = Cluster brightness, `b2` = Switch brightness, `b3` = Ambient light, `b4` = LCD brightness. |
| **`0x490`** | 2 | BCM | Door / trunk / hood ajar states (5 bits across `b0:b1`). |
| **`0x520`** | 6 | BCM | Master vehicle clock & date (`b0`=Yr+2000, `b1`=Mo, `b2`=Day, `b3`=Hr, `b4`=Min, `b5[6:0]`=Sec). |
| **`0x530`** | 7 | TPMS | 4-corner tire pressure warning states. |
| **`0x535`** | 3 | REC / BCM | Fuel tank level (`b1`: `0x00` = Empty, `0xFF` = Full). |

---

## 4. Behavioral Specification: Keeping the Car Happy

### 4.1 Power State, VNMF (`0x623`) & Sleep Compliance
* **Wake:** When `0x060` transitions away from `00 00`, send an initial `0x623` VNMF frame (`01 00 00 00 00 00 00 00`), then transmit `00 00 00 00 00 00 00 00` every **3000 ms**.
* **Sleep (Critical for Battery Life):** When `0x060` returns to `00 00` (or disappears for $>5\text{ s}$), **immediately stop transmitting `0x623` and all other frames**, and place the I-Bus interface into sleep mode. If `0x623` continues transmitting with the key out, I-Bus will never enter its 8-second sleep timeout and will drain the vehicle battery.

### 4.2 Immobilizer / Security Handshake (`0x040` $\rightarrow$ `0x043`)
During key-on, CIM broadcasts an 8-byte security challenge on `0x040`. Married I-Bus modules respond on their assigned node ID (`0x041`, **`0x043` for MIU**, `0x044`, `0x045` for ICM2).
* **Cloning / Pairing Without Tech 2:** Log one key-on cycle on I-Bus with the factory married MIU installed. Record the incoming `0x040` challenge and the stock MIU's 8-byte reply on `0x043`. Store that response in non-volatile memory and transmit it on `0x043` within ~50 ms whenever `0x040` is received.
* **Tech 2 `Add` (Marry) / `Remove` (Unmarry):**
  * Listen on **`0x24C`** (ISO-TP) and respond on **`0x64C`** (USDT) / **`0x54C`** (UUDT).
  * Support GMLAN services `0x10` (InitiateDiagnostic), `0x3E` (TesterPresent), `0x27` (SecurityAccess Seed/Key), `0x1A`/`0x3B` (Read/Write VIN & marriage DIDs), `0xA9` (ReadDTC), `0x04` (ClearDTC), and `0x20` (ReturnToNormal).
  * On `Remove` (Unmarry) or a `0x040` divorce command (`b0 == 0x03`), clear the stored marriage flag and secret codes in NVM so the unit returns to delivery state.

### 4.3 Tech 2 Diagnostics & Zero-DTC Reporting (`0x24C` $\rightarrow$ `0x64C` / `0x54C`)
* **Transport:** Standard ISO 15765-2 (ISO-TP) over I-Bus (`0x24C` RX, `0x64C` TX). Session times out after ~5 seconds without `0x3E` (TesterPresent).
* **DTC Stream (`0xA9` $\rightarrow$ `0x54C`):** To report a healthy, fault-free cluster to Tech 2, respond to `0xA9` with the 5-byte UUDT end-of-list terminator on `0x54C`:
  ```text
  0x54C [5]: 81 00 00 00 7E
  ```
* **Direct Gauge/Lamp Test (`0xAE` DeviceControl):** Supporting `0xAE` on `0x24C` allows Tech 2 (or an external tool) to command needle sweeps and telltale tests directly.

### 4.4 Electrical & Harness Considerations
Before permanently removing the factory MIU from a vehicle, verify two physical circuits:
1. **Alternator Exciter (`D+` / `L`):** Confirm charging voltage (~14.2V) with the stock MIU unplugged. If the alternator does not self-excite (~12.4V), add a `470Ω` 1W pull-up resistor from Ignition `+12V` to the exciter line.
2. **Hardwired Inputs:** Check whether the parking brake switch or brake fluid level switch is wired directly to the MIU connector on your model year, and route any direct-to-ground switches to local digital inputs on your replacement controller.

---

## 5. Factory MIU Firmware Reference (`12763132 AA`)

Verified from GlobalTIS **`01_MOD2552_12763132AA.gbf`** (MY06 latest revision; supersedes `12759341 AA`):

* **MCU:** Freescale `MC9S12DG128` (`HCS-12`, Big-Endian, 128 KB banked flash via `PPAGE`)
* **SPS Flash Driver:** `02_MOD1872_12806076.gbf` (Type `0x0002`, loads to `0x3000`, `1,654` bytes)
* **GBF `TransferData` Chunk Stride:** **`248` bytes (`0xF8`)** *(Note: ICM2 uses `0xF0` / 240 bytes; MIU uses `0xF8` / 248 bytes)*

| Flash Block | Address Range | Length | Contents |
| :--- | :--- | :--- | :--- |
| **Block 0** | `0x00004000`–`0x00005F63` | 8,035 B | Unpaged flash: Stepper microstep sine/PWM table (`0x5040`–`0x50FC`), LCD bitmap font (`0x5140`–`0x5280`) |
| **Block 1** | `0x0000C000`–`0x0000C31C` | 796 B | Application entry (`_start` at `0xC000`) + MSCAN0 ISR trampolines (`0xC308`–`0xC31C`) |
| **Block 2–4** | `0x00388000`–`0x003AB9B2` | ~46.9 KB | Banked application code (`PPAGE 0x38`–`0x3A`) |
| **Block 5** | `0x003B8000`–`0x003BB82B` | 14,379 B | **MSCAN0 I-Bus CAN Driver** (Wake/Err/RX/TX ISRs at `0x3B9756`–`0x3B98C0`; `0x623` VNMF at `0x3BB135`) |
| **Block 6** | `0x003C8000`–`0x003CB8F8` | 14,584 B | Banked diagnostics (`0x24C` / `0x54C` handlers) |
| **Block 7** | `0x003FDE40`–`0x003FDF00` | 192 B | Relocated interrupt vector jump table + application-valid marker (`0xAA`) |

---

## 6. Platform-Agnostic C99 Reference Implementation (`openmiu.h`)

Drop this clean-room state machine into any microcontroller, RTOS, or Linux/SocketCAN target. Implement the two platform hooks (`openmiu_ibus_tx` and `openmiu_ibus_sleep`) for your CAN driver.

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    /* Bus & Security State */
    bool     bus_awake;
    bool     married;
    uint8_t  sec_043_resp[8];   /* Recorded/married 0x043 reply payload */
    uint32_t last_060_rx_ms;
    uint32_t last_vnmf_tx_ms;

    /* Live Vehicle Telemetry (for custom gauges / screen) */
    uint16_t rpm;
    uint16_t speed_kmh_x10;
    int16_t  coolant_c;
    uint8_t  fuel_raw;          /* 0x00..0xFF */
    uint8_t  dimmer_cluster;    /* 0x00..0xFF */
    uint8_t  dimmer_lcd;        /* 0x00..0xFF */
    bool     night_panel;
    bool     turn_left;
    bool     turn_right;
    bool     high_beam;
    bool     warn_cel;
    bool     warn_abs;
    bool     warn_esp;
    bool     warn_brake;
} openmiu_t;

/* Platform hooks to implement for your CAN interface */
extern void openmiu_ibus_tx(uint16_t can_id, const uint8_t *data, uint8_t dlc);
extern void openmiu_ibus_sleep(bool enter_sleep);

static inline void openmiu_init(openmiu_t *m, bool married, const uint8_t sec_043[8]) {
    memset(m, 0, sizeof(*m));
    m->married        = married;
    m->dimmer_cluster = 0xFFu;
    m->dimmer_lcd     = 0xFFu;
    if (sec_043) {
        memcpy(m->sec_043_resp, sec_043, 8);
    }
}

/* Handle Tech 2 / GMLAN Single-Frame Diagnostics on 0x24C -> 0x64C / 0x54C */
static inline void openmiu_handle_0x24c(openmiu_t *m, const uint8_t d[8], uint8_t dlc) {
    if (dlc < 2u || (d[0] & 0xF0u) != 0x00u) {
        return; /* Only Single Frames shown; extend with ISO-TP for multi-frame */
    }
    uint8_t sid = d[1];
    uint8_t resp[8] = {0};

    if (sid == 0xA9u) {
        /* ReadDiagnosticInformation -> 0x54C UUDT: 0 DTCs */
        const uint8_t no_dtcs[5] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu };
        openmiu_ibus_tx(0x54Cu, no_dtcs, 5u);
        return;
    }

    switch (sid) {
        case 0x3Eu: resp[0] = 0x01u; resp[1] = 0x7Eu; break; /* TesterPresent */
        case 0x10u: resp[0] = 0x01u; resp[1] = 0x50u; break; /* InitiateDiagnostic */
        case 0x20u: resp[0] = 0x01u; resp[1] = 0x60u; break; /* ReturnToNormal */
        case 0x04u: resp[0] = 0x01u; resp[1] = 0x44u; break; /* ClearDTC */
        case 0x28u: resp[0] = 0x01u; resp[1] = 0x68u; break; /* DisableNormalComm */
        default:
            resp[0] = 0x03u; resp[1] = 0x7Fu; resp[2] = sid; resp[3] = 0x11u;
            break;
    }
    openmiu_ibus_tx(0x64Cu, resp, 8u);
    (void)m;
}

/* Call on every received I-Bus (33.333 kbps) frame */
static inline void openmiu_on_ibus_rx(openmiu_t *m, uint16_t id,
                                      const uint8_t *d, uint8_t dlc,
                                      uint32_t now_ms) {
    switch (id) {
        case 0x060u:
            if (dlc >= 2u) {
                m->last_060_rx_ms = now_ms;
                bool awake = (d[0] != 0x00u || d[1] != 0x00u);
                if (awake && !m->bus_awake) {
                    m->bus_awake = true;
                    openmiu_ibus_sleep(false);
                    const uint8_t vnmf_init[8] = { 0x01u, 0, 0, 0, 0, 0, 0, 0 };
                    openmiu_ibus_tx(0x623u, vnmf_init, 8u);
                    m->last_vnmf_tx_ms = now_ms;
                } else if (!awake && m->bus_awake) {
                    m->bus_awake = false;
                    openmiu_ibus_sleep(true);
                }
            }
            break;

        case 0x040u:
            if (dlc >= 6u && m->bus_awake) {
                if (d[0] == 0x03u) {
                    /* Divorce / unmarry command */
                    m->married = false;
                    memset(m->sec_043_resp, 0, 8);
                } else if (m->married) {
                    openmiu_ibus_tx(0x043u, m->sec_043_resp, 8u);
                }
            }
            break;

        case 0x108u:
            if (dlc >= 6u) {
                m->rpm           = (uint16_t)((d[1] << 8) | d[2]);
                m->speed_kmh_x10 = (uint16_t)((d[3] << 8) | d[4]);
                m->warn_cel      = (d[5] & 0x01u) != 0u;
            }
            break;

        case 0x170u:
            if (dlc >= 2u) m->coolant_c = (int16_t)d[1] - 40;
            break;

        case 0x211u:
            if (dlc >= 3u) {
                m->turn_left  = (d[2] == 0xA8u || d[2] == 0xFCu);
                m->turn_right = (d[2] == 0x54u || d[2] == 0xFCu);
            }
            break;

        case 0x300u:
            if (dlc >= 2u) m->high_beam = (d[1] == 0x20u);
            break;

        case 0x380u:
            if (dlc >= 1u) m->warn_brake = (d[0] & 0x20u) != 0u;
            break;

        case 0x091u:
            if (dlc >= 1u) m->warn_abs = (d[0] & 0x0Cu) != 0u;
            break;

        case 0x210u:
            if (dlc >= 1u) m->warn_esp = ((d[0] >> 5) & 0x03u) != 0u;
            break;

        case 0x460u:
            if (dlc >= 5u) {
                m->night_panel    = (d[0] & 0x40u) != 0u;
                m->dimmer_cluster = d[1];
                m->dimmer_lcd     = d[4];
            }
            break;

        case 0x535u:
            if (dlc >= 2u) m->fuel_raw = d[1];
            break;

        case 0x24Cu:
            openmiu_handle_0x24c(m, d, dlc);
            break;

        default:
            break;
    }
}

/* Call periodically from your main loop */
static inline void openmiu_tick(openmiu_t *m, uint32_t now_ms) {
    if (!m->bus_awake) return;

    /* Safety timeout: if 0x060 disappears for >5 s, allow I-Bus to sleep */
    if ((now_ms - m->last_060_rx_ms) > 5000u) {
        m->bus_awake = false;
        openmiu_ibus_sleep(true);
        return;
    }

    /* Periodic MIU VNMF keep-alive (0x623) every 3000 ms */
    if ((now_ms - m->last_vnmf_tx_ms) >= 3000u) {
        const uint8_t vnmf_cont[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
        openmiu_ibus_tx(0x623u, vnmf_cont, 8u);
        m->last_vnmf_tx_ms = now_ms;
    }
}
```