/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0.
 *
 * NT3H1201 board NFC tag.
 * This chip is an I2C dynamic NFC tag. It does not read external RFID cards.
 */

#include "nfc_tag.h"
#include "cane_profile.h"

#include <string.h>

#include "iot_errno.h"
#include "iot_i2c.h"
#include "los_task.h"
#include "smart_cane.h"

#define NFC_I2C_BUS          EI2C2_M0
#define NFC_I2C_ADDR         0x55
#define NFC_BLOCK_SIZE       16
#define NFC_CC_OFFSET        12
#define NFC_NDEF_BLOCK_START 1
#define NFC_WRITE_DELAY_MS   10

static bool g_nfc_ready = false;
static bool g_nfc_has_ndef = false;

static bool nfc_read_block(uint8_t block, uint8_t data[NFC_BLOCK_SIZE])
{
    uint8_t cmd = block;

    if (IoTI2cWrite(NFC_I2C_BUS, NFC_I2C_ADDR, &cmd, 1) != IOT_SUCCESS) {
        return false;
    }
    if (IoTI2cRead(NFC_I2C_BUS, NFC_I2C_ADDR, data, NFC_BLOCK_SIZE) != IOT_SUCCESS) {
        return false;
    }
    return true;
}

static bool nfc_write_block(uint8_t block, const uint8_t data[NFC_BLOCK_SIZE])
{
    uint8_t buf[NFC_BLOCK_SIZE + 1];

    buf[0] = block;
    memcpy(&buf[1], data, NFC_BLOCK_SIZE);

    if (IoTI2cWrite(NFC_I2C_BUS, NFC_I2C_ADDR, buf, sizeof(buf)) != IOT_SUCCESS) {
        return false;
    }
    LOS_Msleep(NFC_WRITE_DELAY_MS);
    return true;
}

static bool nfc_ensure_ndef_cc(void)
{
    static const uint8_t cc[] = {0xE1, 0x10, 0x6D, 0x00};
    uint8_t block0[NFC_BLOCK_SIZE];
    uint8_t verify[NFC_BLOCK_SIZE];

    if (!nfc_read_block(0, block0)) {
        return false;
    }

    if (memcmp(&block0[NFC_CC_OFFSET], cc, sizeof(cc)) == 0) {
        return true;
    }

    memcpy(&block0[NFC_CC_OFFSET], cc, sizeof(cc));
    if (!nfc_write_block(0, block0)) {
        return false;
    }

    return nfc_read_block(0, verify) &&
        memcmp(&verify[NFC_CC_OFFSET], cc, sizeof(cc)) == 0;
}

static uint32_t nfc_build_uri_ndef(uint8_t *buf, uint32_t len)
{
    static const char uri[] = CANE_NFC_BIND_URI;
    uint32_t uri_len = (uint32_t)strlen(uri);
    uint32_t payload_len = 1 + uri_len;
    uint32_t ndef_len = 4 + payload_len;
    uint32_t need = 2 + ndef_len + 1;
    uint32_t pos = 0;

    if (len < need || ndef_len > 254 || payload_len > 254) {
        return 0;
    }

    memset(buf, 0, len);
    buf[pos++] = 0x03;                 /* NDEF Message TLV */
    buf[pos++] = (uint8_t)ndef_len;
    buf[pos++] = 0xD1;                 /* MB/ME/SR + well-known record */
    buf[pos++] = 0x01;                 /* type length */
    buf[pos++] = (uint8_t)payload_len;
    buf[pos++] = 0x55;                 /* "U" URI record */
    buf[pos++] = 0x00;                 /* no URI prefix compression */
    memcpy(&buf[pos], uri, uri_len);
    pos += uri_len;
    buf[pos++] = 0xFE;                 /* TLV terminator */

    return pos;
}

bool nfc_tag_init(void)
{
    uint8_t block0[NFC_BLOCK_SIZE];

    if (IoTI2cInit(NFC_I2C_BUS, EI2C_FRE_100K) != IOT_SUCCESS) {
        CANE_LOGE("NFC", "I2C2 init failed");
        g_nfc_ready = false;
        return false;
    }

    if (!nfc_read_block(0, block0)) {
        CANE_LOGE("NFC", "NT3H1201 not found at I2C addr 0x%02X", NFC_I2C_ADDR);
        g_nfc_ready = false;
        return false;
    }

    g_nfc_ready = true;
    CANE_LOGI("NFC", "NT3H1201 ready on I2C2_M0, UID=%02X%02X%02X%02X%02X%02X%02X",
        block0[0], block0[1], block0[2], block0[4], block0[5], block0[6], block0[7]);
    return true;
}

bool nfc_tag_write_default_ndef(void)
{
    uint8_t ndef[96];
    uint8_t verify[NFC_BLOCK_SIZE];
    uint32_t used;

    if (!g_nfc_ready) {
        g_nfc_has_ndef = false;
        return false;
    }

    used = nfc_build_uri_ndef(ndef, sizeof(ndef));
    if (used == 0) {
        CANE_LOGE("NFC", "NDEF buffer too small");
        g_nfc_has_ndef = false;
        return false;
    }

    if (!nfc_ensure_ndef_cc()) {
        CANE_LOGE("NFC", "NDEF capability container init failed");
        g_nfc_has_ndef = false;
        return false;
    }

    for (uint8_t i = 0; i < sizeof(ndef) / NFC_BLOCK_SIZE; i++) {
        if (!nfc_write_block((uint8_t)(NFC_NDEF_BLOCK_START + i), &ndef[i * NFC_BLOCK_SIZE])) {
            CANE_LOGE("NFC", "write block %u failed", NFC_NDEF_BLOCK_START + i);
            g_nfc_has_ndef = false;
            return false;
        }
    }

    if (!nfc_read_block(NFC_NDEF_BLOCK_START, verify) ||
        memcmp(verify, ndef, NFC_BLOCK_SIZE) != 0) {
        CANE_LOGE("NFC", "NDEF verify failed");
        g_nfc_has_ndef = false;
        return false;
    }
    CANE_LOGI("NFC", "NDEF binding record ready; URI redacted");
    g_nfc_has_ndef = true;
    return true;
}

bool nfc_tag_is_ready(void)
{
    return g_nfc_ready;
}

bool nfc_tag_has_ndef(void)
{
    return g_nfc_has_ndef;
}
