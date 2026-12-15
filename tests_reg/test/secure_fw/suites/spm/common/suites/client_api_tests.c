/*
 * Copyright (c) 2021-2026, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <stdbool.h>

#include "client_api_tests.h"
#include "client_api_test_defs.h"

#include "test_framework.h"
#include "psa/client.h"
#include "psa_manifest/sid.h"

void psa_framework_version_test(struct test_result_t *ret)
{
    uint32_t version;

    version = psa_framework_version();
    if (version != PSA_FRAMEWORK_VERSION) {
        TEST_FAIL("The version of the PSA Framework API is not valid!\r\n");
        return;
    }

    ret->val = TEST_PASSED;
}

static bool check_iovec_call(psa_handle_t handle, int32_t type,
                             size_t in_len, size_t out_len, bool null_bases,
                             struct test_result_t *ret)
{
    const uint32_t input[2] = {CLIENT_API_TEST_INPUT_DATA,
                              CLIENT_API_TEST_INPUT_DATA};
    uint32_t output[2] = {0, 0};
    psa_invec invec[2];
    psa_outvec outvec[2];
    size_t in_size = sizeof(input[0]), out_size = sizeof(output[0]);
    size_t i;
    psa_status_t status;

    if (type == CLIENT_API_TEST_TYPE_EMPTY_IN ||
        type == CLIENT_API_TEST_TYPE_EMPTY_BOTH) {
        in_size = 0;
    }
    if (type == CLIENT_API_TEST_TYPE_EMPTY_OUT ||
        type == CLIENT_API_TEST_TYPE_EMPTY_BOTH) {
        out_size = 0;
    }
    for (i = 0; i < IOVEC_LEN(invec); i++) {
        invec[i].base = null_bases && in_size == 0 ? NULL : &input[i];
        invec[i].len = in_size;
        outvec[i].base = null_bases && out_size == 0 ? NULL : &output[i];
        outvec[i].len = out_size;
    }

    status = psa_call(handle, type, in_len ? invec : NULL, in_len,
                      out_len ? outvec : NULL, out_len);
    if (status != PSA_SUCCESS) {
        TEST_FAIL("Vector request failed or service observed incorrect data/sizes");
        return false;
    }
    for (i = 0; i < IOVEC_LEN(outvec); i++) {
        if ((i < out_len && outvec[i].len != out_size) ||
            output[i] != (i < out_len && out_size != 0 ?
                          CLIENT_API_TEST_OUTPUT_DATA : 0)) {
            TEST_FAIL("Incorrect output length/data or empty output modified");
            return false;
        }
    }
    return true;
}

void empty_iovec_test(psa_handle_t handle, struct test_result_t *ret)
{
    static const struct {
        const char *name;
        int32_t type;
        size_t in_len;
        size_t out_len;
        bool null_bases;
    } cases[] = {
        {"Omitted output", CLIENT_API_TEST_TYPE_EMPTY_OUT, 2, 0, false},
        {"Omitted input", CLIENT_API_TEST_TYPE_EMPTY_IN, 0, 2, false},
        {"No vectors", CLIENT_API_TEST_TYPE_EMPTY_BOTH, 0, 0, false},
        {"Empty input", CLIENT_API_TEST_TYPE_EMPTY_IN, 2, 2, true},
        {"Empty output", CLIENT_API_TEST_TYPE_EMPTY_OUT, 2, 2, true},
        {"Empty vectors, NULL bases", CLIENT_API_TEST_TYPE_EMPTY_BOTH, 2, 2, true},
        {"Empty vectors, valid bases", CLIENT_API_TEST_TYPE_EMPTY_BOTH, 2, 2, false},
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        /* Leave nonzero read/write offsets before each empty-vector call. */
        if (!check_iovec_call(handle, CLIENT_API_TEST_TYPE_IOVEC,
                              2, 2, false, ret)) {
            return;
        }
        TEST_LOG("  %s\r\n", cases[i].name);
        if (!check_iovec_call(handle, cases[i].type, cases[i].in_len,
                              cases[i].out_len, cases[i].null_bases, ret)) {
            return;
        }
    }
    /* Empty requests must not affect the next ordinary transfer. */
    if (!check_iovec_call(handle, CLIENT_API_TEST_TYPE_IOVEC, 2, 2, false, ret)) {
        return;
    }
    ret->val = TEST_PASSED;
}

void psa_version_test(uint32_t sid, struct test_result_t *ret)
{
    uint32_t version;

    version = psa_version(sid);
    if (version == PSA_VERSION_NONE) {
        TEST_FAIL("RoT Service is not implemented or caller is not authorized" \
                  " to access it!\r\n");
        return;
    }

    ret->val = TEST_PASSED;
}

void request_rot_service_test(psa_handle_t handle,
                              struct test_result_t *ret)
{
    psa_status_t status;
    uint32_t in_data_1 = CLIENT_API_TEST_INPUT_DATA;
    uint32_t in_data_2 = CLIENT_API_TEST_INPUT_DATA;
    uint32_t out_data_1 = 0, out_data_2 = 0;
    struct psa_invec invecs[] =
        {
            {&in_data_1, sizeof(in_data_1)},
            {&in_data_2, sizeof(in_data_2)}
        };
    struct psa_outvec outvecs[] =
        {
            {&out_data_1, sizeof(out_data_1)},
            {&out_data_2, sizeof(out_data_2)}
        };

    status = psa_call(handle, CLIENT_API_TEST_TYPE_REQUEST_SRV,
                      invecs, IOVEC_LEN(invecs), outvecs, IOVEC_LEN(outvecs));
    if (status != PSA_SUCCESS) {
        TEST_FAIL("psa_call failed!\r\n");
        return;
    }

    if (out_data_1 != CLIENT_API_TEST_OUTPUT_DATA
        || out_data_2 != CLIENT_API_TEST_OUTPUT_DATA) {
        TEST_FAIL("Invalid output data!\r\n");
        return;
    }

    ret->val = TEST_PASSED;
}
