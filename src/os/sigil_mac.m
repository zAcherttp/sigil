// What the app asks of macOS: read a photo the right way up, write a PNG or a movie, and ask where files go.
#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <pthread/qos.h>
#include <stdint.h>
#include <string.h>

// Puts the calling thread in the class for work a hand is waiting on.
int32_t sigil_hurry(void) { return pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0); }

static NSURL *url_of(const uint8_t *path, uint64_t len) {
    NSString *s = [[NSString alloc] initWithBytes:path length:(NSUInteger)len encoding:NSUTF8StringEncoding];
    return s.length ? [NSURL fileURLWithPath:s] : nil;
}

static NSMutableData *photo = nil;

// Reads the photo at `path`, turned upright and at most `most` pixels along its longer side.
int32_t sigil_photo_open(const uint8_t *path, uint64_t len, uint32_t most, uint32_t *w, uint32_t *h) {
    @autoreleasepool {
        *w = 0;
        *h = 0;
        NSURL *url = url_of(path, len);
        if (!url) return -1;
        CGImageSourceRef src = CGImageSourceCreateWithURL((__bridge CFURLRef)url, NULL);
        if (!src) return -1;
        NSDictionary *how = @{
            (id)kCGImageSourceCreateThumbnailFromImageAlways : @YES,
            (id)kCGImageSourceCreateThumbnailWithTransform : @YES,
            (id)kCGImageSourceThumbnailMaxPixelSize : @(most),
        };
        CGImageRef img = CGImageSourceCreateThumbnailAtIndex(src, 0, (__bridge CFDictionaryRef)how);
        CFRelease(src);
        if (!img) return -2;
        size_t iw = CGImageGetWidth(img), ih = CGImageGetHeight(img);
        NSMutableData *px = [NSMutableData dataWithLength:iw * ih * 4];
        CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef cx = CGBitmapContextCreate(px.mutableBytes, iw, ih, 8, iw * 4, rgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(rgb);
        if (!cx) { CGImageRelease(img); return -3; }
        CGContextDrawImage(cx, CGRectMake(0, 0, iw, ih), img);
        CGContextRelease(cx);
        CGImageRelease(img);
        photo = px;
        *w = (uint32_t)iw;
        *h = (uint32_t)ih;
        return 0;
    }
}

// Hands over the pixels of the photo just opened (RGBA) and lets go of them.
int32_t sigil_photo_take(uint8_t *out, uint64_t len) {
    if (!photo || photo.length != len) return -1;
    memcpy(out, photo.bytes, (size_t)len);
    photo = nil;
    return 0;
}

int32_t sigil_png_save(const uint8_t *path, uint64_t len, const uint8_t *px, uint64_t n, uint32_t w, uint32_t h) {
    @autoreleasepool {
        NSURL *url = url_of(path, len);
        if (!url || n != (uint64_t)w * h * 4 || n == 0) return -1;
        CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGDataProviderRef from = CGDataProviderCreateWithData(NULL, px, (size_t)n, NULL);
        CGImageRef img = CGImageCreate(w, h, 8, 32, (size_t)w * 4, rgb, (CGBitmapInfo)kCGImageAlphaNoneSkipLast, from, NULL, false, kCGRenderingIntentDefault);
        CGDataProviderRelease(from);
        CGColorSpaceRelease(rgb);
        if (!img) return -2;
        CGImageDestinationRef to = CGImageDestinationCreateWithURL((__bridge CFURLRef)url, CFSTR("public.png"), 1, NULL);
        bool ok = false;
        if (to) {
            CGImageDestinationAddImage(to, img, NULL);
            ok = CGImageDestinationFinalize(to);
            CFRelease(to);
        }
        CGImageRelease(img);
        return ok ? 0 : -3;
    }
}

static AVAssetWriter *writer = nil;
static AVAssetWriterInput *input = nil;
static AVAssetWriterInputPixelBufferAdaptor *feed = nil;
static int64_t shown = 0;
static uint32_t clip_w = 0, clip_h = 0, clip_fps = 60;

int32_t sigil_clip_begin(const uint8_t *path, uint64_t len, uint32_t w, uint32_t h, uint32_t fps) {
    @autoreleasepool {
        NSURL *url = url_of(path, len);
        if (!url || writer) return -1;
        // The save dialog has already asked about replacing a file of this name.
        [[NSFileManager defaultManager] removeItemAtURL:url error:nil];
        NSError *err = nil;
        AVAssetWriter *made = [AVAssetWriter assetWriterWithURL:url fileType:AVFileTypeMPEG4 error:&err];
        if (!made) return -2;
        NSDictionary *look = @{
            AVVideoCodecKey : AVVideoCodecTypeH264,
            AVVideoWidthKey : @(w),
            AVVideoHeightKey : @(h),
            AVVideoCompressionPropertiesKey : @{ AVVideoAverageBitRateKey : @(14000000), AVVideoProfileLevelKey : AVVideoProfileLevelH264HighAutoLevel },
            AVVideoColorPropertiesKey : @{
                AVVideoColorPrimariesKey : AVVideoColorPrimaries_ITU_R_709_2,
                AVVideoTransferFunctionKey : AVVideoTransferFunction_ITU_R_709_2,
                AVVideoYCbCrMatrixKey : AVVideoYCbCrMatrix_ITU_R_709_2,
            },
        };
        input = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:look];
        input.expectsMediaDataInRealTime = NO;
        feed = [AVAssetWriterInputPixelBufferAdaptor
            assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input
                                       sourcePixelBufferAttributes:@{
                                           (id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA),
                                           (id)kCVPixelBufferWidthKey : @(w),
                                           (id)kCVPixelBufferHeightKey : @(h),
                                       }];
        if (![made canAddInput:input]) { input = nil; feed = nil; return -3; }
        [made addInput:input];
        if (![made startWriting]) { input = nil; feed = nil; return -4; }
        [made startSessionAtSourceTime:kCMTimeZero];
        writer = made;
        shown = 0;
        clip_w = w;
        clip_h = h;
        clip_fps = fps;
        return 0;
    }
}

int32_t sigil_clip_frame(const uint8_t *px, uint64_t n) {
    @autoreleasepool {
        if (!writer || n != (uint64_t)clip_w * clip_h * 4) return -1;
        // The encoder falls behind now and then; wait for it, but not for ever.
        for (int i = 0; !input.readyForMoreMediaData; i++) {
            if (i > 5000 || writer.status != AVAssetWriterStatusWriting) return -2;
            [NSThread sleepForTimeInterval:0.001];
        }
        CVPixelBufferRef buf = NULL;
        if (CVPixelBufferPoolCreatePixelBuffer(NULL, feed.pixelBufferPool, &buf) != kCVReturnSuccess) return -3;
        CVPixelBufferLockBaseAddress(buf, 0);
        uint8_t *base = CVPixelBufferGetBaseAddress(buf);
        size_t row = CVPixelBufferGetBytesPerRow(buf);
        for (uint32_t y = 0; y < clip_h; y++) {
            const uint32_t *from = (const uint32_t *)(px + (size_t)y * clip_w * 4);
            uint32_t *to = (uint32_t *)(base + (size_t)y * row);
            for (uint32_t x = 0; x < clip_w; x++) {
                uint32_t c = from[x];
                to[x] = 0xFF000000u | (c & 0x0000FF00u) | ((c & 0xFFu) << 16) | ((c >> 16) & 0xFFu);
            }
        }
        CVPixelBufferUnlockBaseAddress(buf, 0);
        BOOL ok = [feed appendPixelBuffer:buf withPresentationTime:CMTimeMake(shown, (int32_t)clip_fps)];
        CVPixelBufferRelease(buf);
        shown++;
        return ok ? 0 : -4;
    }
}

int32_t sigil_clip_end(void) {
    @autoreleasepool {
        if (!writer) return -1;
        [input markAsFinished];
        dispatch_semaphore_t done = dispatch_semaphore_create(0);
        [writer finishWritingWithCompletionHandler:^{ dispatch_semaphore_signal(done); }];
        long late = dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC));
        int32_t out = (late == 0 && writer.status == AVAssetWriterStatusCompleted) ? 0 : -2;
        writer = nil;
        input = nil;
        feed = nil;
        return out;
    }
}

// Runs a save or open panel for the kinds in `ends`, such as "png;jpg". Returns the path's length in
// `out`, 0 when the hand thought better of it.
static int32_t ask(NSSavePanel *panel, const uint8_t *ends, uint64_t ends_len, uint8_t *out, uint64_t cap) {
    NSString *list = [[NSString alloc] initWithBytes:ends length:(NSUInteger)ends_len encoding:NSUTF8StringEncoding];
    NSMutableArray<UTType *> *kinds = [NSMutableArray array];
    for (NSString *end in [list componentsSeparatedByString:@";"]) {
        UTType *kind = [UTType typeWithFilenameExtension:end];
        if (kind) [kinds addObject:kind];
    }
    panel.allowedContentTypes = kinds;
    if ([panel runModal] != NSModalResponseOK) return 0;
    NSData *path = [panel.URL.path dataUsingEncoding:NSUTF8StringEncoding];
    if (!path.length || path.length > cap) return -1;
    memcpy(out, path.bytes, path.length);
    return (int32_t)path.length;
}

int32_t sigil_ask_save(const uint8_t *name, uint64_t name_len, const uint8_t *end, uint64_t end_len, uint8_t *out, uint64_t cap) {
    @autoreleasepool {
        if (!NSApp) return -1;
        NSSavePanel *panel = [NSSavePanel savePanel];
        panel.canCreateDirectories = YES;
        NSString *start = [[NSString alloc] initWithBytes:name length:(NSUInteger)name_len encoding:NSUTF8StringEncoding];
        if (start) panel.nameFieldStringValue = start;
        return ask(panel, end, end_len, out, cap);
    }
}

int32_t sigil_ask_open(const uint8_t *ends, uint64_t ends_len, uint8_t *out, uint64_t cap) {
    @autoreleasepool {
        if (!NSApp) return -1;
        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.prompt = @"Use photo";
        return ask(panel, ends, ends_len, out, cap);
    }
}

// Opens the folder a file is in, with the file picked out.
int32_t sigil_reveal(const uint8_t *path, uint64_t len) {
    @autoreleasepool {
        NSURL *url = url_of(path, len);
        if (!url) return -1;
        [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[ url ]];
        return 0;
    }
}
