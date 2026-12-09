/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <mbedtls/mbedtls_config.h>
// All socket I/O and entropy come from the PS4 adapters. Avoid host syscalls.
#undef MBEDTLS_NET_C
#undef MBEDTLS_FS_IO
#undef MBEDTLS_PSA_ITS_FILE_C
#undef MBEDTLS_PSA_CRYPTO_STORAGE_C
#undef MBEDTLS_TIMING_C
#undef MBEDTLS_AESNI_C
#undef MBEDTLS_PADLOCK_C
#undef MBEDTLS_SSL_PROTO_TLS1_3
#define MBEDTLS_NO_PLATFORM_ENTROPY
