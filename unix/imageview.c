// uiImageView — GTK3 implementation (MVP, copy-owned)
#include "uipriv_unix.h"
#include "ui_imageview.h"

struct uiImageView {
	uiUnixControl c;
	GtkWidget *widget;          // actual widget exposed to libui
	GtkWidget *area;            // GtkDrawingArea for custom draw
	uiImageViewContentMode mode;
	cairo_surface_t *surface;   // owned copy for drawing (may be NULL)
};

uiUnixControlAllDefaultsExceptDestroy(uiImageView)

static void uiImageViewDestroy(uiControl *c)
{
	uiImageView *v = uiImageView(c);
	if (v->surface) {
		cairo_surface_destroy(v->surface);
		v->surface = NULL;
	}
	uiFreeControl(uiControl(v));
}

static void compute_target_rect(int viewW, int viewH, int imgW, int imgH,
	uiImageViewContentMode mode, double *dx, double *dy, double *dw, double *dh)
{
	double vw = viewW, vh = viewH, iw = imgW, ih = imgH;
	if (iw <= 0 || ih <= 0 || vw <= 0 || vh <= 0) {
		*dx = *dy = *dw = *dh = 0;
		return;
	}
	double sx = vw / iw, sy = vh / ih;
	switch (mode) {
	case uiImageViewContentCenter:
		*dw = iw; *dh = ih;
		break;
	case uiImageViewContentFit: {
		double s = sx < sy ? sx : sy;
		*dw = iw * s; *dh = ih * s;
		break;
	}
	case uiImageViewContentFill: {
		double s = sx > sy ? sx : sy;
		*dw = iw * s; *dh = ih * s;
		break;
	}
	}
	*dx = (vw - *dw) * 0.5;
	*dy = (vh - *dh) * 0.5;
}

static gboolean on_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
	uiImageView *v = uiImageView(data);
	GtkAllocation a;
	gtk_widget_get_allocation(w, &a);

	if (v->surface == NULL)
		return FALSE;

	int iw = cairo_image_surface_get_width(v->surface);
	int ih = cairo_image_surface_get_height(v->surface);

	double dx, dy, dw, dh;
	compute_target_rect(a.width, a.height, iw, ih, v->mode, &dx, &dy, &dw, &dh);

	cairo_save(cr);
	cairo_translate(cr, dx, dy);
	cairo_rectangle(cr, 0, 0, dw, dh);
	cairo_clip(cr);
	cairo_scale(cr, dw / iw, dh / ih);
	cairo_set_source_surface(cr, v->surface, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	cairo_paint(cr);
	cairo_restore(cr);
	return TRUE;
}

uiImageView *uiNewImageView(void)
{
	uiImageView *v;

	uiUnixNewControl(uiImageView, v);

	v->area = gtk_drawing_area_new();
	v->widget = v->area;
	v->mode = uiImageViewContentFit;
	v->surface = NULL;

	// Default preferred size when no image (MVP)
	gtk_widget_set_size_request(v->widget, 64, 64);

	g_signal_connect(v->area, "draw", G_CALLBACK(on_draw), v);

	return v;
}

void uiImageViewSetContentMode(uiImageView *v, uiImageViewContentMode mode)
{
	v->mode = mode;
	gtk_widget_queue_draw(v->area);
}

extern cairo_surface_t *uiprivImageAppropriateSurface(uiImage *i, GtkWidget *forWidget);

void uiImageViewSetImage(uiImageView *v, const uiImage *image)
{
	if (v->surface) {
		cairo_surface_destroy(v->surface);
		v->surface = NULL;
	}

	if (image == NULL) {
		gtk_widget_queue_draw(v->area);
		return;
	}

	// Copy-owned: create a surface suitable for drawing
	v->surface = uiprivImageAppropriateSurface((uiImage *)image, v->area);

	// Optional: keep a minimal default size when surface exists (MVP keeps 64x64)
	gtk_widget_queue_draw(v->area);
}
