# Simple UI ToolKit Library

## About

The Simple UI Toolkit library allows code to create interfaces dynamically.
The two sample users of the Simple UI Toolkit is the Display Engine and SwmDialogs Library.

## Slider

The reusable slider control supports two value models:

- `new_SliderRange()` produces values from an inclusive minimum using a fixed
  step while the generated value remains at or below the maximum.
- `new_SliderValues()` follows the caller's explicit value order. The control
  copies the array, and duplicate values remain valid selectable positions.

Both modes support Left/Right and Up/Down adjustment, pointer selection and
dragging, configurable colors, and retrieval by selected index or value.

## Copyright

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent
