#include "ui.h"
#include "ui_imageview.h"

static uiControl *makeMain(void)
{
	uiImageView *iv = uiNewImageView();

	// Example:
	// uiImage *img = LoadYourUiImageSomehow(); // e.g., via uiImageAppend()
	// uiImageViewSetImage(iv, img);
	// uiFreeImage(img); // safe: copy-owned

	uiImageViewSetContentMode(iv, uiImageViewContentFit); // default; explicit for clarity
	return uiControl(iv);
}

int main(void)
{
	uiInitOptions o = {0};
	const char *err = uiInit(&o);
	if (err) { uiFreeInitError(err); return 1; }

	uiWindow *w = uiNewWindow("ImageView minimal", 480, 320, 1);
	uiWindowSetMargined(w, 1);
	uiWindowSetChild(w, makeMain());
	uiControlShow(uiControl(w));
	uiMain();
	uiUninit();
	return 0;
}
