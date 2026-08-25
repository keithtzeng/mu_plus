/** @file

  Implements a reusable slider control with uniform-range and explicit-value modes.

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "SimpleUIToolKitInternal.h"

#define UIT_SLIDER_HIGHLIGHT_WIDTH  MsUiScaleByTheme (MAX (FixedPcdGet8 (PcdUiFocusRingWidth), 1))
#define UIT_SLIDER_TRACK_HEIGHT     MsUiScaleByTheme (12)
#define UIT_SLIDER_THUMB_WIDTH      MsUiScaleByTheme (24)
#define UIT_SLIDER_THUMB_HEIGHT     MsUiScaleByTheme (52)
#define UIT_SLIDER_SIDE_PADDING     MsUiScaleByTheme (24)
#define UIT_SLIDER_VALUE_WIDTH      MsUiScaleByTheme (120)

STATIC
UINT64
GetValueAtIndex (
  IN Slider  *this,
  IN UINTN   Index
  )
{
  if (this->m_Mode == UIT_SLIDER_MODE_VALUES) {
    return this->m_Values[Index];
  }

  return this->m_MinValue + (this->m_StepValue * Index);
}

STATIC
EFI_STATUS
GetCurrentValue (
  IN  Slider  *this,
  OUT UINT64  *Value
  )
{
  if ((this == NULL) || (Value == NULL) || (this->m_CurrentIndex >= this->m_ValueCount)) {
    return EFI_INVALID_PARAMETER;
  }

  *Value = GetValueAtIndex (this, this->m_CurrentIndex);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
SetCurrentIndex (
  IN Slider  *this,
  IN UINTN   Index
  )
{
  if ((this == NULL) || (Index >= this->m_ValueCount)) {
    return EFI_INVALID_PARAMETER;
  }

  this->m_CurrentIndex = Index;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetCurrentIndex (
  IN  Slider  *this,
  OUT UINTN   *Index
  )
{
  if ((this == NULL) || (Index == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  *Index = this->m_CurrentIndex;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
SetCurrentValue (
  IN Slider  *this,
  IN UINT64  Value
  )
{
  UINT64  Candidate;
  UINT64  Distance;
  UINT64  BestDistance;
  UINT64  Offset;
  UINT64  Remainder;
  UINTN   Index;
  UINTN   BestIndex;

  if ((this == NULL) || (this->m_ValueCount == 0)) {
    return EFI_INVALID_PARAMETER;
  }

  if (this->m_Mode == UIT_SLIDER_MODE_RANGE) {
    if (Value <= this->m_MinValue) {
      this->m_CurrentIndex = 0;
    } else if (Value >= GetValueAtIndex (this, this->m_ValueCount - 1)) {
      this->m_CurrentIndex = this->m_ValueCount - 1;
    } else {
      Offset    = Value - this->m_MinValue;
      Index     = (UINTN)(Offset / this->m_StepValue);
      Remainder = Offset % this->m_StepValue;
      if (Remainder >= (this->m_StepValue - Remainder)) {
        Index++;
      }

      this->m_CurrentIndex = Index;
    }

    return EFI_SUCCESS;
  }

  BestIndex    = 0;
  BestDistance = MAX_UINT64;
  for (Index = 0; Index < this->m_ValueCount; Index++) {
    Candidate = this->m_Values[Index];
    Distance  = (Value >= Candidate) ? (Value - Candidate) : (Candidate - Value);
    if (Distance < BestDistance) {
      BestDistance = Distance;
      BestIndex    = Index;
      if (Distance == 0) {
        break;
      }
    }
  }

  this->m_CurrentIndex = BestIndex;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
SetControlBounds (
  IN Slider    *this,
  IN SWM_RECT  Bounds
  )
{
  if (this == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  CopyMem (&this->m_Bounds, &Bounds, sizeof (SWM_RECT));
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
GetControlBounds (
  IN  Slider    *this,
  OUT SWM_RECT  *Bounds
  )
{
  if ((this == NULL) || (Bounds == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  CopyMem (Bounds, &this->m_Bounds, sizeof (SWM_RECT));
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
SetControlState (
  IN Slider        *this,
  IN OBJECT_STATE  State
  )
{
  if (this == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  this->m_State = State;
  return EFI_SUCCESS;
}

STATIC
OBJECT_STATE
GetControlState (
  IN Slider  *this
  )
{
  return this->m_State;
}

STATIC
EFI_STATUS
CopySettings (
  IN Slider  *this,
  IN Slider  *Previous
  )
{
  if ((this == NULL) || (Previous == NULL) ||
      (this->m_Mode != Previous->m_Mode) ||
      (this->m_ValueCount != Previous->m_ValueCount))
  {
    return EFI_INCOMPATIBLE_VERSION;
  }

  this->m_CurrentIndex = Previous->m_CurrentIndex;
  return EFI_SUCCESS;
}

STATIC
VOID
GetTrackGeometry (
  IN  Slider  *this,
  OUT UINT32  *TrackLeft,
  OUT UINT32  *TrackRight,
  OUT UINT32  *TrackTop
  )
{
  UINT32  Height;

  Height      = SWM_RECT_HEIGHT (this->m_Bounds);
  *TrackLeft  = this->m_Bounds.Left + UIT_SLIDER_SIDE_PADDING + (UIT_SLIDER_THUMB_WIDTH / 2);
  *TrackRight = this->m_Bounds.Right - UIT_SLIDER_VALUE_WIDTH - UIT_SLIDER_SIDE_PADDING - (UIT_SLIDER_THUMB_WIDTH / 2);
  *TrackTop   = this->m_Bounds.Top + ((Height - UIT_SLIDER_TRACK_HEIGHT) / 2);
}

STATIC
UINT32
GetThumbCenterX (
  IN Slider  *this,
  IN UINT32  TrackLeft,
  IN UINT32  TrackRight
  )
{
  UINT64  TrackWidth;

  if (this->m_ValueCount <= 1) {
    return TrackLeft;
  }

  TrackWidth = TrackRight - TrackLeft;
  return TrackLeft + (UINT32)((TrackWidth * this->m_CurrentIndex) / (this->m_ValueCount - 1));
}

STATIC
EFI_STATUS
RenderValueText (
  IN Slider  *this,
  IN UINT32  ValueLeft
  )
{
  EFI_STATUS             Status;
  EFI_FONT_DISPLAY_INFO  *StringInfo;
  EFI_IMAGE_OUTPUT       *BltBuffer;
  CHAR16                 ValueString[24];
  UINT64                 Value;
  UINT32                 TextTop;

  Status = GetCurrentValue (this, &Value);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = UnicodeValueToStringS (ValueString, sizeof (ValueString), 0, Value, 0);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  StringInfo = BuildFontDisplayInfoFromFontInfo (this->m_FontInfo);
  BltBuffer  = AllocateZeroPool (sizeof (EFI_IMAGE_OUTPUT));
  if ((StringInfo == NULL) || (BltBuffer == NULL)) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  StringInfo->ForegroundColor = (this->m_State == GRAYED) ? this->m_Style.GrayoutColor : this->m_Style.TextColor;
  StringInfo->BackgroundColor = this->m_Style.BackgroundColor;
  StringInfo->FontInfoMask    = EFI_FONT_INFO_ANY_FONT;
  BltBuffer->Width            = (UINT16)mUITGop->Mode->Info->HorizontalResolution;
  BltBuffer->Height           = (UINT16)mUITGop->Mode->Info->VerticalResolution;
  BltBuffer->Image.Screen     = mUITGop;
  TextTop                     = this->m_Bounds.Top + ((SWM_RECT_HEIGHT (this->m_Bounds) - this->m_FontInfo->FontSize) / 2);

  Status = mUITSWM->StringToWindow (
                      mUITSWM,
                      mClientImageHandle,
                      EFI_HII_OUT_FLAG_CLIP | EFI_HII_IGNORE_LINE_BREAK | EFI_HII_DIRECT_TO_SCREEN,
                      ValueString,
                      StringInfo,
                      &BltBuffer,
                      ValueLeft,
                      TextTop,
                      NULL,
                      NULL,
                      NULL
                      );

Exit:
  if (BltBuffer != NULL) {
    FreePool (BltBuffer);
  }

  if (StringInfo != NULL) {
    FreePool (StringInfo);
  }

  return Status;
}

STATIC
EFI_STATUS
RenderSlider (
  IN Slider   *this,
  IN BOOLEAN  DrawHighlight
  )
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *FillColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *ThumbColor;
  UINT32                         TrackLeft;
  UINT32                         TrackRight;
  UINT32                         TrackTop;
  UINT32                         ThumbCenterX;
  UINT32                         ThumbTop;

  GetTrackGeometry (this, &TrackLeft, &TrackRight, &TrackTop);
  ThumbCenterX = GetThumbCenterX (this, TrackLeft, TrackRight);
  ThumbTop     = this->m_Bounds.Top + ((SWM_RECT_HEIGHT (this->m_Bounds) - UIT_SLIDER_THUMB_HEIGHT) / 2);
  FillColor    = (this->m_State == GRAYED) ? &this->m_Style.GrayoutColor : &this->m_Style.FillColor;
  ThumbColor   = (this->m_State == GRAYED) ? &this->m_Style.GrayoutColor : &this->m_Style.ThumbColor;

  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             &this->m_Style.BackgroundColor,
             EfiBltVideoFill,
             0,
             0,
             this->m_Bounds.Left,
             this->m_Bounds.Top,
             SWM_RECT_WIDTH (this->m_Bounds),
             SWM_RECT_HEIGHT (this->m_Bounds),
             0
             );
  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             &this->m_Style.TrackColor,
             EfiBltVideoFill,
             0,
             0,
             TrackLeft,
             TrackTop,
             TrackRight - TrackLeft + 1,
             UIT_SLIDER_TRACK_HEIGHT,
             0
             );
  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             FillColor,
             EfiBltVideoFill,
             0,
             0,
             TrackLeft,
             TrackTop,
             ThumbCenterX - TrackLeft + 1,
             UIT_SLIDER_TRACK_HEIGHT,
             0
             );
  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             ThumbColor,
             EfiBltVideoFill,
             0,
             0,
             ThumbCenterX - (UIT_SLIDER_THUMB_WIDTH / 2),
             ThumbTop,
             UIT_SLIDER_THUMB_WIDTH,
             UIT_SLIDER_THUMB_HEIGHT,
             0
             );

  if (DrawHighlight && (this->m_State != GRAYED)) {
    DrawRectangleOutline (
      this->m_Bounds.Left,
      this->m_Bounds.Top,
      SWM_RECT_WIDTH (this->m_Bounds),
      SWM_RECT_HEIGHT (this->m_Bounds),
      UIT_SLIDER_HIGHLIGHT_WIDTH,
      &this->m_Style.HighlightColor
      );
  }

  return RenderValueText (this, TrackRight + UIT_SLIDER_SIDE_PADDING + (UIT_SLIDER_THUMB_WIDTH / 2));
}

STATIC
UINTN
PointerToIndex (
  IN Slider  *this,
  IN UINT64  PointerX
  )
{
  UINT32  TrackLeft;
  UINT32  TrackRight;
  UINT32  TrackTop;
  UINT64  Numerator;
  UINT64  TrackWidth;

  GetTrackGeometry (this, &TrackLeft, &TrackRight, &TrackTop);
  if ((PointerX <= TrackLeft) || (this->m_ValueCount <= 1)) {
    return 0;
  }

  if (PointerX >= TrackRight) {
    return this->m_ValueCount - 1;
  }

  TrackWidth = TrackRight - TrackLeft;
  Numerator  = ((PointerX - TrackLeft) * (this->m_ValueCount - 1)) + (TrackWidth / 2);
  return (UINTN)(Numerator / TrackWidth);
}

STATIC
OBJECT_STATE
Draw (
  IN  Slider           *this,
  IN  BOOLEAN          DrawHighlight,
  IN  SWM_INPUT_STATE  *pInputState,
  OUT VOID             **pSelectionContext
  )
{
  BOOLEAN  ButtonDown;
  BOOLEAN  Inside;
  BOOLEAN  ValueChanged;
  UINTN    NewIndex;
  VOID     *Context;

  Context      = NULL;
  ValueChanged = FALSE;
  if ((pInputState == NULL) || (this->m_State == GRAYED)) {
    RenderSlider (this, DrawHighlight);
    goto Exit;
  }

  if (this->m_State == SELECT) {
    this->m_State = NORMAL;
  }

  if (pInputState->InputType == SWM_INPUT_TYPE_KEY) {
    if (((pInputState->State.KeyState.Key.ScanCode == SCAN_LEFT) ||
         (pInputState->State.KeyState.Key.ScanCode == SCAN_DOWN)) &&
        (this->m_CurrentIndex > 0))
    {
      this->m_CurrentIndex--;
      ValueChanged = TRUE;
    } else if (((pInputState->State.KeyState.Key.ScanCode == SCAN_RIGHT) ||
                (pInputState->State.KeyState.Key.ScanCode == SCAN_UP)) &&
               (this->m_CurrentIndex < (this->m_ValueCount - 1)))
    {
      this->m_CurrentIndex++;
      ValueChanged = TRUE;
    }

    if (ValueChanged) {
      this->m_State = SELECT;
      Context       = this->m_pSelectionContext;
    }

    RenderSlider (this, TRUE);
    goto Exit;
  }

  if (pInputState->InputType != SWM_INPUT_TYPE_TOUCH) {
    goto Exit;
  }

  ButtonDown = (BOOLEAN)((pInputState->State.TouchState.ActiveButtons & 0x1) != 0);
  Inside     = (BOOLEAN)((pInputState->State.TouchState.CurrentX >= this->m_Bounds.Left) &&
                         (pInputState->State.TouchState.CurrentX <= this->m_Bounds.Right) &&
                         (pInputState->State.TouchState.CurrentY >= this->m_Bounds.Top) &&
                         (pInputState->State.TouchState.CurrentY <= this->m_Bounds.Bottom));

  if (ButtonDown && (Inside || this->m_Dragging)) {
    this->m_Dragging          = TRUE;
    this->Base.CapturePointer = TRUE;
    NewIndex                  = PointerToIndex (this, pInputState->State.TouchState.CurrentX);
    if (NewIndex != this->m_CurrentIndex) {
      this->m_CurrentIndex     = NewIndex;
      this->m_DragValueChanged = TRUE;
    }

    this->m_State = HOVER;
  } else if (!ButtonDown && this->m_Dragging) {
    this->m_Dragging          = FALSE;
    this->Base.CapturePointer = FALSE;
    if (this->m_DragValueChanged) {
      this->m_State            = SELECT;
      this->m_DragValueChanged = FALSE;
      Context                  = this->m_pSelectionContext;
    }
  } else {
    this->m_State = Inside ? HOVER : NORMAL;
  }

  RenderSlider (this, DrawHighlight);

Exit:
  if (pSelectionContext != NULL) {
    *pSelectionContext = Context;
  }

  return this->m_State;
}

STATIC
VOID
Dtor (
  IN VOID  *This
  )
{
  Slider  *this;

  this = (Slider *)This;
  if (this == NULL) {
    return;
  }

  if (this->m_Values != NULL) {
    FreePool (this->m_Values);
  }

  if (this->m_FontInfo != NULL) {
    FreePool (this->m_FontInfo);
  }

  FreePool (this);
}

STATIC
Slider *
CreateSlider (
  IN UINT32                  OrigX,
  IN UINT32                  OrigY,
  IN UINT32                  SliderWidth,
  IN UINT32                  SliderHeight,
  IN EFI_FONT_INFO           *FontInfo,
  IN CONST UIT_SLIDER_STYLE  *Style,
  IN UIT_SLIDER_MODE         Mode,
  IN UINTN                   ValueCount,
  IN VOID                    *pSelectionContext
  )
{
  Slider  *SliderControl;

  if ((FontInfo == NULL) || (Style == NULL) || (ValueCount == 0) ||
      (ValueCount > MAX_UINT32) ||
      (SliderWidth < MsUiScaleByTheme (240)) ||
      (SliderHeight < MsUiScaleByTheme (64)))
  {
    return NULL;
  }

  SliderControl = AllocateZeroPool (sizeof (Slider));
  if (SliderControl == NULL) {
    return NULL;
  }

  SliderControl->m_FontInfo = DupFontInfo (FontInfo);
  if (SliderControl->m_FontInfo == NULL) {
    FreePool (SliderControl);
    return NULL;
  }

  SWM_RECT_INIT2 (SliderControl->m_Bounds, OrigX, OrigY, SliderWidth, SliderHeight);
  SliderControl->m_Style             = *Style;
  SliderControl->m_Mode              = Mode;
  SliderControl->m_ValueCount        = ValueCount;
  SliderControl->m_State             = NORMAL;
  SliderControl->m_pSelectionContext = pSelectionContext;

  SliderControl->Base.ControlType      = SLIDER;
  SliderControl->Base.Dtor             = &Dtor;
  SliderControl->Base.Draw             = (DrawFunctionPtr)&Draw;
  SliderControl->Base.SetControlBounds = (SetControlBoundsFunctionPtr)&SetControlBounds;
  SliderControl->Base.GetControlBounds = (GetControlBoundsFunctionPtr)&GetControlBounds;
  SliderControl->Base.SetControlState  = (SetControlStateFunctionPtr)&SetControlState;
  SliderControl->Base.GetControlState  = (GetControlStateFunctionPtr)&GetControlState;
  SliderControl->Base.CopySettings     = (CopySettingsFunctionPtr)&CopySettings;
  SliderControl->GetCurrentValue       = &GetCurrentValue;
  SliderControl->SetCurrentValue       = &SetCurrentValue;
  SliderControl->GetCurrentIndex       = &GetCurrentIndex;
  SliderControl->SetCurrentIndex       = &SetCurrentIndex;

  return SliderControl;
}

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
  )
{
  Slider  *SliderControl;
  UINT64  ValueCount;

  if ((Minimum > Maximum) || (Step == 0)) {
    return NULL;
  }

  ValueCount = ((Maximum - Minimum) / Step) + 1;
  if (ValueCount > MAX_UINT32) {
    return NULL;
  }

  SliderControl = CreateSlider (
                    OrigX,
                    OrigY,
                    SliderWidth,
                    SliderHeight,
                    FontInfo,
                    Style,
                    UIT_SLIDER_MODE_RANGE,
                    (UINTN)ValueCount,
                    pSelectionContext
                    );
  if (SliderControl != NULL) {
    SliderControl->m_MinValue  = Minimum;
    SliderControl->m_MaxValue  = Maximum;
    SliderControl->m_StepValue = Step;
    SliderControl->SetCurrentValue (SliderControl, InitialValue);
  }

  return SliderControl;
}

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
  )
{
  Slider  *SliderControl;

  if ((Values == NULL) || (ValueCount == 0) || (ValueCount > MAX_UINT32)) {
    return NULL;
  }

  SliderControl = CreateSlider (
                    OrigX,
                    OrigY,
                    SliderWidth,
                    SliderHeight,
                    FontInfo,
                    Style,
                    UIT_SLIDER_MODE_VALUES,
                    ValueCount,
                    pSelectionContext
                    );
  if (SliderControl == NULL) {
    return NULL;
  }

  SliderControl->m_Values = AllocateCopyPool (ValueCount * sizeof (UINT64), Values);
  if (SliderControl->m_Values == NULL) {
    delete_Slider (SliderControl);
    return NULL;
  }

  SliderControl->SetCurrentValue (SliderControl, InitialValue);
  return SliderControl;
}

VOID
delete_Slider (
  IN Slider  *this
  )
{
  if (this != NULL) {
    this->Base.Dtor (this);
  }
}
