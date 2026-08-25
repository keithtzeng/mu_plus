# MS Color Table Library

## About

This package defines the absolute RGB values for each color that is used by users of the Simple
Window Manager.
Each UI element is assigned a color.

## Copyright

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent

## Color profiles

`PcdMsColorTableStyle` selects a color profile consistently in every DXE or UEFI
module linked with this library:

- `MS_COLOR_TABLE_STYLE_DEFAULT` preserves the original light palette.
- `MS_COLOR_TABLE_STYLE_DARK_SETTINGS` applies dark settings surfaces, light text,
  muted disabled states, and a high-visibility accent for keyboard focus.

Platforms opt in through their DSC. Control code continues to consume
`gMsColorTable`, so no per-control theme branching is required.