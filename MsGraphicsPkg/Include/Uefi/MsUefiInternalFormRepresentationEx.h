/** @file
  UEFI FormsBrowser Extensions.

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __MS_UEFI_CHECKBOX_H__
#define __MS_UEFI_CHECKBOX_H__

// Ordered List extensions
#define EMBEDDED_CHECKBOX  ((UINT8) 0x80)
#define EMBEDDED_DELETE    ((UINT8) 0x40)

// Prefix a one-of question with this GUID opcode to render it as an extensible
// radio-button group instead of the default drop-down list. The option list
// supplies the radio labels and values. The UINT8 opcode payload selects one
// of the orientations below.
#define RADIO_BUTTON_GROUP_OPCODE_GUID                                  \
  {                                                                    \
    0xf28a9cc6, 0x2e0c, 0x4f1e, { 0x8f, 0x6d, 0x19, 0xb8, 0xa3, 0xa9, 0x64, 0x5c }  \
  }

#define RADIO_BUTTON_GROUP_ORIENTATION_VERTICAL    0x00
#define RADIO_BUTTON_GROUP_ORIENTATION_HORIZONTAL  0x01

// Prefix a string question with this GUID opcode to restrict its edit box to
// unsigned decimal digits. The HII value remains a string so consumers can
// choose the numeric range and conversion policy appropriate to the setting.
#define NUMERIC_EDIT_BOX_OPCODE_GUID                                    \
  {                                                                    \
    0xb725f545, 0x8861, 0x46a5, { 0xbd, 0x78, 0x8b, 0x2d, 0x72, 0xaf, 0x4c, 0x7e }  \
  }

// Prefix an unsigned numeric or one-of question with this GUID opcode to
// render it as a slider. Numeric questions supply minimum, maximum, and step
// directly. One-of questions supply an ordered, explicit list of values.
#define SLIDER_CONTROL_OPCODE_GUID                                      \
  {                                                                    \
    0xc14582aa, 0x6b01, 0x4d73, { 0x8c, 0x58, 0xe5, 0x7e, 0x16, 0x77, 0x43, 0xd3 }  \
  }

// The input/output value of a UINT32 value array when the EMBEDDED extensions are use does the following:
// -- The low 16 bits represent the boot option value for the menu item
// -- On input, the CHECKBOX_VALUE is the LOAD_OPTION_ACTIVE bit.
// -- On output, the CHECKBOX_VALUE is used to set the LOAD_OPTION_ACTIVE bit.
// -- On input only, ALLOW_DELETE_VALUE is used to tell Listbox that an entry is allowed to be deleted.
// -- On output only, the BOOT_VALUE is used to tell the boot menu code to boot the selected item.
#define ORDERED_LIST_CHECKBOX_VALUE_32      ((UINT32)0x01000000)  // Currently, only value type UINT32 is supported
#define ORDERED_LIST_ALLOW_DELETE_VALUE_32  ((UINT32)0x02000000)  // Currently, only value type UINT32 is supported
#define ORDERED_LIST_BOOT_VALUE_32          ((UINT32)0x80000000)  // Currently, only value type UINT32 is supported

#endif
