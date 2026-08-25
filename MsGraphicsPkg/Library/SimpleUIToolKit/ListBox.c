/** @file

  Implements a simple list box control.

Copyright (C) Microsoft Corporation. All rights reserved.
SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include "SimpleUIToolKitInternal.h"

#define UIT_LB_HIGHLIGHT_RING_WIDTH         MsUiScaleByTheme (MAX (FixedPcdGet8 (PcdUiFocusRingWidth), 1))
#define UIT_LB_OUTER_BORDER_WIDTH           MsUiScaleByTheme(5)   // Number of pixels making up the listbox cell's outer border (highlight right offset).
#define UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH  MsUiScaleByTheme(2)   // Number of pixels making up the listbox cell's checkbox outer border (ring).
#define UIT_LB_CHECKBOX_INNER_GAP_WIDTH     MsUiScaleByTheme(4)   // Number of pixels making up the listbox cell's checkbox inner gap (between check and outer border).
#define UIT_LB_RADIO_OUTER_DIAMETER         MsUiScaleByTheme(36)  // Diameter of a radio-button choice indicator.
#define UIT_LB_RADIO_INNER_GAP_WIDTH        MsUiScaleByTheme(5)   // Gap between the outer ring and selected dot.

//////////////////////////////////////////////////////////////////////////////
// Private
//
static
TOUCH_LOCATION
QueryPointerLocation (
  IN ListBox          *this,
  IN SWM_INPUT_STATE  *pInputState,
  IN UINTN            Index
  )
{
  SWM_RECT  *BoundingRect;

  if ((this->m_Flags & (UIT_LISTBOX_FLAGS_CHECKBOX | UIT_LISTBOX_FLAGS_RADIO)) != 0) {
    BoundingRect = &this->m_pCells[Index].CellCheckBoxBounds;
    if ((pInputState->State.TouchState.CurrentX >= BoundingRect->Left) && (pInputState->State.TouchState.CurrentX <= BoundingRect->Right) &&
        (pInputState->State.TouchState.CurrentY >= BoundingRect->Top) && (pInputState->State.TouchState.CurrentY <= BoundingRect->Bottom))
    {
      return LocationCheckbox;
    }
  }

  if (this->m_pCells[Index].TrashcanEnabled) {
    BoundingRect = &this->m_pCells[Index].CellTrashcanBounds;
    if ((pInputState->State.TouchState.CurrentX >= BoundingRect->Left) && (pInputState->State.TouchState.CurrentX <= BoundingRect->Right) &&
        (pInputState->State.TouchState.CurrentY >= BoundingRect->Top) && (pInputState->State.TouchState.CurrentY <= BoundingRect->Bottom))
    {
      return LocationTrashcan;
    }
  }

  BoundingRect = &this->m_pCells[Index].CellBounds;
  if ((pInputState->State.TouchState.CurrentX >= BoundingRect->Left) && (pInputState->State.TouchState.CurrentX <= BoundingRect->Right) &&
      (pInputState->State.TouchState.CurrentY >= BoundingRect->Top) && (pInputState->State.TouchState.CurrentY <= BoundingRect->Bottom))
  {
    return LocationListbox;
  }

  return LocationNone;
}

static
EFI_STATUS
RenderCellCheckBox (
  IN  ListBox  *this,
  IN  UINT32   OrigX,
  IN  UINT32   OrigY,
  IN  UINT32   Width,
  IN  UINT32   Height,
  IN  BOOLEAN  Selected
  )
{
  EFI_STATUS  Status = EFI_SUCCESS;
  UINT32      FillOrigX, FillOrigY, FillWidth, FillHeight;

  // Render checkbox white fill first.
  //
  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             &gMsColorTable.ListBoxCheckBoxBackgroundColor,
             EfiBltVideoFill,
             0,
             0,
             OrigX,
             OrigY,
             Width,
             Height,
             0
             );
  if (this->m_State == GRAYED) {
    DrawRectangleOutline (
      OrigX,
      OrigY,
      Width,
      Height,
      UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH,
      &gMsColorTable.ListBoxCheckBoxBoundGrayoutColor
      );
  } else {
    // Draw the outer rectangle outline.
    //
    DrawRectangleOutline (
      OrigX,
      OrigY,
      Width,
      Height,
      UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH,
      &gMsColorTable.ListBoxHighlightBoundColor
      );
  }

  // If the checkbox is selected, draw a "check".
  //
  if (TRUE == Selected) {
    FillOrigX  = (OrigX  + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH + UIT_LB_CHECKBOX_INNER_GAP_WIDTH);
    FillOrigY  = (OrigY  + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH + UIT_LB_CHECKBOX_INNER_GAP_WIDTH);
    FillWidth  = (Width  - (2 * UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH) - (2 * UIT_LB_CHECKBOX_INNER_GAP_WIDTH));
    FillHeight = (Height - (2 * UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH) - (2 * UIT_LB_CHECKBOX_INNER_GAP_WIDTH));
    if (this->m_State == GRAYED) {
      mUITSWM->BltWindow (
                 mUITSWM,
                 mClientImageHandle,
                 &gMsColorTable.ListBoxCheckBoxSelectBGGrayoutColor,
                 EfiBltVideoFill,
                 0,
                 0,
                 FillOrigX,
                 FillOrigY,
                 FillWidth,
                 FillHeight,
                 0
                 );
    } else {
      mUITSWM->BltWindow (
                 mUITSWM,
                 mClientImageHandle,
                 &gMsColorTable.ListBoxCheckBoxNormalBGGrayoutColor,
                 EfiBltVideoFill,
                 0,
                 0,
                 FillOrigX,
                 FillOrigY,
                 FillWidth,
                 FillHeight,
                 0
                 );
    }
  }

  return Status;
}

static
VOID
RenderFilledCircle (
  IN UINT32                         OrigX,
  IN UINT32                         OrigY,
  IN UINT32                         Diameter,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *Color
  )
{
  UINT32  Center;
  UINT32  Radius;
  UINT32  X;
  UINT32  Y;
  UINT32  DeltaY;

  if ((Diameter == 0) || (Color == NULL)) {
    return;
  }

  // Odd diameters keep every scanline inside the radius without special cases.
  if ((Diameter & 1) == 0) {
    Diameter--;
  }

  Center = Diameter / 2;
  Radius = Diameter / 2;
  for (Y = 0; Y < Diameter; Y++) {
    DeltaY = (Y > Center) ? (Y - Center) : (Center - Y);
    X      = Radius;
    while (((X * X) + (DeltaY * DeltaY)) > (Radius * Radius)) {
      X--;
    }

    mUITSWM->BltWindow (
               mUITSWM,
               mClientImageHandle,
               Color,
               EfiBltVideoFill,
               0,
               0,
               OrigX + Center - X,
               OrigY + Y,
               (2 * X) + 1,
               1,
               0
               );
  }
}

static
EFI_STATUS
RenderCellRadioButton (
  IN ListBox  *this,
  IN UINT32   OrigX,
  IN UINT32   OrigY,
  IN UINT32   Diameter,
  IN BOOLEAN  Selected
  )
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *IndicatorColor;
  UINT32                         InnerDiameter;
  UINT32                         SelectedDiameter;

  IndicatorColor = (this->m_State == GRAYED) ?
                   &gMsColorTable.ListBoxCheckBoxBoundGrayoutColor :
                   &gMsColorTable.ListBoxHighlightBoundColor;

  RenderFilledCircle (OrigX, OrigY, Diameter, IndicatorColor);

  InnerDiameter = Diameter - (2 * UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH);
  RenderFilledCircle (
    OrigX + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH,
    OrigY + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH,
    InnerDiameter,
    &gMsColorTable.ListBoxCheckBoxBackgroundColor
    );

  if (Selected) {
    SelectedDiameter = InnerDiameter - (2 * UIT_LB_RADIO_INNER_GAP_WIDTH);
    IndicatorColor   = (this->m_State == GRAYED) ?
                       &gMsColorTable.ListBoxCheckBoxSelectBGGrayoutColor :
                       &gMsColorTable.ListBoxCheckBoxNormalBGGrayoutColor;
    RenderFilledCircle (
      OrigX + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH + UIT_LB_RADIO_INNER_GAP_WIDTH,
      OrigY + UIT_LB_CHECKBOX_OUTER_BORDER_WIDTH + UIT_LB_RADIO_INNER_GAP_WIDTH,
      SelectedDiameter,
      IndicatorColor
      );
  }

  return EFI_SUCCESS;
}

static
EFI_STATUS
RenderCellTrashcan (
  IN  ListBox  *this,
  IN  UINT32   CellIndex
  )
{
  EFI_STATUS                     Status;
  EFI_FONT_DISPLAY_INFO          *StringInfo      = NULL;
  CHAR16                         TrashcanString[] = { (CHAR16)0xE107, 0x00 };
  EFI_STRING                     Trashcan         = (EFI_STRING)&TrashcanString;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *pFillColor;
  EFI_IMAGE_OUTPUT               *pBltBuffer = NULL;
  UINTN                          Left;
  UINTN                          Top;

  if (!this->m_pCells[CellIndex].TrashcanEnabled) {
    return EFI_SUCCESS;
  }

  StringInfo = BuildFontDisplayInfoFromFontInfo (this->m_FontInfo);
  if (NULL == StringInfo) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  if (CellIndex == this->m_SelectedCell) {
    pFillColor = &this->m_SelectColor;
    // TODO - need to pass in font color.
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxTranshanSelectColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  } else {
    pFillColor = &this->m_NormalColor;
    // TODO - need to pass in font color.
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxTranshanNormalColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  }

  if (this->m_State == GRAYED) {
    pFillColor = &this->m_GrayOutColor;
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxTranshanGrayoutColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  }

  CopyMem (&StringInfo->BackgroundColor, pFillColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));

  StringInfo->FontInfoMask      = EFI_FONT_INFO_ANY_FONT;
  StringInfo->FontInfo.FontSize = MsUiGetLargeFontHeight ();

  // Prepare string blitting buffer.
  //
  pBltBuffer = (EFI_IMAGE_OUTPUT *)AllocateZeroPool (sizeof (EFI_IMAGE_OUTPUT));
  ASSERT (pBltBuffer != NULL);

  if (NULL == pBltBuffer) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  pBltBuffer->Width        = (UINT16)mUITGop->Mode->Info->HorizontalResolution;
  pBltBuffer->Height       = (UINT16)mUITGop->Mode->Info->VerticalResolution;
  pBltBuffer->Image.Screen = mUITGop;

  Left = this->m_pCells[CellIndex].CellTrashcanBounds.Left +
         (SWM_RECT_WIDTH (this->m_pCells[CellIndex].CellTrashcanBounds) -  MsUiGetLargeFontWidth ()) / 2;
  Top = this->m_pCells[CellIndex].CellTrashcanBounds.Top +
        (SWM_RECT_HEIGHT (this->m_pCells[CellIndex].CellTrashcanBounds) -  MsUiGetLargeFontHeight ()) / 2;

  Status = mUITSWM->StringToWindow (
                      mUITSWM,
                      mClientImageHandle,
                      EFI_HII_DIRECT_TO_SCREEN,
                      Trashcan,
                      StringInfo,
                      &pBltBuffer,
                      Left,
                      Top,
                      NULL,
                      NULL,
                      NULL
                      );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "StringToWindow error %r\n", Status));
  }

Exit:

  if (NULL != StringInfo) {
    FreePool (StringInfo);
  }

  if (NULL != pBltBuffer) {
    FreePool (pBltBuffer);
  }

  return EFI_SUCCESS;
}

static
EFI_STATUS
GetSelectedCellIndex (
  IN  ListBox         *this,
  OUT LB_RETURN_DATA  *ReturnData
  )
{
  EFI_STATUS  Status = EFI_SUCCESS;

  if (NULL == ReturnData) {
    Status = EFI_INVALID_PARAMETER;
    goto Exit;
  }

  ReturnData->Action = this->m_LastAction;
  if (ReturnData->Action == LB_ACTION_MOVE) {
    ReturnData->SelectedCell = this->m_SourceCell;
    ReturnData->TargetCell   = this->m_TargetCell;
    ReturnData->Direction    = this->m_Direction;
  } else {
    ReturnData->SelectedCell = this->m_SelectedCell;
    ReturnData->TargetCell   = this->m_SelectedCell;
    ReturnData->Direction    = LB_MOVE_NONE;
  }

  //
  // Validate Return Data
  //
  if (((ReturnData->SelectedCell < 0) || (ReturnData->SelectedCell >= this->m_NumberOfCells)) ||
      ((ReturnData->TargetCell < 0)   || (ReturnData->TargetCell >= this->m_NumberOfCells)))
  {
    DEBUG ((
      DEBUG_INFO,
      "Ignoring input due to range error Sel=%d, Tgt=%d\n",
      ReturnData->SelectedCell,
      ReturnData->TargetCell
      ));
    ReturnData->Action       = LB_ACTION_NONE;
    ReturnData->SelectedCell = 0;
    ReturnData->TargetCell   = 0;
    ReturnData->Direction    = LB_MOVE_NONE;
  }

Exit:
  return Status;
}

static
EFI_STATUS
SetSelectedCellIndex (
  IN ListBox  *this,
  IN UINT32   SelectedCell
  )
{
  if ((NULL == this) || (SelectedCell >= this->m_NumberOfCells)) {
    return EFI_INVALID_PARAMETER;
  }

  this->m_SelectedCell    = SelectedCell;
  this->m_HighlightedCell = SelectedCell;
  this->m_LastAction      = LB_ACTION_NONE;
  return EFI_SUCCESS;
}

static
EFI_STATUS
RenderCell (
  IN ListBox  *this,
  IN UINT32   CellIndex
  )
{
  EFI_STATUS                     Status      = EFI_SUCCESS;
  EFI_FONT_DISPLAY_INFO          *StringInfo = NULL;
  EFI_IMAGE_OUTPUT               *pBltBuffer = NULL;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *pFillColor;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *pCellRingColor;

  if (CellIndex >= this->m_NumberOfCells) {
    Status = EFI_INVALID_PARAMETER;
    goto Exit;
  }

  CellDisplayInfo  *pCell = &this->m_pCells[CellIndex];

  // Color.
  // TODO - Hover.
  //

  StringInfo = BuildFontDisplayInfoFromFontInfo (this->m_FontInfo);
  if (NULL == StringInfo) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  if ((this->m_Flags & UIT_LISTBOX_FLAGS_DROPDOWN) &&
      this->m_DropDownExpanded &&
      (CellIndex == this->m_HighlightedCell) &&
      (CellIndex != this->m_SelectedCell))
  {
    pFillColor = &this->m_HoverColor;
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxNormalFGColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  } else if (CellIndex == this->m_SelectedCell) {
    pFillColor = &this->m_SelectColor;
    // TODO - need to pass in font color.
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxSelectFGColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  } else {
    pFillColor = &this->m_NormalColor;
    // TODO - need to pass in font color.
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxNormalFGColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  }

  if (this->m_State == GRAYED) {
    pFillColor = &this->m_GrayOutColor;
    CopyMem (&StringInfo->ForegroundColor, &gMsColorTable.ListBoxGrayoutFGColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  }

  CopyMem (&StringInfo->BackgroundColor, pFillColor, sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL));
  // Render cell background.
  //
  UINT32  CellWidth  = SWM_RECT_WIDTH (pCell->CellBounds);
  UINT32  CellHeight = SWM_RECT_HEIGHT (pCell->CellBounds);

  mUITSWM->BltWindow (
             mUITSWM,
             mClientImageHandle,
             pFillColor,
             EfiBltVideoFill,
             0,
             0,
             pCell->CellBounds.Left,
             pCell->CellBounds.Top,
             CellWidth,
             CellHeight,
             CellWidth * sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL)
             );

  // Render cell highlight ring (will be the same color as the cell background if highlight is off).  Note that it's faster
  // (and visually looks better) to draw four individual line segments than to do a single large rect fill.
  //
  pCellRingColor = (CellIndex == this->m_HighlightedCell ? &gMsColorTable.ListBoxHighlightBoundColor : pFillColor);

  CellWidth  = (SWM_RECT_WIDTH (pCell->CellBounds) - (2 * UIT_LB_OUTER_BORDER_WIDTH));
  CellHeight = (SWM_RECT_HEIGHT (pCell->CellBounds) - (2 * UIT_LB_OUTER_BORDER_WIDTH));

  DrawRectangleOutline (
    (pCell->CellBounds.Left + UIT_LB_OUTER_BORDER_WIDTH),
    (pCell->CellBounds.Top  + UIT_LB_OUTER_BORDER_WIDTH),
    CellWidth,
    CellHeight,
    UIT_LB_HIGHLIGHT_RING_WIDTH,
    pCellRingColor
    );

  // If the listbox was created with a choice-indicator option flag, draw it.
  //
  if ((this->m_Flags & (UIT_LISTBOX_FLAGS_CHECKBOX | UIT_LISTBOX_FLAGS_RADIO)) != 0) {
    UINT32  IndicatorHitAreaHeight = SWM_RECT_HEIGHT (pCell->CellCheckBoxBounds);
    UINT32  IndicatorHeight;
    UINT32  IndicatorOrigY;
    UINT32  IndicatorOrigX;

    IndicatorHeight = (this->m_Flags & UIT_LISTBOX_FLAGS_RADIO) ?
                      UIT_LB_RADIO_OUTER_DIAMETER : (IndicatorHitAreaHeight / 3);
    IndicatorOrigY = pCell->CellCheckBoxBounds.Top + ((IndicatorHitAreaHeight - IndicatorHeight) / 2);
    IndicatorOrigX = pCell->CellCheckBoxBounds.Left + ((IndicatorHitAreaHeight - IndicatorHeight) / 2);

    if ((this->m_Flags & UIT_LISTBOX_FLAGS_RADIO) != 0) {
      RenderCellRadioButton (
        this,
        IndicatorOrigX,
        IndicatorOrigY,
        IndicatorHeight,
        (BOOLEAN)(CellIndex == this->m_SelectedCell)
        );
    } else {
      RenderCellCheckBox (
        this,
        IndicatorOrigX,
        IndicatorOrigY,
        IndicatorHeight,
        IndicatorHeight,
        pCell->CheckboxSelected
        );
    }
  }

  // If the listbox was created with the allow delete option flag, draw a trashcan
  //
  if ((this->m_Flags & UIT_LISTBOX_FLAGS_ALLOW_DELETE) == UIT_LISTBOX_FLAGS_ALLOW_DELETE) {
    RenderCellTrashcan (this, CellIndex);
  }

  // Prepare string blitting buffer.
  //
  pBltBuffer = (EFI_IMAGE_OUTPUT *)AllocateZeroPool (sizeof (EFI_IMAGE_OUTPUT));
  ASSERT (pBltBuffer != NULL);

  if (NULL == pBltBuffer) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  pBltBuffer->Width        = (UINT16)mUITGop->Mode->Info->HorizontalResolution;
  pBltBuffer->Height       = (UINT16)mUITGop->Mode->Info->VerticalResolution;
  pBltBuffer->Image.Screen = mUITGop;

  StringInfo->FontInfoMask = EFI_FONT_INFO_ANY_FONT;

  // TODO - for checkbox type listbox cells, how to handle text indent - indent checkbox as well?  For now
  // we keep the checkbox left-justified in the cell and the caller-specified text indent value affects the cell text only.

  // Draw cell text.
  //
  mUITSWM->StringToWindow (
             mUITSWM,
             mClientImageHandle,
             EFI_HII_OUT_FLAG_CLIP |
             EFI_HII_OUT_FLAG_CLIP_CLEAN_X | EFI_HII_OUT_FLAG_CLIP_CLEAN_Y |
             EFI_HII_IGNORE_LINE_BREAK | EFI_HII_DIRECT_TO_SCREEN,
             pCell->pCellText,
             StringInfo,
             &pBltBuffer,
             pCell->CellTextBounds.Left,
             pCell->CellTextBounds.Top,
             NULL,
             NULL,
             NULL
             );

Exit:

  if (NULL != pBltBuffer) {
    FreePool (pBltBuffer);
  }

  if (NULL != StringInfo) {
    FreePool (StringInfo);
  }

  return Status;
}

static
VOID
ShiftCellBounds (
  IN CellDisplayInfo  *Cell,
  IN INT32            OffsetY
  )
{
  Cell->CellBounds.Top        += OffsetY;
  Cell->CellBounds.Bottom     += OffsetY;
  Cell->CellTextBounds.Top    += OffsetY;
  Cell->CellTextBounds.Bottom += OffsetY;
}

static
VOID
EnsureDropDownHighlightVisible (
  IN ListBox  *this
  )
{
  UINT32  LastVisible;
  UINT32  MaximumFirst;

  if ((this->m_DropDownVisibleCellCount == 0) ||
      (this->m_HighlightedCell >= this->m_NumberOfCells))
  {
    return;
  }

  LastVisible = this->m_DropDownFirstVisibleCell +
                this->m_DropDownVisibleCellCount - 1;
  if (this->m_HighlightedCell < this->m_DropDownFirstVisibleCell) {
    this->m_DropDownFirstVisibleCell = this->m_HighlightedCell;
  } else if (this->m_HighlightedCell > LastVisible) {
    this->m_DropDownFirstVisibleCell =
      this->m_HighlightedCell - this->m_DropDownVisibleCellCount + 1;
  }

  MaximumFirst = this->m_NumberOfCells - this->m_DropDownVisibleCellCount;
  if (this->m_DropDownFirstVisibleCell > MaximumFirst) {
    this->m_DropDownFirstVisibleCell = MaximumFirst;
  }
}

static
EFI_STATUS
CalculateDropDownPopup (
  IN ListBox  *this
  )
{
  UINT32  CellHeight;
  UINT32  RowsAbove;
  UINT32  RowsBelow;
  UINT32  PopupTop;
  UINT32  ScreenHeight;

  if ((this->m_NumberOfCells == 0) || (NULL == mUITGop) ||
      (NULL == mUITGop->Mode) || (NULL == mUITGop->Mode->Info))
  {
    return EFI_NOT_READY;
  }

  CellHeight = SWM_RECT_HEIGHT (this->m_pCells[0].CellBounds);
  if (CellHeight == 0) {
    return EFI_INVALID_PARAMETER;
  }

  ScreenHeight = mUITGop->Mode->Info->VerticalResolution;
  RowsAbove    = (this->m_ListBoxBounds.Top > 0) ?
                 ((UINT32)this->m_ListBoxBounds.Top / CellHeight) : 0;
  RowsBelow = ((UINT32)this->m_ListBoxBounds.Bottom + 1 < ScreenHeight) ?
              ((ScreenHeight - (UINT32)this->m_ListBoxBounds.Bottom - 1) / CellHeight) : 0;

  if ((RowsBelow >= this->m_NumberOfCells) || (RowsBelow >= RowsAbove)) {
    this->m_DropDownVisibleCellCount = MIN (RowsBelow, this->m_NumberOfCells);
    PopupTop                         = (UINT32)this->m_ListBoxBounds.Bottom + 1;
  } else {
    this->m_DropDownVisibleCellCount = MIN (RowsAbove, this->m_NumberOfCells);
    PopupTop                         = (UINT32)this->m_ListBoxBounds.Top -
                                       (this->m_DropDownVisibleCellCount * CellHeight);
  }

  if (this->m_DropDownVisibleCellCount == 0) {
    return EFI_UNSUPPORTED;
  }

  this->m_DropDownFirstVisibleCell = 0;
  EnsureDropDownHighlightVisible (this);
  SWM_RECT_INIT2 (
    this->m_DropDownPopupBounds,
    this->m_ListBoxBounds.Left,
    PopupTop,
    SWM_RECT_WIDTH (this->m_ListBoxBounds),
    this->m_DropDownVisibleCellCount * CellHeight
    );

  return EFI_SUCCESS;
}

static
EFI_STATUS
SaveDropDownBackground (
  IN ListBox  *this
  )
{
  EFI_STATUS  Status;
  UINTN       Width;
  UINTN       Height;
  UINTN       PixelCount;

  Width  = SWM_RECT_WIDTH (this->m_DropDownPopupBounds);
  Height = SWM_RECT_HEIGHT (this->m_DropDownPopupBounds);
  if ((Width == 0) || (Height == 0) || (Height > (MAX_UINTN / Width))) {
    return EFI_BAD_BUFFER_SIZE;
  }

  PixelCount = Width * Height;
  if (PixelCount > (MAX_UINTN / sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL))) {
    return EFI_BAD_BUFFER_SIZE;
  }

  this->m_DropDownBackground = AllocatePool (
                                 PixelCount * sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL)
                                 );
  if (NULL == this->m_DropDownBackground) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = mUITSWM->BltWindow (
                      mUITSWM,
                      mClientImageHandle,
                      this->m_DropDownBackground,
                      EfiBltVideoToBltBuffer,
                      this->m_DropDownPopupBounds.Left,
                      this->m_DropDownPopupBounds.Top,
                      0,
                      0,
                      Width,
                      Height,
                      Width * sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL)
                      );
  if (EFI_ERROR (Status)) {
    FreePool (this->m_DropDownBackground);
    this->m_DropDownBackground = NULL;
    return Status;
  }

  this->m_DropDownBackgroundValid = TRUE;
  return EFI_SUCCESS;
}

static
VOID
RestoreDropDownBackground (
  IN ListBox  *this
  )
{
  UINTN  Width;
  UINTN  Height;

  if (this->m_DropDownBackgroundValid &&
      (NULL != this->m_DropDownBackground))
  {
    Width  = SWM_RECT_WIDTH (this->m_DropDownPopupBounds);
    Height = SWM_RECT_HEIGHT (this->m_DropDownPopupBounds);
    mUITSWM->BltWindow (
               mUITSWM,
               mClientImageHandle,
               this->m_DropDownBackground,
               EfiBltBufferToVideo,
               0,
               0,
               this->m_DropDownPopupBounds.Left,
               this->m_DropDownPopupBounds.Top,
               Width,
               Height,
               Width * sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL)
               );
  }

  if (NULL != this->m_DropDownBackground) {
    FreePool (this->m_DropDownBackground);
  }

  this->m_DropDownBackground      = NULL;
  this->m_DropDownBackgroundValid = FALSE;
}

static
EFI_STATUS
OpenDropDown (
  IN ListBox  *this
  )
{
  EFI_STATUS  Status;

  this->m_HighlightedCell = this->m_SelectedCell;
  Status                  = CalculateDropDownPopup (this);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = SaveDropDownBackground (this);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  this->m_DropDownExpanded  = TRUE;
  this->Base.DrawOnTop      = TRUE;
  this->Base.CapturePointer = TRUE;
  this->m_CaptureIndex      = UIT_INVALID_SELECTION;
  return EFI_SUCCESS;
}

static
VOID
CloseDropDown (
  IN ListBox  *this
  )
{
  RestoreDropDownBackground (this);
  this->m_DropDownExpanded  = FALSE;
  this->Base.DrawOnTop      = FALSE;
  this->Base.CapturePointer = FALSE;
  this->m_CaptureIndex      = UIT_INVALID_SELECTION;
}

static
VOID
RenderDropDownCell (
  IN ListBox  *this,
  IN UINT32   CellIndex,
  IN UINT32   Top,
  IN BOOLEAN  Highlighted
  )
{
  CellDisplayInfo  SavedCell;
  UINT32           SavedHighlight;
  INT32            OffsetY;

  if (CellIndex >= this->m_NumberOfCells) {
    return;
  }

  CopyMem (&SavedCell, &this->m_pCells[CellIndex], sizeof (SavedCell));
  OffsetY = (INT32)Top - (INT32)this->m_pCells[CellIndex].CellBounds.Top;
  ShiftCellBounds (&this->m_pCells[CellIndex], OffsetY);
  SavedHighlight          = this->m_HighlightedCell;
  this->m_HighlightedCell = Highlighted ? CellIndex : UIT_INVALID_SELECTION;
  RenderCell (this, CellIndex);
  CopyMem (&this->m_pCells[CellIndex], &SavedCell, sizeof (SavedCell));
  this->m_HighlightedCell = SavedHighlight;
}

static
VOID
RenderDropDownIndicator (
  IN ListBox  *this
  )
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *Color;
  UINT32                         CenterX;
  UINT32                         CenterY;
  UINT32                         DotSize;
  UINT32                         Index;

  DotSize = MsUiScaleByTheme (2);
  if (DotSize == 0) {
    DotSize = 1;
  }

  CenterX = (UINT32)this->m_ListBoxBounds.Right -
            (SWM_RECT_HEIGHT (this->m_ListBoxBounds) / 2);
  CenterY = (UINT32)this->m_ListBoxBounds.Top +
            (SWM_RECT_HEIGHT (this->m_ListBoxBounds) / 2);
  Color = (this->m_State == GRAYED) ?
          &gMsColorTable.ListBoxGrayoutFGColor :
          &gMsColorTable.ListBoxSelectFGColor;

  for (Index = 0; Index < 3; Index++) {
    mUITSWM->BltWindow (
               mUITSWM,
               mClientImageHandle,
               Color,
               EfiBltVideoFill,
               0,
               0,
               CenterX - (4 * DotSize) + (Index * DotSize),
               CenterY - DotSize + (Index * DotSize),
               DotSize,
               DotSize,
               0
               );
    mUITSWM->BltWindow (
               mUITSWM,
               mClientImageHandle,
               Color,
               EfiBltVideoFill,
               0,
               0,
               CenterX + (2 * DotSize) - (Index * DotSize),
               CenterY - DotSize + (Index * DotSize),
               DotSize,
               DotSize,
               0
               );
  }
}

static
VOID
RenderDropDown (
  IN ListBox  *this,
  IN BOOLEAN  DrawHighlight
  )
{
  UINT32  CellHeight;
  UINT32  Index;
  UINT32  PopupRow;
  UINT32  Top;

  if ((this->m_NumberOfCells == 0) ||
      (this->m_SelectedCell >= this->m_NumberOfCells))
  {
    return;
  }

  CellHeight = SWM_RECT_HEIGHT (this->m_pCells[0].CellBounds);
  RenderDropDownCell (
    this,
    this->m_SelectedCell,
    this->m_ListBoxBounds.Top,
    DrawHighlight
    );
  RenderDropDownIndicator (this);

  if (!this->m_DropDownExpanded) {
    return;
  }

  EnsureDropDownHighlightVisible (this);
  for (PopupRow = 0; PopupRow < this->m_DropDownVisibleCellCount; PopupRow++) {
    Index = this->m_DropDownFirstVisibleCell + PopupRow;
    if (Index >= this->m_NumberOfCells) {
      break;
    }

    Top = (UINT32)this->m_DropDownPopupBounds.Top + (PopupRow * CellHeight);
    RenderDropDownCell (this, Index, Top, (Index == this->m_HighlightedCell));
  }
}

static
OBJECT_STATE
DrawDropDown (
  IN    ListBox          *this,
  IN    BOOLEAN          DrawHighlight,
  IN    SWM_INPUT_STATE  *pInputState,
  OUT   VOID             **pSelectionContext
  )
{
  EFI_KEY_DATA  *Key;
  UINT32        Index;
  UINT32        PopupRow;
  UINT32        CellHeight;
  BOOLEAN       Pressed;
  BOOLEAN       InCollapsedBounds;
  BOOLEAN       InPopupBounds;
  UINTN         TouchX;
  UINTN         TouchY;

  if (NULL != pSelectionContext) {
    *pSelectionContext = NULL;
  }

  if (!DrawHighlight && (NULL == pInputState) && this->m_DropDownExpanded) {
    CloseDropDown (this);
  }

  if (DrawHighlight && (this->m_HighlightedCell == UIT_INVALID_SELECTION)) {
    this->m_HighlightedCell = this->m_SelectedCell;
  } else if (!DrawHighlight && !this->m_DropDownExpanded) {
    this->m_HighlightedCell = UIT_INVALID_SELECTION;
  }

  if ((NULL == pInputState) || (this->m_State == GRAYED)) {
    if ((this->m_State == GRAYED) && this->m_DropDownExpanded) {
      CloseDropDown (this);
    }

    RenderDropDown (this, DrawHighlight);
    return NORMAL;
  }

  if (this->m_NumberOfCells == 0) {
    return NORMAL;
  }

  this->m_State = NORMAL;
  if (pInputState->InputType == SWM_INPUT_TYPE_KEY) {
    Key = &pInputState->State.KeyState;
    if (!this->m_DropDownExpanded) {
      if ((Key->Key.UnicodeChar == L' ') ||
          (Key->Key.UnicodeChar == CHAR_CARRIAGE_RETURN))
      {
        if (!EFI_ERROR (OpenDropDown (this))) {
          RenderDropDown (this, DrawHighlight);
          return KEYFOCUS;
        }
      }
    } else if (Key->Key.ScanCode == SCAN_ESC) {
      CloseDropDown (this);
    } else if ((Key->Key.UnicodeChar == L' ') ||
               (Key->Key.UnicodeChar == CHAR_CARRIAGE_RETURN))
    {
      if (this->m_HighlightedCell < this->m_NumberOfCells) {
        this->m_SelectedCell = this->m_HighlightedCell;
        this->m_LastAction   = LB_ACTION_SELECT;
        CloseDropDown (this);
        this->m_State = SELECT;
        RenderDropDown (this, DrawHighlight);
        if (NULL != pSelectionContext) {
          *pSelectionContext = this->m_pSelectionContext;
        }

        return SELECT;
      }
    } else if ((Key->Key.ScanCode == SCAN_DOWN) &&
               (this->m_HighlightedCell < (this->m_NumberOfCells - 1)))
    {
      this->m_HighlightedCell++;
    } else if ((Key->Key.ScanCode == SCAN_UP) &&
               (this->m_HighlightedCell > 0))
    {
      this->m_HighlightedCell--;
    }

    RenderDropDown (this, DrawHighlight);
    return NORMAL;
  }

  if (pInputState->InputType != SWM_INPUT_TYPE_TOUCH) {
    RenderDropDown (this, DrawHighlight);
    return NORMAL;
  }

  Pressed           = (pInputState->State.TouchState.ActiveButtons == 0x01);
  TouchX            = pInputState->State.TouchState.CurrentX;
  TouchY            = pInputState->State.TouchState.CurrentY;
  InCollapsedBounds =
    (TouchX >= (UINTN)this->m_ListBoxBounds.Left) &&
    (TouchX <= (UINTN)this->m_ListBoxBounds.Right) &&
    (TouchY >= (UINTN)this->m_ListBoxBounds.Top) &&
    (TouchY <= (UINTN)this->m_ListBoxBounds.Bottom);

  if (!this->m_DropDownExpanded) {
    if (Pressed && InCollapsedBounds) {
      if (!EFI_ERROR (OpenDropDown (this))) {
        RenderDropDown (this, TRUE);
        return KEYFOCUS;
      }
    }

    RenderDropDown (this, DrawHighlight);
    return NORMAL;
  }

  InPopupBounds =
    (TouchX >= (UINTN)this->m_DropDownPopupBounds.Left) &&
    (TouchX <= (UINTN)this->m_DropDownPopupBounds.Right) &&
    (TouchY >= (UINTN)this->m_DropDownPopupBounds.Top) &&
    (TouchY <= (UINTN)this->m_DropDownPopupBounds.Bottom);

  if (InCollapsedBounds) {
    if (Pressed) {
      CloseDropDown (this);
    }
  } else if (InPopupBounds) {
    CellHeight = SWM_RECT_HEIGHT (this->m_pCells[0].CellBounds);
    PopupRow   = (UINT32)((TouchY - this->m_DropDownPopupBounds.Top) / CellHeight);
    Index      = this->m_DropDownFirstVisibleCell + PopupRow;
    if (Index < this->m_NumberOfCells) {
      this->m_HighlightedCell = Index;
      if (Pressed) {
        this->m_CaptureIndex = Index;
      } else if (this->m_CaptureIndex == Index) {
        this->m_SelectedCell = Index;
        this->m_LastAction   = LB_ACTION_SELECT;
        CloseDropDown (this);
        this->m_State = SELECT;
        RenderDropDown (this, DrawHighlight);
        if (NULL != pSelectionContext) {
          *pSelectionContext = this->m_pSelectionContext;
        }

        return SELECT;
      }
    } else if (!Pressed && (this->m_CaptureIndex != UIT_INVALID_SELECTION)) {
      this->m_CaptureIndex = UIT_INVALID_SELECTION;
    }
  } else if (Pressed || (this->m_CaptureIndex != UIT_INVALID_SELECTION)) {
    CloseDropDown (this);
  }

  RenderDropDown (this, DrawHighlight);
  return NORMAL;
}

static
OBJECT_STATE
Draw (
  IN    ListBox          *this,
  IN    BOOLEAN          DrawHighlight,
  IN    SWM_INPUT_STATE  *pInputState,
  OUT   VOID             **pSelectionContext
  )
{
  UINT32          Index;
  VOID            *Context      = NULL;
  BOOLEAN         RefreshCtl    = TRUE;
  TOUCH_LOCATION  TouchLocation = LocationNone;

  if ((this->m_Flags & UIT_LISTBOX_FLAGS_DROPDOWN) != 0) {
    return DrawDropDown (this, DrawHighlight, pInputState, pSelectionContext);
  }

  DEBUG ((DEBUG_INFO, "Listbox Draw - Sel=%d, this=%p, Highlight=%d, Input=%p, HighCell=%d\n", this->m_SelectedCell, this, (UINT32)DrawHighlight, pInputState, this->m_HighlightedCell));
  // Clear the cell highlight if we aren't asked to draw it.
  //
  if ((FALSE == DrawHighlight) && (UIT_INVALID_SELECTION != this->m_HighlightedCell)) {
    // Clear the currently highlighted index.
    //
    this->m_HighlightedCell = UIT_INVALID_SELECTION;
  }

  // Select an initial highlight cell if the listbox control should now be highlighted and there isn't a highlighted cell.
  //
  if ((TRUE == DrawHighlight) && (UIT_INVALID_SELECTION == this->m_HighlightedCell)) {
    // Set this to be the highlighted cell.
    this->m_HighlightedCell = this->m_SelectedCell;
  }

  // If there is no user input state, simply draw all listbox cells then exit.
  //
  if ((NULL == pInputState) || (this->m_State == GRAYED)) {
    DEBUG ((DEBUG_INFO, "Listbox Draw 3- Sel=%d, this=%p, Highlight=%d, HighlightCel=%d, Num=%d\n", this->m_SelectedCell, this, (UINT32)DrawHighlight, this->m_HighlightedCell, this->m_NumberOfCells));
    for (Index = 0; Index < this->m_NumberOfCells; Index++) {
      RenderCell (this, Index);
    }

    goto Exit;
  }

  this->m_State = NORMAL;

  // If we received user keyboard input, process that here. Vertical lists use up/down;
  // horizontal radio lists use left/right. Enter and Space select the highlighted cell.
  //
  if (SWM_INPUT_TYPE_KEY == pInputState->InputType) {
    EFI_KEY_DATA  *pKey = &pInputState->State.KeyState;

    // If the ListBox was created with the checkbox option flag, toggle the checkbox select state.
    //
    if (L' ' == pKey->Key.UnicodeChar) {
      if (UIT_INVALID_SELECTION != this->m_HighlightedCell) {
        // Selected cell becomes the highlighted cell.
        this->m_SelectedCell = this->m_HighlightedCell;
      }

      if (UIT_INVALID_SELECTION != this->m_SelectedCell) {
        // Indicate that the control is in a select state.
        //
        this->m_LastAction = (UIT_LISTBOX_FLAGS_CHECKBOX == (this->m_Flags & UIT_LISTBOX_FLAGS_CHECKBOX)) ?
                             LB_ACTION_TOGGLE :
                             ((this->m_Flags & UIT_LISTBOX_FLAGS_RADIO) ? LB_ACTION_SELECT : LB_ACTION_NONE);
        Context       = this->m_pSelectionContext;
        this->m_State = SELECT;
      }
    }

    if (this->m_Flags & UIT_LISTBOX_FLAGS_ORDERED_LIST) {
      if (L'+' == pKey->Key.UnicodeChar) {
        if (UIT_INVALID_SELECTION != this->m_HighlightedCell) {
          // Selected cell becomes the highlighted cell.
          //
          this->m_SelectedCell = this->m_HighlightedCell;
        }

        // Indicate that the control is in a select state.
        //
        if (UIT_INVALID_SELECTION != this->m_SelectedCell) {
          this->m_LastAction = LB_ACTION_MOVE;
          this->m_SourceCell = this->m_SelectedCell;
          if (this->m_SelectedCell > 0) {
            this->m_Direction       = LB_MOVE_UP;
            this->m_SelectedCell   -= 1;
            this->m_TargetCell      = this->m_SelectedCell;
            this->m_HighlightedCell = this->m_SelectedCell;
          }

          Context       = this->m_pSelectionContext;
          this->m_State = SELECT;
        }
      }

      if (L'-' == pKey->Key.UnicodeChar) {
        if (UIT_INVALID_SELECTION != this->m_HighlightedCell) {
          // Selected cell becomes the highlighted cell.
          //
          this->m_SelectedCell = this->m_HighlightedCell;
        }

        // Indicate that the control is in a select state.
        //
        if (UIT_INVALID_SELECTION != this->m_SelectedCell) {
          this->m_LastAction = LB_ACTION_MOVE;
          this->m_SourceCell = this->m_SelectedCell;
          if (this->m_SelectedCell < (this->m_NumberOfCells - 1)) {
            this->m_Direction       = LB_MOVE_DOWN;
            this->m_SelectedCell   += 1;
            this->m_TargetCell      = this->m_SelectedCell;
            this->m_HighlightedCell = this->m_SelectedCell;
          }

          Context       = this->m_pSelectionContext;
          this->m_State = SELECT;
        }
      }
    }

    if (CHAR_CARRIAGE_RETURN == pKey->Key.UnicodeChar) {
      if (UIT_INVALID_SELECTION != this->m_HighlightedCell) {
        // Selected cell becomes the highlighted cell.
        //
        this->m_SelectedCell = this->m_HighlightedCell;
      }

      // Indicate that the control is in a select state.
      //
      this->m_LastAction = LB_ACTION_SELECT;
      if (this->m_Flags & UIT_LISTBOX_FLAGS_ORDERED_LIST) {
        if (UIT_INVALID_SELECTION != this->m_SelectedCell) {
          this->m_LastAction = LB_ACTION_BOOT;
        }
      }

      Context       = this->m_pSelectionContext;
      this->m_State = SELECT;
    } else if (((this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) && (SCAN_RIGHT == pKey->Key.ScanCode)) ||
               (!(this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) && (SCAN_DOWN == pKey->Key.ScanCode)))
    {
      // Move cell selection forward, stopping at the end of the list of cells.
      this->m_HighlightedCell++;
      if (this->m_HighlightedCell >= this->m_NumberOfCells) {
        this->m_HighlightedCell = (this->m_NumberOfCells - 1);
      }
    } else if (((this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) && (SCAN_LEFT == pKey->Key.ScanCode)) ||
               (!(this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) && (SCAN_UP == pKey->Key.ScanCode)))
    {
      // Move cell selection backward, stopping at the start of the list of cells.
      if (this->m_HighlightedCell > 0) {
        this->m_HighlightedCell--;
      }
    } else if (SCAN_DELETE == pKey->Key.ScanCode) {
      if (this->m_Flags & UIT_LISTBOX_FLAGS_ALLOW_DELETE) {
        // Indicate that the control is in a select state.
        //
        this->m_LastAction = LB_ACTION_DELETE;
        this->m_TargetCell = this->m_SelectedCell;
        Context            = this->m_pSelectionContext;
        this->m_State      = SELECT;
      }
    }

    // Some navigation lists represent live views rather than deferred choices.
    // Let their container react as soon as directional navigation changes cell.
    //
    if ((this->m_Flags & UIT_LISTBOX_FLAGS_SELECT_ON_NAVIGATION) &&
        (((this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) &&
          ((SCAN_LEFT == pKey->Key.ScanCode) || (SCAN_RIGHT == pKey->Key.ScanCode))) ||
         (!(this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) &&
          ((SCAN_UP == pKey->Key.ScanCode) || (SCAN_DOWN == pKey->Key.ScanCode)))) &&
        (this->m_HighlightedCell < this->m_NumberOfCells) &&
        (this->m_SelectedCell != this->m_HighlightedCell))
    {
      this->m_SelectedCell = this->m_HighlightedCell;
      this->m_LastAction   = LB_ACTION_SELECT;
      Context              = this->m_pSelectionContext;
      this->m_State        = SELECT;
    }

    // Render all cells to visually reflect their current state.
    //
    DEBUG ((DEBUG_INFO, "Listbox Draw 2- Sel=%d, this=%p, Highlight=%d, HighlightCel=%d, Num=%d\n", this->m_SelectedCell, this, (UINT32)DrawHighlight, this->m_HighlightedCell, this->m_NumberOfCells));
    for (Index = 0; Index < this->m_NumberOfCells; Index++) {
      RenderCell (this, Index);
    }

    // We're done, exit.
    //
    goto Exit;
  }

  // If we've gotten this far and the remaining user input type isn't touch, there's nothing for us to do.
  //
  if (SWM_INPUT_TYPE_TOUCH != pInputState->InputType) {
    goto Exit;
  }

  // Remove cell highlighting (if it's set).
  //
  this->m_HighlightedCell = UIT_INVALID_SELECTION;

  // Scan through all cells and update state (by default each is in a normal, non-selected state).
  //
  for (Index = 0; Index < this->m_NumberOfCells; Index++) {
    TouchLocation = QueryPointerLocation (this, pInputState, Index);

    if (LocationNone != TouchLocation) {
      break;
    }
  }

  if (Index >= this->m_NumberOfCells) {
    Index                   = UIT_INVALID_SELECTION;
    this->m_CaptureLocation = LocationNone;
  }

  if (LocationNone != this->m_CaptureLocation) {
    // Capture Pointer in effect
    switch (this->m_CaptureLocation) {
      case LocationCheckbox:
      case LocationTrashcan:
        if (pInputState->State.TouchState.ActiveButtons == 0x01) {
          if ((Index != this->m_CaptureIndex) && (UIT_INVALID_SELECTION != this->m_SelectedCell)) {
            this->m_SelectedCell = UIT_INVALID_SELECTION;
          } else {
            if ((Index == this->m_CaptureIndex) && (UIT_INVALID_SELECTION == this->m_SelectedCell)) {
              this->m_SelectedCell = Index;
            } else {
              RefreshCtl = FALSE;
            }
          }
        } else {
          if (Index == this->m_CaptureIndex) {
            this->m_SelectedCell = Index;
            if (LocationTrashcan == this->m_CaptureLocation) {
              this->m_LastAction = LB_ACTION_DELETE;
            } else if ((this->m_Flags & UIT_LISTBOX_FLAGS_RADIO) != 0) {
              this->m_LastAction = LB_ACTION_SELECT;
            } else {
              this->m_LastAction = LB_ACTION_TOGGLE;
            }

            this->m_State = SELECT;
          }

          Context                 = this->m_pSelectionContext;
          this->m_CaptureLocation = LocationNone;
        }

        break;

      case LocationListbox:
        if (pInputState->State.TouchState.ActiveButtons == 0x01) {
          if (Index != this->m_CaptureIndex) {
            this->m_SelectedCell = Index;
            this->m_CaptureIndex = Index;
          } else {
            RefreshCtl = FALSE;
          }
        } else {
          if (this->m_SelectedCell != UIT_INVALID_SELECTION) {
            this->m_LastAction   = LB_ACTION_NONE;
            this->m_SelectedCell = Index;
            this->m_TargetCell   = Index;
            if (this->m_Flags & UIT_LISTBOX_FLAGS_ORDERED_LIST) {
              this->m_LastAction = LB_ACTION_NONE;
              if (this->m_TargetCell == this->m_SourceCell) {
                // SWIPE LEFT for BOOT?
                if ((this->m_CapturePointX > pInputState->State.TouchState.CurrentX) &&
                    (128 < (this->m_CapturePointX - pInputState->State.TouchState.CurrentX)))
                {
                  this->m_LastAction = LB_ACTION_BOOT;
                }

                // BUG 10861 Remove Swipe right for delete.  Remove #if to restore delete by swipe
 #if 0
                // SWIPE RIGHT for DELETE ?  (only allowed if entry is can be deleted)
                if (this->m_pCells[this->m_SourceCell].TrashcanEnabled) {
                  if ((this->m_CapturePointX < pInputState->State.TouchState.CurrentX) &&
                      (128 < (pInputState->State.TouchState.CurrentX - this->m_CapturePointX)))
                  {
                    this->m_LastAction = LB_ACTION_DELETE;
                  }
                }

 #endif
              } else {
                this->m_LastAction = LB_ACTION_MOVE;
              }
            } else {
              this->m_LastAction = LB_ACTION_SELECT;
            }

            this->m_State = SELECT;
          }

          this->m_CaptureLocation = LocationNone;
          Context                 = this->m_pSelectionContext;
        }

        break;

      case LocationNone:
      default:
        DEBUG ((DEBUG_ERROR, "ERROR - Invalid location in listbox processing. Location=%d\n", this->m_CaptureLocation));
        //               ASSERT(FALSE);
        break;
    }
  } else if (pInputState->State.TouchState.ActiveButtons == 0x01) {
    // First Touch event
    switch (TouchLocation) {
      case LocationListbox:
        this->m_CapturePointX = pInputState->State.TouchState.CurrentX;
      // Fall trough
      case LocationCheckbox:
      case LocationTrashcan:
        // Select the current cell.
        //
        this->m_SelectedCell    = Index;
        this->m_SourceCell      = Index;
        this->m_TargetCell      = Index;
        this->m_CaptureLocation = TouchLocation;
        this->m_CaptureIndex    = Index;
        break;

      case LocationNone:    // Discard touch events outside the region
        RefreshCtl = FALSE;
      default:
        break;
    }
  }

  if (pInputState->State.TouchState.ActiveButtons == 0x00) {
    // Clear capture mode on any up event
    this->m_CaptureLocation = LocationNone;
  }

  // Now render each cell, except on repeated down events with no change
  //
  if (RefreshCtl) {
    for (Index = 0; Index < this->m_NumberOfCells; Index++) {
      RenderCell (this, Index);
    }
  }

Exit:
  DEBUG ((DEBUG_INFO, "Exit Listbox - State = %d, Sel=%d\n", this->m_State, this->m_SelectedCell));

  // Return selected context to the caller.
  //
  if (NULL != pSelectionContext) {
    *pSelectionContext = Context;
  }

  return this->m_State;
}

static
EFI_STATUS
SetControlBounds (
  IN ListBox   *this,
  IN SWM_RECT  Bounds
  )
{
  EFI_STATUS  Status = EFI_SUCCESS;
  UINTN       Index;
  INT32       XOffset = (Bounds.Left - this->m_ListBoxBounds.Left);
  INT32       YOffset = (Bounds.Top - this->m_ListBoxBounds.Top);

  if (this->m_DropDownExpanded) {
    CloseDropDown (this);
  }

  // Translate (and possibly truncate) the current label bounding box.
  //
  CopyMem (&this->m_ListBoxBounds, &Bounds, sizeof (SWM_RECT));
  for (Index = 0; Index < this->m_NumberOfCells; Index++) {
    this->m_pCells[Index].CellBounds.Left           += XOffset;
    this->m_pCells[Index].CellBounds.Right          += XOffset;
    this->m_pCells[Index].CellBounds.Top            += YOffset;
    this->m_pCells[Index].CellBounds.Bottom         += YOffset;
    this->m_pCells[Index].CellTextBounds.Left       += XOffset;
    this->m_pCells[Index].CellTextBounds.Right      += XOffset;
    this->m_pCells[Index].CellTextBounds.Top        += YOffset;
    this->m_pCells[Index].CellTextBounds.Bottom     += YOffset;
    this->m_pCells[Index].CellCheckBoxBounds.Left   += XOffset;
    this->m_pCells[Index].CellCheckBoxBounds.Right  += XOffset;
    this->m_pCells[Index].CellCheckBoxBounds.Top    += YOffset;
    this->m_pCells[Index].CellCheckBoxBounds.Bottom += YOffset;
    if (this->m_pCells[Index].TrashcanEnabled) {
      this->m_pCells[Index].CellTrashcanBounds.Left   += XOffset;
      this->m_pCells[Index].CellTrashcanBounds.Right  += XOffset;
      this->m_pCells[Index].CellTrashcanBounds.Top    += YOffset;
      this->m_pCells[Index].CellTrashcanBounds.Bottom += YOffset;
    }
  }

  return Status;
}

static
EFI_STATUS
GetControlBounds (
  IN  ListBox   *this,
  OUT SWM_RECT  *pBounds
  )
{
  EFI_STATUS  Status = EFI_SUCCESS;

  CopyMem (pBounds, &this->m_ListBoxBounds, sizeof (SWM_RECT));

  return Status;
}

static
EFI_STATUS
SetControlState (
  IN ListBox       *this,
  IN OBJECT_STATE  State
  )
{
  if ((State == GRAYED) && this->m_DropDownExpanded) {
    CloseDropDown (this);
  }

  this->m_State = State;
  return EFI_SUCCESS;
}

static
OBJECT_STATE
GetControlState (
  IN ListBox  *this
  )
{
  return this->m_State;
}

static
EFI_STATUS
CopySettings (
  IN ListBox  *this,
  IN ListBox  *prev
  )
{
  if (this->m_DropDownExpanded) {
    CloseDropDown (this);
  }

  this->m_SelectedCell = prev->m_SelectedCell;
  if ((UIT_INVALID_SELECTION != this->m_SelectedCell) &&
      (this->m_SelectedCell >= this->m_NumberOfCells))
  {
    this->m_SelectedCell = this->m_NumberOfCells - 1;
  }

  this->m_HighlightedCell = prev->m_HighlightedCell;
  if ((UIT_INVALID_SELECTION != this->m_HighlightedCell) &&
      (this->m_HighlightedCell >= this->m_NumberOfCells))
  {
    this->m_HighlightedCell = this->m_SelectedCell;
  }

  this->Base.DrawOnTop      = FALSE;
  this->Base.CapturePointer = FALSE;
  this->m_CaptureIndex      = UIT_INVALID_SELECTION;
  DEBUG ((DEBUG_INFO, "Listbox CopySettings. Selected=%d, Highlighted=%d\n", this->m_SelectedCell, this->m_HighlightedCell));
  return EFI_SUCCESS;
}

//////////////////////////////////////////////////////////////////////////////
//
//
static
VOID
Ctor (
  IN ListBox                        *this,
  IN SWM_RECT                       CellBox,
  IN UINT32                         Flags,
  IN EFI_FONT_INFO                  *FontInfo,
  IN UINT32                         CellTextXOffset,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *NormalColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *HoverColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *SelectColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *GrayOutColor,
  IN UIT_LB_CELLDATA                *CellData,
  IN VOID                           *pSelectionContext
  )
{
  UINT32    Index;
  SWM_RECT  Rect;
  UINT32    MaxGlyphDescent;
  UINT32    CheckBoxHitAreaWidth = 0;
  UINT32    TrashcanHitAreaWidth = 0;
  BOOLEAN   Horizontal;

  // Initialize variables.
  //
  this->m_FontInfo = DupFontInfo (FontInfo);
  if (NULL == this->m_FontInfo) {
    goto Exit;
  }

  this->m_NormalColor  = *NormalColor;
  this->m_HoverColor   = *HoverColor;
  this->m_SelectColor  = *SelectColor;
  this->m_GrayOutColor = *GrayOutColor;

  this->m_SelectedCell = 0;
  this->m_TargetCell   = 0;
  this->m_LastAction   = LB_ACTION_NONE;

  this->m_HighlightedCell          = UIT_INVALID_SELECTION;
  this->m_CaptureIndex             = UIT_INVALID_SELECTION;
  this->m_Flags                    = Flags;
  this->m_DropDownExpanded         = FALSE;
  this->m_DropDownBackground       = NULL;
  this->m_DropDownBackgroundValid  = FALSE;
  this->m_DropDownFirstVisibleCell = 0;
  this->m_DropDownVisibleCellCount = 0;
  this->Base.DrawOnTop             = FALSE;
  this->Base.CapturePointer        = FALSE;
  this->m_pSelectionContext        = pSelectionContext;
  this->m_State                    = NORMAL;

  // Determine how many listbox entries (cells) and allocate space to store details.  At the same time
  // calculate the overall control's outer bounds.
  //
  for (this->m_NumberOfCells = 0; CellData[this->m_NumberOfCells].CellText != NULL; this->m_NumberOfCells++) {
  }

  Horizontal = (BOOLEAN)((this->m_Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) != 0);

  SWM_RECT_INIT2 (
    this->m_ListBoxBounds,
    CellBox.Left,
    CellBox.Top,
    Horizontal ? (SWM_RECT_WIDTH (CellBox) * this->m_NumberOfCells) : SWM_RECT_WIDTH (CellBox),
    ((this->m_Flags & UIT_LISTBOX_FLAGS_DROPDOWN) || Horizontal) ? SWM_RECT_HEIGHT (CellBox) : (SWM_RECT_HEIGHT (CellBox) * this->m_NumberOfCells)
    );

  this->m_pCells = AllocateZeroPool (this->m_NumberOfCells * sizeof (CellDisplayInfo));
  ASSERT (NULL != this->m_pCells);

  if (NULL == this->m_pCells) {
    goto Exit;
  }

  // Capture first cell bounding rectangle.
  //
  CopyMem (&Rect, &CellBox, sizeof (SWM_RECT));

  // Iterate through cell list and compute bounding rectangle, checkbox bounding rectangle (optional) and string bitmap rectangle.
  //
  for (Index = 0; Index < this->m_NumberOfCells && CellData[Index].CellText != NULL; Index++) {
    this->m_pCells[Index].OriginalOrder    = Index;
    this->m_pCells[Index].pCellText        = AllocateCopyPool (StrSize (CellData[Index].CellText), CellData[Index].CellText);
    this->m_pCells[Index].CheckboxSelected = CellData[Index].CheckBoxSelected;
    this->m_pCells[Index].TrashcanEnabled  = CellData[Index].TrashcanEnabled;

    CopyMem (&this->m_pCells[Index].CellBounds, &Rect, sizeof (SWM_RECT));

    // If this list box has a choice indicator, reserve its hit area.
    //
    if ((this->m_Flags & (UIT_LISTBOX_FLAGS_CHECKBOX | UIT_LISTBOX_FLAGS_RADIO)) != 0) {
      SWM_RECT  *CellBounds = &this->m_pCells[Index].CellBounds;

      CheckBoxHitAreaWidth = SWM_RECT_HEIGHT (*CellBounds);

      SWM_RECT_INIT2 (
        this->m_pCells[Index].CellCheckBoxBounds,
        CellBounds->Left,
        CellBounds->Top,
        CheckBoxHitAreaWidth,
        SWM_RECT_HEIGHT (*CellBounds)
        );
    }

    // If this is a checkbox type ListBox, compute the checkbox bounding rectangle.
    //
    if (UIT_LISTBOX_FLAGS_ALLOW_DELETE == (this->m_Flags & UIT_LISTBOX_FLAGS_ALLOW_DELETE)) {
      SWM_RECT  *CellBounds = &this->m_pCells[Index].CellBounds;

      TrashcanHitAreaWidth = SWM_RECT_HEIGHT (*CellBounds);

      SWM_RECT_INIT2 (
        this->m_pCells[Index].CellTrashcanBounds,
        CellBounds->Right - TrashcanHitAreaWidth,
        CellBounds->Top,
        TrashcanHitAreaWidth,
        SWM_RECT_HEIGHT (*CellBounds)
        );
    }

    // Calculate cell text bounding rectangle (cell text should be vertically centered in the cell, accounting for the maximum font glyph descent).  Also,
    // the text may be indented from the left edge of the cell.
    //
    CopyMem (&this->m_pCells[Index].CellTextBounds, &Rect, sizeof (SWM_RECT));

    // Offset for the checkbox if one exists.
    //
    this->m_pCells[Index].CellTextBounds.Left  += (CheckBoxHitAreaWidth + CellTextXOffset);
    this->m_pCells[Index].CellTextBounds.Right -= TrashcanHitAreaWidth;
    if (((this->m_Flags & UIT_LISTBOX_FLAGS_DROPDOWN) != 0) &&
        (SWM_RECT_WIDTH (this->m_pCells[Index].CellTextBounds) > SWM_RECT_HEIGHT (CellBox)))
    {
      this->m_pCells[Index].CellTextBounds.Right -= SWM_RECT_HEIGHT (CellBox);
    }

    GetTextStringBitmapSize (
      CellData[Index].CellText,
      FontInfo,
      TRUE,
      EFI_HII_OUT_FLAG_CLIP |
      EFI_HII_OUT_FLAG_CLIP_CLEAN_X | EFI_HII_OUT_FLAG_CLIP_CLEAN_Y |
      EFI_HII_IGNORE_LINE_BREAK,
      &this->m_pCells[Index].CellTextBounds,
      &MaxGlyphDescent
      );

    UINT32  CellHeight   = SWM_RECT_HEIGHT (this->m_pCells[Index].CellBounds);
    UINT32  StringWidth  = SWM_RECT_WIDTH (this->m_pCells[Index].CellTextBounds);
    UINT32  StringHeight = SWM_RECT_HEIGHT (this->m_pCells[Index].CellTextBounds);

    SWM_RECT_INIT2 (
      this->m_pCells[Index].CellTextBounds,
      this->m_pCells[Index].CellTextBounds.Left,
      this->m_pCells[Index].CellTextBounds.Top + (((CellHeight - StringHeight) / 2) + MaxGlyphDescent),
      StringWidth,
      StringHeight + MaxGlyphDescent
      );

    // Increment to the next cell position.
    //
    if (Horizontal) {
      Rect.Left  += SWM_RECT_WIDTH (CellBox);
      Rect.Right += SWM_RECT_WIDTH (CellBox);
    } else {
      Rect.Top    += SWM_RECT_HEIGHT (CellBox);
      Rect.Bottom += SWM_RECT_HEIGHT (CellBox);
    }
  }

  // Member Variables
  this->Base.ControlType = LISTBOX;

  // Functions.
  //
  this->Base.Draw             = (DrawFunctionPtr) &Draw;
  this->Base.SetControlBounds = (SetControlBoundsFunctionPtr) &SetControlBounds;
  this->Base.GetControlBounds = (GetControlBoundsFunctionPtr) &GetControlBounds;
  this->Base.SetControlState  = (SetControlStateFunctionPtr) &SetControlState;
  this->Base.GetControlState  = (GetControlStateFunctionPtr) &GetControlState;
  this->Base.CopySettings     = (CopySettingsFunctionPtr) &CopySettings;

  this->GetSelectedCellIndex = &GetSelectedCellIndex;
  this->SetSelectedCellIndex = &SetSelectedCellIndex;

Exit:

  return;
}

static
VOID
Dtor (
  VOID  *this
  )
{
  UINTN  Index;

  ListBox  *privthis = (ListBox *)this;

  if (NULL != privthis->m_DropDownBackground) {
    CloseDropDown (privthis);
  }

  if (NULL != privthis->m_pCells) {
    for (Index = 0; Index < privthis->m_NumberOfCells; Index++) {
      if (NULL != privthis->m_pCells[Index].pCellText) {
        FreePool (privthis->m_pCells[Index].pCellText);
      }
    }
  }

  if (NULL != privthis->m_pCells) {
    FreePool (privthis->m_pCells);
  }

  if (NULL != privthis->m_FontInfo) {
    FreePool (privthis->m_FontInfo);
  }

  if (NULL != privthis) {
    FreePool (privthis);
  }

  return;
}

//////////////////////////////////////////////////////////////////////////////
// Public
//
ListBox *
new_ListBox (
  IN UINT32                         OrigX,
  IN UINT32                         OrigY,
  IN UINT32                         CellWidth,
  IN UINT32                         CellHeight,
  IN UINT32                         Flags,
  IN EFI_FONT_INFO                  *FontInfo,
  IN UINT32                         CellTextXOffset,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *NormalColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *HoverColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *SelectColor,
  IN EFI_GRAPHICS_OUTPUT_BLT_PIXEL  *GrayOutColor,
  IN UIT_LB_CELLDATA                *CellData,
  IN VOID                           *pSelectionContext
  )
{
  SWM_RECT  Rect;

  // Validate caller arguments.
  //
  ASSERT (
    NULL != FontInfo && NULL != NormalColor && NULL != HoverColor &&
    NULL != SelectColor && NULL != GrayOutColor && NULL != CellData
    );
  if ((NULL == FontInfo) || (NULL == NormalColor) || (NULL == HoverColor) ||
      (NULL == SelectColor) || (NULL == GrayOutColor) || (NULL == CellData) ||
      (NULL == CellData[0].CellText) || (CellWidth == 0) || (CellHeight == 0))
  {
    return NULL;
  }

  if (((Flags & UIT_LISTBOX_FLAGS_DROPDOWN) != 0) &&
      ((Flags & (UIT_LISTBOX_FLAGS_ORDERED_LIST |
                 UIT_LISTBOX_FLAGS_ALLOW_DELETE |
                 UIT_LISTBOX_FLAGS_CHECKBOX |
                 UIT_LISTBOX_FLAGS_RADIO)) != 0))
  {
    return NULL;
  }

  if (((Flags & UIT_LISTBOX_FLAGS_RADIO) != 0) &&
      ((Flags & (UIT_LISTBOX_FLAGS_ORDERED_LIST |
                 UIT_LISTBOX_FLAGS_ALLOW_DELETE |
                 UIT_LISTBOX_FLAGS_CHECKBOX)) != 0))
  {
    return NULL;
  }

  if (((Flags & UIT_LISTBOX_FLAGS_HORIZONTAL) != 0) &&
      ((Flags & UIT_LISTBOX_FLAGS_RADIO) == 0))
  {
    return NULL;
  }

  ListBox  *LB = (ListBox *)AllocateZeroPool (sizeof (ListBox));

  ASSERT (NULL != LB);

  if (NULL != LB) {
    LB->Ctor      = &Ctor;
    LB->Base.Dtor = &Dtor;

    SWM_RECT_INIT2 (
      Rect,
      OrigX,
      OrigY,
      CellWidth,
      CellHeight
      );

    LB->Ctor (
          LB,
          Rect,
          Flags,
          FontInfo,
          CellTextXOffset,
          NormalColor,
          HoverColor,
          SelectColor,
          GrayOutColor,
          CellData,
          pSelectionContext
          );

    if ((NULL == LB->m_FontInfo) || (NULL == LB->m_pCells)) {
      LB->Base.Dtor (LB);
      LB = NULL;
    }
  }

  return LB;
}

VOID
delete_ListBox (
  IN ListBox  *this
  )
{
  if (NULL != this) {
    this->Base.Dtor ((VOID *)this);
  }
}
