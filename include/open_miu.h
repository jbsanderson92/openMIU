/*
 * open_miu.h — Clean-room Saab 9-3 (9440) C99 protocol reference header (openMIU)
 * Mapped out at 3 AM so these cars stay on the road. Every donation helps! 😂
 * Tip jar: https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_MIU_H
#define OPEN_MIU_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIU_IBUS_DIAG_RX_ID       0x246u
#define MIU_IBUS_DIAG_TX_ID       0x646u
#define MIU_IBUS_UUDT_TX_ID       0x546u
#define MIU_IBUS_ALIVE_ID         0x576u
#define MIU_IBUS_VNMF_ID          0x626u
#define MIU_IBUS_ODOMETER_450_ID  0x450u
#define MIU_IBUS_FUEL_535_ID      0x535u

#define MIU_SPS_CHUNK_BYTES       248u
#define MIU_SEC_ALGO_ID           0x0374u
#define MIU_FUEL_ML_PER_TICK      2.6f

static inline uint16_t miu_decode_535_fuel_ticks(const uint8_t d[8]) {
    return (uint16_t)(((uint16_t)d[1] << 8) | d[2]);
}

static inline uint8_t miu_decode_535_level_pct(const uint8_t d[8]) {
    return d[3];
}

static inline void miu_build_ae_cmd(uint8_t can_sf[8], uint8_t cpid, uint8_t ctrl) {
    memset(can_sf, 0, 8u);
    can_sf[0] = 0x03u;
    can_sf[1] = 0xAEu;
    can_sf[2] = cpid;
    can_sf[3] = ctrl;
}

#ifdef __cplusplus
}
#endif

#endif /* OPEN_MIU_H */
