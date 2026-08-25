/** @file

  Implements a reusable slider control with uniform-range and explicit-value modes.

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef _UIT_SLIDER_H_
#define _UIT_SLIDER_H_

typedef enum {
  UIT_SLIDER_MODE_RANGE,
  UIT_SLIDER_MODE_VALUES
} UIT_SLIDER_MODE;

typedef struct {
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    BackgroundColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    TrackColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    FillColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    ThumbColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    TextColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    GrayoutColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL    HighlightColor;
} UIT_SLIDER_STYLE;

typedef struct _Slider {
  ControlBase         Base;
  SWM_RECT            m_Bounds;
  EFI_FONT_INFO       *m_FontInfo;
  UIT_SLIDER_STYLE    m_Style;
  UIT_SLIDER_MODE     m_Mode;
  UINT64              m_MinValue;
  UINT64              m_MaxValue;
  UINT64              m_StepValue;
  UINT64              *m_Values;
  UINTN               m_ValueCount;
  UINTN               m_CurrentIndex;
  OBJECT_STATE        m_State;
  BOOLEAN             m_Dragging;
  BOOLEAN             m_DragValueChanged;
  VOID                *m_pSelectionContext;

  EFI_STATUS
  (*GetCurrentValue)(
    IN  struct _Slider  *this,
    OUT UINT64  *Value
    );

  EFI_STATUS
  (*SetCurrentValue)(
    IN struct _Slider  *this,
    IN UINT64  Value
    );

  EFI_STATUS
  (*GetCurrentIndex)(
    IN  struct _Slider  *this,
    OUT UINTN  *Index
    );

  EFI_STATUS
  (*SetCurrentIndex)(
    IN struct _Slider  *this,
    IN UINTN  Index
    );
} Slider;

Slider *
new_SliderRange (
  IN UINT32                  OrigX,
  IN UINT32                  OrigY,
  IN UINT32                  SliderWidth,
  IN UINT32                  SliderHeight,
  IN EFI_FONT_INFO           *FontInfo,
  IN CONST UIT_SLIDER_STYLE  *Style,
  IN UINT64                  Minimum,
  IN UINT64                  Maximum,
  IN UINT64                  Step,
  IN UINT64                  InitialValue,
  IN VOID                    *pSelectionContext
  );

Slider *
new_SliderValues (
  IN UINT32                  OrigX,
  IN UINT32                  OrigY,
  IN UINT32                  SliderWidth,
  IN UINT32                  SliderHeight,
  IN EFI_FONT_INFO           *FontInfo,
  IN CONST UIT_SLIDER_STYLE  *Style,
  IN CONST UINT64            *Values,
  IN UINTN                   ValueCount,
  IN UINT64                  InitialValue,
  IN VOID                    *pSelectionContext
  );

VOID
delete_Slider (
  IN Slider  *this
  );

#endif // _UIT_SLIDER_H_
