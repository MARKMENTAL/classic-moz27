/* ***** BEGIN LICENSE BLOCK *****
 * Version: MPL 1.1/GPL 2.0/LGPL 2.1
 *
 * The contents of this file are subject to the Mozilla Public License Version
 * 1.1 (the "License"); you may not use this file except in compliance with
 * the License. You may obtain a copy of the License at
 * http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License
 * for the specific language governing rights and limitations under the
 * License.
 *
 * The Original Code mozilla.org code.
 *
 * The Initial Developer of the Original Code Christopher Blizzard
 * <blizzard@mozilla.org>.  Portions created by the Initial Developer
 * are Copyright (C) 2001 the Initial Developer. All Rights Reserved.
 *
 * Contributor(s):
 *
 * Alternatively, the contents of this file may be used under the terms of
 * either the GNU General Public License Version 2 or later (the "GPL"), or
 * the GNU Lesser General Public License Version 2.1 or later (the "LGPL"),
 * in which case the provisions of the GPL or the LGPL are applicable instead
 * of those above. If you wish to allow use of your version of this file only
 * under the terms of either the GPL or the LGPL, and not to allow others to
 * use your version of this file under the terms of the MPL, indicate your
 * decision by deleting the provisions above and replace them with the notice
 * and other provisions required by the GPL or the LGPL. If you do not delete
 * the provisions above, a recipient may use your version of this file under
 * the terms of any one of the MPL, the GPL or the LGPL.
 *
 * ***** END LICENSE BLOCK ***** */

#include "nsScrollbar.h"
#include "mozcontainer.h"
#include <gdk/gdkx.h>
#include <gtk/gtkhscrollbar.h>
#include <gtk/gtkvscrollbar.h>
#include <gtk/gtkrange.h>
#include <string.h>
#include "nsCOMPtr.h"
#include "nsIPref.h"
#include "nsIServiceManager.h"
#include "nsString.h"

static const char kNativeScrollbarPalettePref[] =
  "browser.chrome.classic.nativeScrollbarPalette";

/* callbacks from widgets */
static void value_changed_cb (GtkAdjustment *adjustment, gpointer data);
static int PR_CALLBACK palette_pref_changed_cb (const char *aPref, void *aClosure);
static gboolean palette_expose_cb (GtkWidget *aWidget, GdkEventExpose *aEvent,
                                   gpointer aClosure);

static PRInt32 HexValue(char aChar)
{
  if (aChar >= '0' && aChar <= '9')
    return aChar - '0';
  if (aChar >= 'a' && aChar <= 'f')
    return aChar - 'a' + 10;
  if (aChar >= 'A' && aChar <= 'F')
    return aChar - 'A' + 10;
  return -1;
}

static PRBool ParsePaletteColor(const char *&aCursor, GdkColor &aColor)
{
  const char *p = aCursor;
  if (*p == '|')
    ++p;
  if (*p != '#' || p[1] == '\0' || p[2] == '\0' || p[3] == '\0' ||
      p[4] == '\0' || p[5] == '\0' || p[6] == '\0')
    return PR_FALSE;
  PRInt32 r1 = HexValue(p[1]), r2 = HexValue(p[2]);
  PRInt32 g1 = HexValue(p[3]), g2 = HexValue(p[4]);
  PRInt32 b1 = HexValue(p[5]), b2 = HexValue(p[6]);
  if (r1 < 0 || r2 < 0 || g1 < 0 || g2 < 0 || b1 < 0 || b2 < 0)
    return PR_FALSE;
  aColor.red = (guint16)((r1 << 4 | r2) * 0x101);
  aColor.green = (guint16)((g1 << 4 | g2) * 0x101);
  aColor.blue = (guint16)((b1 << 4 | b2) * 0x101);
  aCursor = p + 7;
  return PR_TRUE;
}

static PRBool SameColor(const GdkColor &aA, const GdkColor &aB)
{
  return aA.red == aB.red && aA.green == aB.green && aA.blue == aB.blue;
}

static GdkColor MixColor(const GdkColor &aA, const GdkColor &aB, float aAmount)
{
  GdkColor result;
  result.pixel = 0;
  result.red = (guint16)(aA.red + (aB.red - aA.red) * aAmount);
  result.green = (guint16)(aA.green + (aB.green - aA.green) * aAmount);
  result.blue = (guint16)(aA.blue + (aB.blue - aA.blue) * aAmount);
  return result;
}

static void SetColor(GdkGC *aGC, const GdkColor &aColor)
{
  gdk_gc_set_rgb_fg_color(aGC, &aColor);
}

static void FillRect(GdkDrawable *aDrawable, GdkGC *aGC,
                     const GdkColor &aColor,
                     PRInt32 aX, PRInt32 aY, PRInt32 aW, PRInt32 aH)
{
  if (aW <= 0 || aH <= 0)
    return;
  SetColor(aGC, aColor);
  gdk_draw_rectangle(aDrawable, aGC, TRUE, aX, aY, aW, aH);
}

static void DrawBeveledRect(GdkDrawable *aDrawable, GdkGC *aGC,
                            const GdkColor &aFace,
                            const GdkColor &aOuterTL,
                            const GdkColor &aInnerTL,
                            const GdkColor &aOuterBR,
                            const GdkColor &aInnerBR,
                            PRInt32 aX, PRInt32 aY, PRInt32 aW, PRInt32 aH)
{
  if (aW <= 0 || aH <= 0)
    return;
  FillRect(aDrawable, aGC, aFace, aX, aY, aW, aH);
  if (aW < 3 || aH < 3)
    return;

  SetColor(aGC, aOuterTL);
  gdk_draw_line(aDrawable, aGC, aX, aY, aX + aW - 1, aY);
  gdk_draw_line(aDrawable, aGC, aX, aY, aX, aY + aH - 1);

  SetColor(aGC, aOuterBR);
  gdk_draw_line(aDrawable, aGC, aX + aW - 1, aY, aX + aW - 1, aY + aH - 1);
  gdk_draw_line(aDrawable, aGC, aX, aY + aH - 1, aX + aW - 1, aY + aH - 1);

  if (aW > 4 && aH > 4) {
    SetColor(aGC, aInnerTL);
    gdk_draw_line(aDrawable, aGC, aX + 1, aY + 1,
                  aX + aW - 2, aY + 1);
    gdk_draw_line(aDrawable, aGC, aX + 1, aY + 1,
                  aX + 1, aY + aH - 2);

    SetColor(aGC, aInnerBR);
    gdk_draw_line(aDrawable, aGC, aX + aW - 2, aY + 1,
                  aX + aW - 2, aY + aH - 2);
    gdk_draw_line(aDrawable, aGC, aX + 1, aY + aH - 2,
                  aX + aW - 2, aY + aH - 2);
  }
}

static void DrawArrow(GdkDrawable *aDrawable, GdkGC *aGC,
                      const GdkColor &aColor, GtkOrientation aOrientation,
                      PRBool aForward,
                      PRInt32 aX, PRInt32 aY, PRInt32 aW, PRInt32 aH)
{
  if (aW < 6 || aH < 6)
    return;
  GdkPoint points[3];
  PRInt32 cx = aX + aW / 2;
  PRInt32 cy = aY + aH / 2;
  if (aOrientation == GTK_ORIENTATION_VERTICAL) {
    PRInt32 halfW = aW / 5;
    if (halfW < 3)
      halfW = 3;
    if (halfW > aW / 2 - 1)
      halfW = aW / 2 - 1;
    PRInt32 halfH = halfW / 2 + 1;
    if (aForward) {
      points[0].x = cx; points[0].y = cy + halfH;
      points[1].x = cx - halfW; points[1].y = cy - halfH;
      points[2].x = cx + halfW; points[2].y = cy - halfH;
    } else {
      points[0].x = cx; points[0].y = cy - halfH;
      points[1].x = cx - halfW; points[1].y = cy + halfH;
      points[2].x = cx + halfW; points[2].y = cy + halfH;
    }
  } else {
    PRInt32 halfH = aH / 5;
    if (halfH < 3)
      halfH = 3;
    if (halfH > aH / 2 - 1)
      halfH = aH / 2 - 1;
    PRInt32 halfW = halfH / 2 + 1;
    if (aForward) {
      points[0].x = cx + halfW; points[0].y = cy;
      points[1].x = cx - halfW; points[1].y = cy - halfH;
      points[2].x = cx - halfW; points[2].y = cy + halfH;
    } else {
      points[0].x = cx - halfW; points[0].y = cy;
      points[1].x = cx + halfW; points[1].y = cy - halfH;
      points[2].x = cx + halfW; points[2].y = cy + halfH;
    }
  }
  SetColor(aGC, aColor);
  gdk_draw_polygon(aDrawable, aGC, TRUE, points, 3);
}

nsScrollbar::nsScrollbar(PRBool aIsVertical)
{
  if (aIsVertical)
    mOrientation = GTK_ORIENTATION_VERTICAL;
  else
    mOrientation = GTK_ORIENTATION_HORIZONTAL;

  mWidget     = nsnull;
  mAdjustment = nsnull;
  mPaintMode = PAINT_NATIVE;
  mPalettePrefRegistered = PR_FALSE;
  memset(mColors, 0, sizeof(mColors));
}

nsScrollbar::~nsScrollbar()
{
}

NS_IMPL_ADDREF_INHERITED(nsScrollbar, nsCommonWidget)
NS_IMPL_RELEASE_INHERITED(nsScrollbar, nsCommonWidget)
NS_IMPL_QUERY_INTERFACE2(nsScrollbar, nsIScrollbar, nsIWidget)

// nsIWidget

NS_IMETHODIMP
nsScrollbar::Create(nsIWidget        *aParent,
                    const nsRect     &aRect,
                    EVENT_CALLBACK   aHandleEventFunction,
                    nsIDeviceContext *aContext,
                    nsIAppShell      *aAppShell,
                    nsIToolkit       *aToolkit,
                    nsWidgetInitData *aInitData)
{
  return NativeCreate(aParent, nsnull, aRect, aHandleEventFunction,
		      aContext, aAppShell, aToolkit, aInitData);
}

NS_IMETHODIMP
nsScrollbar::Create(nsNativeWidget aParent,
                    const nsRect     &aRect,
                    EVENT_CALLBACK   aHandleEventFunction,
                    nsIDeviceContext *aContext,
                    nsIAppShell      *aAppShell,
                    nsIToolkit       *aToolkit,
                    nsWidgetInitData *aInitData)
{
  return NativeCreate(nsnull, aParent, aRect, aHandleEventFunction,
		      aContext, aAppShell, aToolkit, aInitData);
}

NS_IMETHODIMP
nsScrollbar::Destroy(void)
{
  if (mIsDestroyed)
    return NS_OK;

  LOG(("nsScrollbar::Destroy [%p]\n", (void *)this));
  mIsDestroyed = PR_TRUE;

  if (mPalettePrefRegistered) {
    nsCOMPtr<nsIPref> prefs = do_GetService(NS_PREF_CONTRACTID);
    if (prefs)
      prefs->UnregisterCallback(kNativeScrollbarPalettePref,
                                palette_pref_changed_cb, this);
    mPalettePrefRegistered = PR_FALSE;
  }

  NativeShow(PR_FALSE);

  if (mWidget) {
    gtk_widget_destroy(mWidget);
    mWidget = NULL;
    // this is just a ref into the widget above
    mAdjustment = NULL;
  }

  OnDestroy();

  return NS_OK;
}

NS_IMETHODIMP
nsScrollbar::IsVisible(PRBool & aState)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::ConstrainPosition(PRBool aAllowSlop, PRInt32 *aX, PRInt32 *aY)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::Move(PRInt32 aX, PRInt32 aY)
{
  if (aX == mBounds.x && aY == mBounds.y)
    return NS_OK;

  LOG(("nsScrollbar::Move [%p] %d %d\n", (void *)this,
       aX, aY));

  mBounds.x = aX;
  mBounds.y = aY;

  // If the bounds aren't sane then don't actually move the window.
  // It will be moved to the proper position when the bounds become
  // sane.
  if (AreBoundsSane())
    moz_container_move(MOZ_CONTAINER(gtk_widget_get_parent(mWidget)),
		       mWidget, aX, aY, mBounds.width, mBounds.height);

  return NS_OK;
}

NS_IMETHODIMP
nsScrollbar::Enable(PRBool aState)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::SetFocus(PRBool aRaise)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

nsIFontMetrics*
nsScrollbar::GetFont(void)
{
  return nsnull;
}

NS_IMETHODIMP
nsScrollbar::SetFont(const nsFont &aFont)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::Invalidate(PRBool aIsSynchronous)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::Invalidate(const nsRect & aRect, PRBool aIsSynchronous)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::Update()
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::SetColorMap(nsColorMap *aColorMap)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::Scroll(PRInt32 aDx, PRInt32 aDy, nsRect *aClipRect)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

void*
nsScrollbar::GetNativeData(PRUint32 aDataType)
{
  return nsnull;
}

NS_IMETHODIMP
nsScrollbar::SetTitle(const nsString& aTitle)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::SetMenuBar(nsIMenuBar * aMenuBar)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::ShowMenuBar(PRBool aShow)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::WidgetToScreen(const nsRect& aOldRect, nsRect& aNewRect)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::ScreenToWidget(const nsRect& aOldRect, nsRect& aNewRect)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::BeginResizingChildren(void)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::EndResizingChildren(void)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}

NS_IMETHODIMP
nsScrollbar::CaptureRollupEvents(nsIRollupListener * aListener,
                                 PRBool aDoCapture,
                                 PRBool aConsumeRollupEvent)
{
  return NS_ERROR_NOT_IMPLEMENTED;
}


// nsIScrollbar

NS_IMETHODIMP
nsScrollbar::SetMaxRange(PRUint32 aEndRange)
{
  if (mAdjustment) {
    mAdjustment->upper = aEndRange;
    gtk_adjustment_changed(mAdjustment);
  }

  return NS_OK;
}

NS_IMETHODIMP
nsScrollbar::GetMaxRange(PRUint32& aMaxRange)
{
  if (mAdjustment)
    aMaxRange = (PRUint32)mAdjustment->upper;
  else
    aMaxRange = 0;
  
  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::SetPosition(PRUint32 aPos)
{
  if (mAdjustment && (PRUint32)mAdjustment->value != aPos) {
    mAdjustment->value = (gdouble)aPos;
    gtk_adjustment_changed(mAdjustment);
  }
  
  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::GetPosition(PRUint32& aPos)
{
  if (mAdjustment)
    aPos = (PRUint32)mAdjustment->value;
  else
    aPos = 0;

  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::SetThumbSize(PRUint32 aSize)
{
  if (mAdjustment) {
    mAdjustment->page_increment = aSize;
    mAdjustment->page_size = aSize;
    gtk_adjustment_changed(mAdjustment);
  }

  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::GetThumbSize(PRUint32& aSize)
{
  if (mAdjustment)
    aSize = (PRUint32)mAdjustment->page_size;
  else
    aSize = 0;

  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::SetLineIncrement(PRUint32 aSize)
{
  if (mAdjustment) {
    mAdjustment->step_increment = aSize;
    gtk_adjustment_changed(mAdjustment);
  }

  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::GetLineIncrement(PRUint32& aSize)
{
  if (mAdjustment)
    aSize = (PRUint32)mAdjustment->step_increment;
  else 
    aSize = 0;

  return NS_OK;
}


NS_IMETHODIMP
nsScrollbar::SetParameters(PRUint32 aMaxRange, PRUint32 aThumbSize,
			   PRUint32 aPosition, PRUint32 aLineIncrement)
{
  if (mAdjustment) {
    mAdjustment->lower = 0;
    mAdjustment->upper = aMaxRange;
    mAdjustment->page_size = aThumbSize;
    mAdjustment->page_increment = aThumbSize;
    mAdjustment->step_increment = aLineIncrement;
    gtk_adjustment_changed(mAdjustment);
  }

  return NS_OK;
}


// we assume that this will ONLY be called when updating from scrolling
NS_IMETHODIMP
nsScrollbar::SetBounds (const nsRect &aRect)
{
  LOG(("nsScrollbar::SetBounds [%p] %d %d %d %d\n",
	 (void *)this, aRect.x, aRect.y,
       aRect.width, aRect.height));

  if (mWidget) {
    LOG(("widget allocation %d %d %d %d\n",
	 mWidget->allocation.x,
	 mWidget->allocation.y,
	 mWidget->allocation.width,
	 mWidget->allocation.height));
    nsCommonWidget::SetBounds(aRect);
    
    // update the x/y with our new sizes
    mWidget->allocation.x = aRect.x;
    mWidget->allocation.y = aRect.y;
    
    moz_container_scroll_update (MOZ_CONTAINER(gtk_widget_get_parent(mWidget)),
				 mWidget, aRect.x, aRect.y);
  }
  return NS_OK;
}

nsresult
nsScrollbar::NativeCreate(nsIWidget        *aParent,
			  nsNativeWidget    aNativeParent,
			  const nsRect     &aRect,
			  EVENT_CALLBACK    aHandleEventFunction,
			  nsIDeviceContext *aContext,
			  nsIAppShell      *aAppShell,
			  nsIToolkit       *aToolkit,
			  nsWidgetInitData *aInitData)
{
  // initialize all the common bits of this class
  BaseCreate(aParent, aRect, aHandleEventFunction, aContext,
	     aAppShell, aToolkit, aInitData);

  // and do our common creation
  CommonCreate(aParent, aNativeParent);

  // save our bounds
  mBounds = aRect;

  // find our parent window
  GdkWindow *parentWindow;
  if (aParent)
    parentWindow = GDK_WINDOW(aParent->GetNativeData(NS_NATIVE_WINDOW));
  else
    parentWindow = GDK_WINDOW(aNativeParent);

  if (!parentWindow)
    return NS_ERROR_FAILURE;

  // use the parent window to find the parent widget
  gpointer user_data;
  gdk_window_get_user_data(parentWindow, &user_data);

  if (!user_data)
    return NS_ERROR_FAILURE;

  // our parent widget
  GtkWidget *parentWidget = GTK_WIDGET(user_data);

  // create the right widget
  if (mOrientation == GTK_ORIENTATION_VERTICAL)
    mWidget = gtk_vscrollbar_new(NULL);
  else
    mWidget = gtk_hscrollbar_new(NULL);

  // set the parent of the scrollbar to be the gdk window of the
  // parent window.
  gtk_widget_set_parent_window(mWidget, parentWindow);

  // add this widget to the parent window, assuming it's a container
  // of course.
  moz_container_put(MOZ_CONTAINER(parentWidget), mWidget,
		    mBounds.x, mBounds.y);

  // and realize the widget
  gtk_widget_realize(mWidget);

  // resize so that everything is set to the right dimensions
  Resize(mBounds.width, mBounds.height, PR_FALSE);

  // get a handle to the adjustment for later use - this doesn't
  // addref
  mAdjustment = gtk_range_get_adjustment(GTK_RANGE(mWidget));

  // add a label so we can get back here if we need to
  g_object_set_data(G_OBJECT(mAdjustment), "nsScrollbar",
		    this);

  // add a callback so we will get value changes
  g_signal_connect(G_OBJECT(mAdjustment), "value_changed",
		   G_CALLBACK(value_changed_cb), this);

  g_signal_connect_after(G_OBJECT(mWidget), "expose_event",
                         G_CALLBACK(palette_expose_cb), this);

  nsCOMPtr<nsIPref> prefs = do_GetService(NS_PREF_CONTRACTID);
  if (prefs &&
      NS_SUCCEEDED(prefs->RegisterCallback(kNativeScrollbarPalettePref,
                                           palette_pref_changed_cb, this)))
    mPalettePrefRegistered = PR_TRUE;
  LoadPalette();

  LOG(("nsScrollbar [%p] %s %p %lx\n", (void *)this,
       (mOrientation == GTK_ORIENTATION_VERTICAL)
       ? "vertical" : "horizontal", 
       (void *)mWidget, GDK_WINDOW_XWINDOW(mWidget->window)));
  LOG(("\tparent was %p %lx\n", (void *)parentWindow,
       GDK_WINDOW_XWINDOW(parentWindow)));
  
  return NS_OK;
}

void
nsScrollbar::LoadPalette(void)
{
  mPaintMode = PAINT_NATIVE;
  nsCOMPtr<nsIPref> prefs = do_GetService(NS_PREF_CONTRACTID);
  if (!prefs)
    return;
  nsXPIDLCString value;
  if (NS_SUCCEEDED(prefs->GetCharPref(kNativeScrollbarPalettePref,
                                      getter_Copies(value))))
    ApplyPalette(value.get());
}

void
nsScrollbar::ApplyPalette(const char *aValue)
{
  mPaintMode = PAINT_NATIVE;
  if (!aValue || !*aValue)
    return;

  if (!strncmp(aValue, "system", 6) &&
      (aValue[6] == '\0' || aValue[6] == '|')) {
    mPaintMode = PAINT_SYSTEM;
    return;
  }

  const char *bar = strchr(aValue, '|');
  if (!bar)
    return;

  GdkColor colors[COLOR_COUNT];
  const char *p = bar + 1;
  for (PRInt32 i = 0; i < COLOR_COUNT; ++i) {
    if (!ParsePaletteColor(p, colors[i]))
      return;
    if (i < COLOR_COUNT - 1) {
      if (*p != '|')
        return;
      ++p;
    }
  }
  if (*p != '\0')
    return;

  memcpy(mColors, colors, sizeof(mColors));
  mPaintMode = PAINT_CUSTOM;
}

void
nsScrollbar::OnPaletteChanged(void)
{
  LoadPalette();
  if (mWidget)
    gtk_widget_queue_draw(mWidget);
}

void
nsScrollbar::PaintThemedScrollbar(GdkEventExpose *aEvent)
{
  (void)aEvent;
  if (!mWidget || !mWidget->window || mPaintMode == PAINT_NATIVE)
    return;

  GdkColor colors[COLOR_COUNT];
  if (mPaintMode == PAINT_SYSTEM) {
    GtkStyle *style = mWidget->style;
    if (!style)
      return;
    colors[COLOR_FACE] = style->bg[GTK_STATE_NORMAL];
    colors[COLOR_ALT] = style->bg[GTK_STATE_ACTIVE];
    if (SameColor(colors[COLOR_FACE], colors[COLOR_ALT]))
      colors[COLOR_ALT] = MixColor(colors[COLOR_FACE],
                                   style->fg[GTK_STATE_NORMAL], 0.12f);
    colors[COLOR_TEXT] = style->fg[GTK_STATE_NORMAL];
    colors[COLOR_LIGHT] = style->light[GTK_STATE_NORMAL];
    colors[COLOR_HIGHLIGHT] = style->light[GTK_STATE_NORMAL];
    colors[COLOR_DARK] = style->dark[GTK_STATE_NORMAL];
    colors[COLOR_SHADOW] = style->dark[GTK_STATE_NORMAL];
    colors[COLOR_ACCENT] = style->bg[GTK_STATE_SELECTED];
    colors[COLOR_ACCENT_TEXT] = style->fg[GTK_STATE_SELECTED];
  } else {
    memcpy(colors, mColors, sizeof(colors));
  }

  GdkGC *gc = gdk_gc_new(mWidget->window);
  if (!gc)
    return;

  PRInt32 ox = GTK_WIDGET_NO_WINDOW(mWidget) ? mWidget->allocation.x : 0;
  PRInt32 oy = GTK_WIDGET_NO_WINDOW(mWidget) ? mWidget->allocation.y : 0;
  PRInt32 w = mWidget->allocation.width;
  PRInt32 h = mWidget->allocation.height;
  if (w <= 0 || h <= 0) {
    g_object_unref(gc);
    return;
  }

  GtkRange *range = GTK_RANGE(mWidget);
  PRBool vertical = (mOrientation == GTK_ORIENTATION_VERTICAL);
  PRInt32 total = vertical ? h : w;
  PRInt32 stepper = vertical ? w : h;
  if (stepper * 2 > total)
    stepper = total / 2;
  PRBool startStepper = range->has_stepper_a || range->has_stepper_b;
  PRBool endStepper = range->has_stepper_c || range->has_stepper_d;
  PRInt32 trackStart = startStepper ? stepper : 0;
  PRInt32 trackEnd = total - (endStepper ? stepper : 0);
  if (trackEnd <= trackStart) {
    trackStart = 0;
    trackEnd = total;
  }

  FillRect(mWidget->window, gc, colors[COLOR_ALT],
           ox, oy, w, h);

  if (vertical) {
    if (startStepper) {
      DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                      colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                      colors[COLOR_DARK], colors[COLOR_SHADOW],
                      ox, oy, w, stepper);
      DrawArrow(mWidget->window, gc, colors[COLOR_TEXT],
                mOrientation, FALSE, ox, oy, w, stepper);
    }
    if (endStepper) {
      DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                      colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                      colors[COLOR_DARK], colors[COLOR_SHADOW],
                      ox, oy + h - stepper, w, stepper);
      DrawArrow(mWidget->window, gc, colors[COLOR_TEXT],
                mOrientation, TRUE, ox, oy + h - stepper, w, stepper);
    }
  } else {
    if (startStepper) {
      DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                      colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                      colors[COLOR_DARK], colors[COLOR_SHADOW],
                      ox, oy, stepper, h);
      DrawArrow(mWidget->window, gc, colors[COLOR_TEXT],
                mOrientation, FALSE, ox, oy, stepper, h);
    }
    if (endStepper) {
      DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                      colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                      colors[COLOR_DARK], colors[COLOR_SHADOW],
                      ox + w - stepper, oy, stepper, h);
      DrawArrow(mWidget->window, gc, colors[COLOR_TEXT],
                mOrientation, TRUE, ox + w - stepper, oy, stepper, h);
    }
  }

  PRInt32 thumbStart = range->slider_start;
  PRInt32 thumbEnd = range->slider_end;
  if (thumbStart < trackStart)
    thumbStart = trackStart;
  if (thumbEnd > trackEnd)
    thumbEnd = trackEnd;
  if (thumbEnd <= thumbStart) {
    if (!mAdjustment) {
      g_object_unref(gc);
      return;
    }
    gdouble rangeVal = mAdjustment->upper - mAdjustment->lower;
    if (rangeVal <= 0 || mAdjustment->page_size <= 0) {
      g_object_unref(gc);
      return;
    }
    PRInt32 trackLen = trackEnd - trackStart;
    PRInt32 thumbLen = (PRInt32)((mAdjustment->page_size / rangeVal) *
                                 trackLen);
    PRInt32 minThumb = trackLen < 16 ? trackLen : 16;
    if (thumbLen < minThumb)
      thumbLen = minThumb;
    if (thumbLen > trackLen)
      thumbLen = trackLen;
    gdouble pos = (mAdjustment->value - mAdjustment->lower) / rangeVal;
    if (pos < 0)
      pos = 0;
    else if (pos > 1)
      pos = 1;
    PRInt32 maxStart = trackEnd - thumbLen;
    thumbStart = trackStart + (PRInt32)(pos * (maxStart - trackStart));
    thumbEnd = thumbStart + thumbLen;
  }

  if (vertical) {
    DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                    colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                    colors[COLOR_DARK], colors[COLOR_SHADOW],
                    ox, oy + thumbStart, w, thumbEnd - thumbStart);
  } else {
    DrawBeveledRect(mWidget->window, gc, colors[COLOR_FACE],
                    colors[COLOR_LIGHT], colors[COLOR_HIGHLIGHT],
                    colors[COLOR_DARK], colors[COLOR_SHADOW],
                    ox + thumbStart, oy, thumbEnd - thumbStart, h);
  }

  g_object_unref(gc);
}

void
nsScrollbar::NativeResize(PRInt32 aWidth, PRInt32 aHeight, PRBool aRepaint)
{
  LOG(("nsScrollbar::NativeResize [%p] %d %d\n", (void *)this,
       aWidth, aHeight));
  // clear our resize flag
  mNeedsResize = PR_FALSE;

  moz_container_move(MOZ_CONTAINER(gtk_widget_get_parent(mWidget)),
		     mWidget, mBounds.x, mBounds.y, aWidth, aHeight);
}
  
void
nsScrollbar::NativeResize(PRInt32 aX, PRInt32 aY,
			  PRInt32 aWidth, PRInt32 aHeight,
			  PRBool  aRepaint)
{
  LOG(("nsScrollbar::NativeResize [%p] %d %d %d %d\n", (void *)this,
       aX, aY, aWidth, aHeight));
  // clear our resize flag
  mNeedsResize = PR_FALSE;

  moz_container_move(MOZ_CONTAINER(gtk_widget_get_parent(mWidget)),
		     mWidget, aX, aY, aWidth, aHeight);
}
  
void
nsScrollbar::NativeShow (PRBool  aAction)
{
  LOG(("nsScrollbar::NativeShow [%p] %d\n", (void *)this, aAction));

  if (aAction) {
    // unset our flag now that our window has been shown
    mNeedsShow = PR_FALSE;
    gtk_widget_show(mWidget);
  }
  else {
    gtk_widget_hide(mWidget);
  }
}

void
nsScrollbar::OnValueChanged(void)
{
  LOG(("nsScrollbar::OnValueChanged [%p]\n", (void *)this));
  nsScrollbarEvent event;
  InitScrollbarEvent(event, NS_SCROLLBAR_POS);
  event.position = (PRUint32)mAdjustment->value;
  
  nsEventStatus status;
  DispatchEvent(&event, status);
}

/* static */
void
value_changed_cb (GtkAdjustment *adjustment, gpointer data)
{
  nsScrollbar *scrollbar = NS_STATIC_CAST(nsScrollbar *, data);

  scrollbar->OnValueChanged();
}

/* static */
int PR_CALLBACK
palette_pref_changed_cb (const char *aPref, void *aClosure)
{
  nsScrollbar *scrollbar = NS_STATIC_CAST(nsScrollbar *, aClosure);
  if (scrollbar)
    scrollbar->OnPaletteChanged();
  return 0;
}

/* static */
gboolean
palette_expose_cb (GtkWidget *aWidget, GdkEventExpose *aEvent,
                   gpointer aClosure)
{
  nsScrollbar *scrollbar = NS_STATIC_CAST(nsScrollbar *, aClosure);
  if (scrollbar)
    scrollbar->PaintThemedScrollbar(aEvent);
  return FALSE;
}
