//
// Copyright (c) 2024 ZettaScale Technology
//
// This program and the accompanying materials are made available under the
// terms of the Eclipse Public License 2.0 which is available at
// http://www.eclipse.org/legal/epl-2.0, or the Apache License, Version 2.0
// which is available at https://www.apache.org/licenses/LICENSE-2.0.
//
// SPDX-License-Identifier: EPL-2.0 OR Apache-2.0
//
// Contributors:
//   ZettaScale Zenoh Team, <zenoh@zettascale.tech>
//

#ifndef ZENOH_PICO_SYSTEM_LINK_CAN_H
#define ZENOH_PICO_SYSTEM_LINK_CAN_H

#include <stdint.h>

#include "zenoh-pico/collections/string.h"
#include "zenoh-pico/system/platform.h"

#ifdef __cplusplus
extern "C" {
#endif

#if Z_FEATURE_LINK_CAN == 1

#ifndef CAN_MAX_DLEN
#define CAN_MAX_DLEN 8
#endif

#ifndef CANFD_MAX_DLEN
#define CANFD_MAX_DLEN 64
#endif

#ifndef CAN_EFF_MASK
#define CAN_EFF_MASK 0x1FFFFFFFU
#endif

#ifndef CAN_RTR_FLAG
#define CAN_RTR_FLAG 0x40000000U
#endif

#ifndef CAN_ERR_FLAG
#define CAN_ERR_FLAG 0x20000000U
#endif

#ifndef CAN_EFF_FLAG
#define CAN_EFF_FLAG 0x80000000U
#endif

// CAN FD specific flags
#ifndef CANFD_BRS
#define CANFD_BRS 0x01 /* Bit Rate Switch */
#endif

#ifndef CANFD_ESI
#define CANFD_ESI 0x02 /* Error State Indicator */
#endif

typedef struct {
    uint32_t can_id; /* 32 bit CAN_ID + EFF/RTR/ERR flags */
    union {
        /* CAN frame payload length in byte (0 .. CAN_MAX_DLEN)
         * was previously named can_dlc so we need to carry that
         * name for legacy support
         */
        uint8_t can_dlc;
        uint8_t len;
    };
    uint8_t __pad;    /* padding */
    uint8_t __res0;   /* reserved / padding */
    uint8_t len8_dlc; /* optional DLC for 8 byte payload length (9 .. 15) */
    uint8_t data[CANFD_MAX_DLEN] __attribute__((aligned(8)));
} _z_canfd_frame_t;

typedef struct {
    _z_sys_net_socket_t _sock;
    _z_string_t _interface;
    bool _canfd_enabled;
    uint8_t _address;
} _z_can_socket_t;

z_result_t _z_create_can_interface(_z_can_socket_t *sock, const char *interface, bool canfd, uint8_t address);
void _z_free_can_interface(_z_can_socket_t *sock);

z_result_t _z_open_can(_z_sys_net_socket_t *sock, const char *interface, bool canfd);
z_result_t _z_listen_can(_z_sys_net_socket_t *sock, const char *interface, bool canfd);
void _z_close_can(_z_sys_net_socket_t *sock);
// Read from CAN socket and optionally return the received CAN id via can_id
// If can_id is NULL, caller isn't interested in the id
size_t _z_read_can(const _z_sys_net_socket_t sock, uint8_t *ptr, size_t len, uint32_t *can_id);
// Send on CAN socket using provided can_id (32-bit CAN ID with flags)
size_t _z_send_can(const _z_sys_net_socket_t sock, const uint8_t *ptr, size_t len, uint32_t can_id);

#endif

#ifdef __cplusplus
}
#endif

#endif /* ZENOH_PICO_SYSTEM_LINK_CAN_H */
