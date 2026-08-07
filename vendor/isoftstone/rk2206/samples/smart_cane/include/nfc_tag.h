/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0.
 */

#ifndef __NFC_TAG_H__
#define __NFC_TAG_H__

#include <stdbool.h>
#include <stdint.h>

bool nfc_tag_init(void);
bool nfc_tag_write_default_ndef(void);
bool nfc_tag_is_ready(void);
bool nfc_tag_has_ndef(void);

#endif /* __NFC_TAG_H__ */
