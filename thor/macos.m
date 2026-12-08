#import <QuartzCore/CAMetalLayer.h>
/* the layer drawn at exactly w x h pixels, whatever the window's size on the Mac */
void thor_layer_size(void *p, int w, int h, float points_w) {
    CAMetalLayer *l = (__bridge CAMetalLayer *)p;
    l.contentsScale = (CGFloat)w / points_w;
    l.drawableSize = CGSizeMake(w, h);
}
