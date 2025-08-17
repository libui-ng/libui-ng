// uiImageView (MVP)
// Copy-owned semantics: SetImage() copies or retains an internal native image.
// Caller may free the source uiImage right after calling SetImage().

#ifndef UI_IMAGEVIEW_H
#define UI_IMAGEVIEW_H

#include "ui.h" // depends on core types (uiControl, uiImage, _UI_EXTERN)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct uiImageView uiImageView;
#define uiImageView(this) ((uiImageView *)(this))

typedef enum uiImageViewContentMode {
	uiImageViewContentCenter = 0, // 1:1 center, may clip or leave margins
	uiImageViewContentFit,        // aspect-fit (letterbox)
	uiImageViewContentFill,       // aspect-fill (crop)
} uiImageViewContentMode;

// Create a new image view control.
_UI_EXTERN uiImageView* uiNewImageView(void);

// Set image (NULL to clear).
// Internally keeps its own native image for display.
// The caller may destroy the source uiImage after this call.
// Replacing the image frees the previous internal copy automatically.
_UI_EXTERN void uiImageViewSetImage(uiImageView* iv, const uiImage* image);

// Set scaling/content mode (default: Fit).
_UI_EXTERN void uiImageViewSetContentMode(uiImageView* iv, uiImageViewContentMode mode);

#ifdef __cplusplus
}
#endif

#endif // UI_IMAGEVIEW_H
