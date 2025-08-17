// uiImageView — macOS (AppKit) implementation (MVP, copy-owned)
#import "uipriv_darwin.h"
#import "ui_imageview.h"

@interface uiprivImageViewHost : NSView
@property(nonatomic, strong) NSImageView *iv;
@end

@implementation uiprivImageViewHost
- (instancetype)initWithFrame:(NSRect)frame
{
	self = [super initWithFrame:frame];
	if (self) {
		_iv = [NSImageView new];
		_iv.imageFrameStyle = NSImageFrameNone;
		_iv.imageAlignment = NSImageAlignCenter;
		_iv.imageScaling = NSImageScaleProportionallyUpOrDown; // default Fit
		_iv.translatesAutoresizingMaskIntoConstraints = NO;
		[self addSubview:_iv];

		[NSLayoutConstraint activateConstraints:@[
			[_iv.leadingAnchor constraintEqualToAnchor:self.leadingAnchor],
			[_iv.trailingAnchor constraintEqualToAnchor:self.trailingAnchor],
			[_iv.topAnchor constraintEqualToAnchor:self.topAnchor],
			[_iv.bottomAnchor constraintEqualToAnchor:self.bottomAnchor],
		]];
	}
	return self;
}
@end

struct uiImageView {
	uiDarwinControl c;
	uiprivImageViewHost *host;
	NSImageView *iv;
	uiImageViewContentMode mode;
};

uiDarwinControlAllDefaultsExceptDestroy(uiImageView, host)

static void uiImageViewDestroy(uiControl *c)
{
	uiImageView *v = uiImageView(c);
	// NSImageView/NSView are ARC-managed in this file's scope; just release the control.
	[v->host release];
	uiFreeControl(uiControl(v));
}

static NSImageScaling scalingFor(uiImageViewContentMode m)
{
	switch (m) {
	case uiImageViewContentCenter: return NSImageScaleNone;
	case uiImageViewContentFit:    return NSImageScaleProportionallyUpOrDown;
	case uiImageViewContentFill:   return NSImageScaleAxesIndependently; // MVP: fill + clip
	}
	return NSImageScaleProportionallyUpOrDown;
}

uiImageView *uiNewImageView(void)
{
	uiImageView *v;

	uiDarwinNewControl(uiImageView, v);

	v->host = [[uiprivImageViewHost alloc] initWithFrame:NSZeroRect];
	v->iv = v->host.iv;
	v->mode = uiImageViewContentFit;
	[v->iv setImageScaling:scalingFor(v->mode)];
	return v;
}

void uiImageViewSetContentMode(uiImageView *v, uiImageViewContentMode mode)
{
	v->mode = mode;
	[v->iv setImageScaling:scalingFor(mode)];
	[v->iv setNeedsDisplay:YES];
}

void uiImageViewSetImage(uiImageView *v, const uiImage *image)
{
	if (image == NULL) {
		[v->iv setImage:nil];
		return;
	}
	// Copy-owned: take our own strong reference to an NSImage equivalent
	NSImage *nsimg = uiprivImageNSImage((uiImage *)image);
	// Make an explicit copy so lifetime is decoupled from uiImage (representations may share until written; acceptable for MVP)
	NSImage *owned = [nsimg copy];
	[v->iv setImage:owned];
	[owned release];
}
