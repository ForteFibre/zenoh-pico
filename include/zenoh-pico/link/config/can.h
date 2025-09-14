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

#ifndef ZENOH_PICO_LINK_CONFIG_CAN_H
#define ZENOH_PICO_LINK_CONFIG_CAN_H

#include "zenoh-pico/collections/intmap.h"
#include "zenoh-pico/collections/string.h"
#include "zenoh-pico/config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAN_CONFIG_ARGC 2

#define CAN_CONFIG_IFACE_KEY 0x01
#define CAN_CONFIG_IFACE_STR "iface"
#define CAN_CONFIG_CANFD_KEY 0x02
#define CAN_CONFIG_CANFD_STR "canfd"

#if Z_FEATURE_LINK_CAN == 1
#define CAN_CONFIG_MAPPING_BUILD                 \
    _z_str_intmapping_t args[CAN_CONFIG_ARGC];   \
    args[0]._key = CAN_CONFIG_IFACE_KEY;         \
    args[0]._str = (char *)CAN_CONFIG_IFACE_STR; \
    args[1]._key = CAN_CONFIG_CANFD_KEY;         \
    args[1]._str = (char *)CAN_CONFIG_CANFD_STR;

size_t _z_can_config_strlen(const _z_str_intmap_t *s);

void _z_can_config_onto_str(char *dst, size_t dst_len, const _z_str_intmap_t *s);
char *_z_can_config_to_str(const _z_str_intmap_t *s);

z_result_t _z_can_config_from_str(_z_str_intmap_t *strint, const char *s);
z_result_t _z_can_config_from_strn(_z_str_intmap_t *strint, const char *s, size_t n);
#endif

#ifdef __cplusplus
}
#endif

#endif /* ZENOH_PICO_LINK_CONFIG_CAN_H */
