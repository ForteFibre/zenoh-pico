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

#include "zenoh-pico/system/link/can.h"

#if Z_FEATURE_LINK_CAN == 1

#include <ifaddrs.h>
#include <net/if.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "zenoh-pico/collections/string.h"
#include "zenoh-pico/config.h"
#include "zenoh-pico/system/platform/unix.h"
#include "zenoh-pico/utils/logging.h"

#if !defined(__linux)
#error "CAN FD transport only supported on Linux systems"
#else
#include <linux/can.h>
#include <linux/can/raw.h>

z_result_t _z_create_can_interface(_z_can_socket_t *sock, const char *interface, bool canfd, uint8_t address) {
    z_result_t ret = _Z_RES_OK;

    _z_string_t iface_str = _z_string_alias_str(interface);
    _z_string_copy(&sock->_interface, &iface_str);
    sock->_canfd_enabled = canfd;
    sock->_address = address;

    return ret;
}

void _z_free_can_interface(_z_can_socket_t *sock) { _z_string_clear(&sock->_interface); }

z_result_t _z_open_can(_z_sys_net_socket_t *sock, const char *interface, bool canfd) {
    z_result_t ret = _Z_RES_OK;

    // Create CAN socket
    sock->_fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (sock->_fd == -1) {
        _Z_ERROR_LOG(_Z_ERR_GENERIC);
        return _Z_ERR_GENERIC;
    }

    // Enable CAN FD frames if requested
    if (canfd) {
        int enable_canfd = 1;
        if (setsockopt(sock->_fd, SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &enable_canfd, sizeof(enable_canfd)) < 0) {
            close(sock->_fd);
            _Z_ERROR_LOG(_Z_ERR_GENERIC);
            return _Z_ERR_GENERIC;
        }
    }

    // Get interface index
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, interface, sizeof(ifr.ifr_name) - 1);
    ifr.ifr_name[sizeof(ifr.ifr_name) - 1] = '\0';

    if (ioctl(sock->_fd, SIOCGIFINDEX, &ifr) < 0) {
        close(sock->_fd);
        _Z_ERROR_LOG(_Z_ERR_GENERIC);
        return _Z_ERR_GENERIC;
    }

    // Bind socket to CAN interface
    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(sock->_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sock->_fd);
        _Z_ERROR_LOG(_Z_ERR_GENERIC);
        ret = _Z_ERR_GENERIC;
    }

    return ret;
}

z_result_t _z_listen_can(_z_sys_net_socket_t *sock, const char *interface, bool canfd) {
    // For CAN, listen is the same as open since CAN is broadcast-based
    return _z_open_can(sock, interface, canfd);
}

void _z_close_can(_z_sys_net_socket_t *sock) {
    if (sock->_fd != -1) {
        close(sock->_fd);
        sock->_fd = -1;
    }
}

size_t _z_read_can(const _z_sys_net_socket_t sock, uint8_t *ptr, size_t len, uint32_t *can_id) {
    struct canfd_frame frame;
    ssize_t nbytes = read(sock._fd, &frame, sizeof(frame));

    if (nbytes < 0) {
        return SIZE_MAX;
    }

    size_t payload_len = 0;
    uint32_t recv_can_id = 0;

    if ((size_t)nbytes >= sizeof(struct can_frame) && frame.len <= CANFD_MAX_DLEN) {
        payload_len = (size_t)frame.len;
        recv_can_id = frame.can_id;
    } else {
        return SIZE_MAX; /* unexpected frame / invalid length */
    }

    if (payload_len > len) {
        return SIZE_MAX; /* caller buffer too small */
    }

    memcpy(ptr, frame.data, payload_len);

    if (can_id != NULL) {
        *can_id = recv_can_id;
    }

    return payload_len;
}

size_t _z_send_can(const _z_sys_net_socket_t sock, const uint8_t *ptr, size_t len, uint32_t can_id) {
    struct canfd_frame frame;
    memset(&frame, 0, sizeof(frame));
    frame.can_id = can_id;
    // Frame len field in struct canfd_frame is named "len" or "can_dlc" depending
    // on kernel headers; use the canonical "len" defined in our typedef above if available.
    if (len > CANFD_MAX_DLEN) {
        return SIZE_MAX;  // too large
    }
    frame.len = (uint8_t)len;
    memcpy(&frame.data, ptr, len);

    // The kernel expects the full `sizeof(struct canfd_frame)` when writing to a CAN FD enabled socket.
    ssize_t wb = write(sock._fd, &frame, sizeof(struct canfd_frame));
    if (wb < 0) {
        return SIZE_MAX;
    }

    return (size_t)len;
}

#endif  // defined(__linux)
#endif  // Z_FEATURE_LINK_CAN == 1
