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

#include "zenoh-pico/link/config/can.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "zenoh-pico/config.h"
#include "zenoh-pico/link/manager.h"
#include "zenoh-pico/system/link/can.h"
#include "zenoh-pico/utils/pointers.h"

#if Z_FEATURE_LINK_CAN == 1

static char *__z_parse_interface_segment_can_multicast(_z_string_t *address) {
    char *ret = NULL;

    const char *p_start = _z_string_data(address);
    const char *p_end = _z_cptr_char_offset(_z_string_data(address), (ptrdiff_t)_z_string_len(address));

    if (p_start == p_end) {
        return ret;
    }

    size_t len = _z_ptr_char_diff(p_end, p_start) + (size_t)1;
    ret = (char *)z_malloc(len);
    if (ret != NULL) {
        _z_str_n_copy(ret, p_start, len);
    }

    return ret;
}

z_result_t _z_endpoint_can_valid(_z_endpoint_t *endpoint) {
    z_result_t ret = _Z_RES_OK;

    _z_string_t can_str = _z_string_alias_str(CAN_SCHEMA);
    if (!_z_string_equals(&endpoint->_locator._protocol, &can_str)) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        ret = _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    if (ret == _Z_RES_OK) {
        char *s_interface = __z_parse_interface_segment_can_multicast(&endpoint->_locator._address);
        if (s_interface == NULL || strlen(s_interface) == 0) {
            _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
            ret = _Z_ERR_CONFIG_LOCATOR_INVALID;
        }
        if (s_interface != NULL) {
            z_free(s_interface);
        }
    }

    // CAN multicast requires interface specification in config
    const char *iface = _z_str_intmap_get(&endpoint->_config, CAN_CONFIG_IFACE_KEY);
    if (iface == NULL) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        ret = _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    return ret;
}

z_result_t _z_f_link_open_can_multicast(_z_link_t *zl) {
    z_result_t ret = _Z_RES_OK;

    char *s_interface = _z_str_intmap_get(&zl->_endpoint._config, CAN_CONFIG_IFACE_KEY);
    if (s_interface == NULL) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        return _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    // Check if CAN FD is enabled in config
    bool canfd_enabled = false;
    const char *canfd_str = _z_str_intmap_get(&zl->_endpoint._config, CAN_CONFIG_CANFD_KEY);
    if (canfd_str != NULL && strcmp(canfd_str, "true") == 0) {
        canfd_enabled = true;
    }

    ret = _z_open_can(&zl->_socket._can._sock, s_interface, canfd_enabled);

    return ret;
}

z_result_t _z_f_link_listen_can_multicast(_z_link_t *zl) {
    z_result_t ret = _Z_RES_OK;

    char *s_interface = _z_str_intmap_get(&zl->_endpoint._config, CAN_CONFIG_IFACE_KEY);
    if (s_interface == NULL) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        return _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    // Check if CAN FD is enabled in config
    bool canfd_enabled = false;
    char *canfd_str = _z_str_intmap_get(&zl->_endpoint._config, CAN_CONFIG_CANFD_KEY);
    if (canfd_str != NULL && strcmp(canfd_str, "true") == 0) {
        canfd_enabled = true;
    }

    ret = _z_listen_can(&zl->_socket._can._sock, s_interface, canfd_enabled);

    return ret;
}

void _z_f_link_close_can_multicast(_z_link_t *zl) { _z_close_can(&zl->_socket._can._sock); }

void _z_f_link_free_can_multicast(_z_link_t *zl) { _z_free_can_interface(&zl->_socket._can); }

size_t _z_f_link_write_can_multicast(const _z_link_t *zl, const uint8_t *ptr, size_t len, _z_sys_net_socket_t *socket) {
    _ZP_UNUSED(socket);
    uint32_t id = 0b000 << 8 | zl->_socket._can._address;
    return _z_send_can(zl->_socket._can._sock, ptr, len, id);
}

size_t _z_f_link_write_all_can_multicast(const _z_link_t *zl, const uint8_t *ptr, size_t len) {
    uint32_t id = 0b000 << 8 | zl->_socket._can._address;
    return _z_send_can(zl->_socket._can._sock, ptr, len, id);
}

size_t _z_f_link_read_can_multicast(const _z_link_t *zl, uint8_t *ptr, size_t len, _z_slice_t *addr) {
    uint32_t can_id = 0;
    size_t rb = _z_read_can(zl->_socket._can._sock, ptr, len, &can_id);
    if (addr != NULL) {
        /* reset any previous content */
        _z_slice_reset(addr);
        /* lower 8 bits of CAN ID are used as unique sender address */
        uint8_t sender = (uint8_t)(can_id & 0xFFu);
        if (_z_slice_init(addr, 1) == _Z_RES_OK) {
            ((uint8_t *)addr->start)[0] = sender;
        } else {
            /* allocation failed, leave addr as null */
            _z_slice_reset(addr);
        }
    }
    return rb;
}

size_t _z_f_link_read_exact_can_multicast(const _z_link_t *zl, uint8_t *ptr, size_t len, _z_slice_t *addr,
                                          _z_sys_net_socket_t *socket) {
    uint32_t can_id = 0;
    size_t rb;
    if (socket != NULL) {
        rb = _z_read_can(*socket, ptr, len, &can_id);
    } else {
        rb = _z_read_can(zl->_socket._can._sock, ptr, len, &can_id);
    }

    if (addr != NULL) {
        _z_slice_reset(addr);
        uint8_t sender = (uint8_t)(can_id & 0xFFu);
        if (_z_slice_init(addr, 1) == _Z_RES_OK) {
            ((uint8_t *)addr->start)[0] = sender;
        } else {
            _z_slice_reset(addr);
        }
    }

    return rb;
}

uint16_t _z_get_link_mtu_can_multicast(void) {
    // Maximum MTU for CAN FD
    return CANFD_MAX_DLEN;
}

z_result_t _z_new_link_can(_z_link_t *zl, _z_endpoint_t endpoint) {
    z_result_t ret = _Z_RES_OK;
    zl->_type = _Z_LINK_TYPE_CAN;
    zl->_cap._transport = Z_LINK_CAP_TRANSPORT_MULTICAST;
    zl->_cap._flow = Z_LINK_CAP_FLOW_DATAGRAM;
    zl->_cap._is_reliable = false;  // CAN is not guaranteed reliable

    zl->_mtu = _z_get_link_mtu_can_multicast();

    zl->_endpoint = endpoint;

    char *address = __z_parse_interface_segment_can_multicast(&endpoint._locator._address);
    if (address == NULL) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        return _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    char *s_interface = _z_str_intmap_get(&endpoint._config, CAN_CONFIG_IFACE_KEY);
    if (s_interface == NULL) {
        _Z_ERROR_LOG(_Z_ERR_CONFIG_LOCATOR_INVALID);
        return _Z_ERR_CONFIG_LOCATOR_INVALID;
    }

    // Check if CAN FD is enabled in config
    bool canfd_enabled = false;
    char *canfd_str = _z_str_intmap_get(&endpoint._config, CAN_CONFIG_CANFD_KEY);
    if (canfd_str != NULL && strcmp(canfd_str, "true") == 0) {
        canfd_enabled = true;
    }

    ret = _z_create_can_interface(&zl->_socket._can, s_interface, canfd_enabled, atoi(address));
    z_free(address);

    zl->_open_f = _z_f_link_open_can_multicast;
    zl->_listen_f = _z_f_link_listen_can_multicast;
    zl->_close_f = _z_f_link_close_can_multicast;
    zl->_free_f = _z_f_link_free_can_multicast;

    zl->_write_f = _z_f_link_write_can_multicast;
    zl->_write_all_f = _z_f_link_write_all_can_multicast;
    zl->_read_f = _z_f_link_read_can_multicast;
    zl->_read_exact_f = _z_f_link_read_exact_can_multicast;
    zl->_read_socket_f = _z_noop_link_read_socket;

    return ret;
}

#else
z_result_t _z_endpoint_can_valid(_z_endpoint_t *endpoint) {
    _ZP_UNUSED(endpoint);
    _Z_ERROR_RETURN(_Z_ERR_TRANSPORT_NOT_AVAILABLE);
}

z_result_t _z_new_link_can(_z_link_t *zl, _z_endpoint_t endpoint) {
    _ZP_UNUSED(zl);
    _ZP_UNUSED(endpoint);
    _Z_ERROR_RETURN(_Z_ERR_TRANSPORT_NOT_AVAILABLE);
}
#endif
