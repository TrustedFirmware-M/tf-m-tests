/*
 * Copyright (c) 2021-2026, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <stdint.h>
#include "client_api_test_service.h"

#include "client_api_test_defs.h"
#include "psa/error.h"
#include "psa/service.h"

psa_status_t client_api_test_rot_srv(const psa_msg_t *msg)
{
    int i;
    uint32_t in_data;
    uint32_t out_data = CLIENT_API_TEST_OUTPUT_DATA;

    for (i = 0; i < PSA_MAX_IOVEC; i++) {
        if (msg->in_size[i] != 0) {
            if (psa_read(msg->handle, i, &in_data, sizeof(in_data))
                    != sizeof(in_data)) {
                return CLIENT_API_TEST_ERROR_FAIL;
            }

            if (in_data != CLIENT_API_TEST_INPUT_DATA) {
                return CLIENT_API_TEST_ERROR_FAIL;
            }
        }

        if (msg->out_size[i] != 0) {
            psa_write(msg->handle, i, &out_data, sizeof(out_data));
        }
    }

    return PSA_SUCCESS;
}

psa_status_t client_api_test_iovec_srv(const psa_msg_t *msg)
{
    const uint32_t expected = CLIENT_API_TEST_INPUT_DATA;
    const uint32_t output = CLIENT_API_TEST_OUTPUT_DATA;
    const uint8_t *expected_bytes = (const uint8_t *)&expected;
    const uint8_t *output_bytes = (const uint8_t *)&output;
    size_t in_size = sizeof(expected), out_size = sizeof(output);
    uint8_t input[sizeof(expected)];
    uint8_t sentinel;
    size_t i;

    if (msg->type == CLIENT_API_TEST_TYPE_EMPTY_IN ||
        msg->type == CLIENT_API_TEST_TYPE_EMPTY_BOTH) {
        in_size = 0;
    }
    if (msg->type == CLIENT_API_TEST_TYPE_EMPTY_OUT ||
        msg->type == CLIENT_API_TEST_TYPE_EMPTY_BOTH) {
        out_size = 0;
    }

    for (i = 0; i < PSA_MAX_IOVEC; i++) {
        /* These requests provide at most two vectors in each direction. */
        if (msg->in_size[i] != (i < 2 ? in_size : 0) ||
            msg->out_size[i] != (i < 2 ? out_size : 0)) {
            return CLIENT_API_TEST_ERROR_FAIL;
        }
    }

    for (i = 0; i < 2; i++) {
        if (msg->in_size[i] != 0) {
            /* Read and skip must share the offset within this call. */
            if (psa_read(msg->handle, i, input, 1) != 1 ||
                psa_skip(msg->handle, i, 1) != 1 ||
                psa_read(msg->handle, i, &input[2], 2) != 2 ||
                input[0] != expected_bytes[0] ||
                input[2] != expected_bytes[2] ||
                input[3] != expected_bytes[3]) {
                return CLIENT_API_TEST_ERROR_FAIL;
            }
        }

        /* Both APIs must return zero for empty and exhausted inputs. */
        sentinel = 0xA5;
        if (psa_read(msg->handle, i, &sentinel, 1) != 0 ||
            sentinel != 0xA5 || psa_skip(msg->handle, i, 1) != 0) {
            return CLIENT_API_TEST_ERROR_FAIL;
        }

        if (msg->out_size[i] != 0) {
            /* Successive writes must append rather than overwrite. */
            psa_write(msg->handle, i, output_bytes, 2);
            psa_write(msg->handle, i, &output_bytes[2], 2);
        }

        /* Legal for empty, omitted and already-full output vectors. */
        psa_write(msg->handle, i, &output, 0);
    }

    return PSA_SUCCESS;
}
