// uiImageView — Windows (D2D1) implementation (MVP, copy-owned)
#include "uipriv_windows.hpp"
#include "ui_imageview.h"

struct uiImageView {
	uiWindowsControl c;
	HWND hwnd;
	uiImageViewContentMode mode;

	// D2D resources we own
	ID2D1HwndRenderTarget *rt;
	ID2D1Bitmap *bmp;
};

uiWindowsControlAllDefaultsExceptDestroy(uiImageView)

static void uiImageViewDestroy(uiControl *c)
{
	uiImageView *v = uiImageView(c);
	if (v->bmp) { v->bmp->Release(); v->bmp = NULL; }
	if (v->rt)  { v->rt->Release();  v->rt  = NULL; }
	uiFreeControl(uiControl(v));
}

static void compute_target_rect(float vw, float vh, float iw, float ih, uiImageViewContentMode mode, D2D1_RECT_F *dst)
{
	if (iw <= 0 || ih <= 0 || vw <= 0 || vh <= 0) { *dst = D2D1::RectF(0,0,0,0); return; }
	float sx = vw / iw, sy = vh / ih;
	float s;
	switch (mode) {
	case uiImageViewContentCenter: s = 1.0f; break;
	case uiImageViewContentFit:    s = min(sx, sy); break;
	case uiImageViewContentFill:   s = max(sx, sy); break;
	default: s = min(sx, sy); break;
	}
	float dw = iw * s, dh = ih * s;
	float dx = (vw - dw) * 0.5f, dy = (vh - dh) * 0.5f;
	*dst = D2D1::RectF(dx, dy, dx + dw, dy + dh);
}

static LRESULT CALLBACK handler(uiWindowsControl *c, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	uiImageView *v = (uiImageView *) c;
	switch (uMsg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		BeginPaint(v->hwnd, &ps);

		if (v->rt == NULL)
			v->rt = makeHWNDRenderTarget(v->hwnd);

		if (v->rt) {
			v->rt->BeginDraw();
			v->rt->Clear(D2D1::ColorF(D2D1::ColorF::Transparent));
			if (v->bmp) {
				RECT rc; uiWindowsEnsureGetClientRect(v->hwnd, &rc);
				float vw = (float)(rc.right - rc.left);
				float vh = (float)(rc.bottom - rc.top);
				D2D1_SIZE_F sz = v->bmp->GetSize();
				D2D1_RECT_F dst;
				compute_target_rect(vw, vh, sz.width, sz.height, v->mode, &dst);
				v->rt->DrawBitmap(v->bmp, dst, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
			}
			v->rt->EndDraw();
		}

		EndPaint(v->hwnd, &ps);
		return 0;
	}
	case WM_SIZE:
		if (v->rt) {
			RECT rc; uiWindowsEnsureGetClientRect(v->hwnd, &rc);
			v->rt->Resize(D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top));
		}
		break;
	}
	return uiWindowsControlDefaultHandler(c, uMsg, wParam, lParam);
}

uiImageView *uiNewImageView(void)
{
	uiImageView *v = uiWindowsNewControl(uiImageView);
	v->mode = uiImageViewContentFit;
	v->rt = NULL;
	v->bmp = NULL;

	// Static child window; libui will parent and position it.
	DWORD exstyle = 0;
	DWORD style = WS_CHILD | WS_VISIBLE;
	v->hwnd = uiWindowsEnsureCreateControlHWND(exstyle, L"STATIC", L"", style, 0, 0, 0, 64, 64, v, TRUE);

	uiWindowsRegisterWM_PAINTHandler(v, handler);
	return v;
}

void uiImageViewSetContentMode(uiImageView *v, uiImageViewContentMode mode)
{
	v->mode = mode;
	InvalidateRect(v->hwnd, NULL, TRUE);
}

// Helper expected to be available in libui to convert uiImage -> ID2D1Bitmap
// If not available, this can be implemented by creating an IWICFormatConverter
// from a suitable IWICBitmap within uiImage and calling CreateBitmapFromWicBitmap().
extern "C" ID2D1Bitmap *uiprivImageToD2DBitmap(uiImage *img, ID2D1RenderTarget *rt);

void uiImageViewSetImage(uiImageView *v, const uiImage *image)
{
	if (v->bmp) { v->bmp->Release(); v->bmp = NULL; }

	if (image == NULL) {
		InvalidateRect(v->hwnd, NULL, TRUE);
		return;
	}

	if (v->rt == NULL)
		v->rt = makeHWNDRenderTarget(v->hwnd);

	if (v->rt != NULL) {
		v->bmp = uiprivImageToD2DBitmap((uiImage *)image, v->rt);
	}
	InvalidateRect(v->hwnd, NULL, TRUE);
}
