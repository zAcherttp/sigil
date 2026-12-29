// What the app asks of Windows: the same calls as `sigil_mac.m`, through WIC and Media Foundation.
#include <windows.h>
#include <wincodec.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
#include <propidl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DROP(x) do { if (x) { IUnknown_Release((IUnknown *)(x)); (x) = NULL; } } while (0)

// Puts the calling thread ahead of background work, and off the slow cores.
int32_t sigil_hurry(void) {
    THREAD_POWER_THROTTLING_STATE calm = {
        .Version = THREAD_POWER_THROTTLING_CURRENT_VERSION,
        .ControlMask = THREAD_POWER_THROTTLING_EXECUTION_SPEED,
    };
    (void)SetThreadInformation(GetCurrentThread(), ThreadPowerThrottling, &calm, sizeof calm);
    return SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL) ? 0 : -1;
}

// The path as Windows wants it; the caller frees it.
static wchar_t *wide(const uint8_t *path, uint64_t len) {
    if (len == 0 || len > 32000) return NULL;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)len, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *w = calloc((size_t)n + 1, sizeof *w);
    if (w) MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)len, w, n);
    return w;
}

static IWICImagingFactory *pictures(void) {
    // Fails harmlessly when the window has already chosen the other threading model.
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IWICImagingFactory *f = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void **)&f);
    return SUCCEEDED(hr) ? f : NULL;
}

static uint32_t *photo = NULL;
static uint64_t photo_len = 0;

// How the camera was held, 1 to 8 as EXIF counts it.
static uint32_t held(IWICBitmapFrameDecode *frame) {
    uint32_t way = 1;
    IWICMetadataQueryReader *q = NULL;
    if (FAILED(IWICBitmapFrameDecode_GetMetadataQueryReader(frame, &q))) return way;
    PROPVARIANT v;
    PropVariantInit(&v);
    if (SUCCEEDED(IWICMetadataQueryReader_GetMetadataByName(q, L"System.Photo.Orientation", &v)) && v.vt == VT_UI2 && v.uiVal >= 1 && v.uiVal <= 8) way = v.uiVal;
    PropVariantClear(&v);
    DROP(q);
    return way;
}

// Reads the photo at `path`, turned upright and at most `most` pixels along its longer side.
int32_t sigil_photo_open(const uint8_t *path, uint64_t len, uint32_t most, uint32_t *w, uint32_t *h) {
    *w = 0;
    *h = 0;
    free(photo);
    photo = NULL;
    photo_len = 0;
    int32_t out = -1;
    wchar_t *name = wide(path, len);
    IWICImagingFactory *f = name ? pictures() : NULL;
    IWICBitmapDecoder *dec = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapScaler *fit = NULL;
    IWICFormatConverter *rgba = NULL;
    uint32_t *raw = NULL;
    if (!f) goto done;
    if (FAILED(IWICImagingFactory_CreateDecoderFromFilename(f, name, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec))) goto done;
    if (FAILED(IWICBitmapDecoder_GetFrame(dec, 0, &frame))) goto done;
    out = -2;
    UINT iw = 0, ih = 0;
    if (FAILED(IWICBitmapFrameDecode_GetSize(frame, &iw, &ih)) || iw == 0 || ih == 0) goto done;
    UINT big = iw > ih ? iw : ih;
    if (big > most) {
        iw = (UINT)(((uint64_t)iw * most + big / 2) / big);
        ih = (UINT)(((uint64_t)ih * most + big / 2) / big);
        if (iw == 0) iw = 1;
        if (ih == 0) ih = 1;
    }
    if (FAILED(IWICImagingFactory_CreateBitmapScaler(f, &fit))) goto done;
    if (FAILED(IWICBitmapScaler_Initialize(fit, (IWICBitmapSource *)frame, iw, ih, WICBitmapInterpolationModeFant))) goto done;
    if (FAILED(IWICImagingFactory_CreateFormatConverter(f, &rgba))) goto done;
    if (FAILED(IWICFormatConverter_Initialize(rgba, (IWICBitmapSource *)fit, &GUID_WICPixelFormat32bppPRGBA, WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom))) goto done;
    uint64_t size = (uint64_t)iw * ih * 4;
    raw = malloc((size_t)size);
    if (!raw || FAILED(IWICFormatConverter_CopyPixels(rgba, NULL, iw * 4, (UINT)size, (BYTE *)raw))) goto done;
    out = 0;
    uint32_t way = held(frame);
    bool lying = way >= 5;
    uint32_t uw = lying ? ih : iw, uh = lying ? iw : ih;
    if (way > 1) {
        uint32_t *up = malloc((size_t)size);
        if (!up) { out = -3; goto done; }
        for (uint32_t y = 0; y < uh; y++) {
            for (uint32_t x = 0; x < uw; x++) {
                uint32_t a = lying ? y : x, b = lying ? x : y;
                if (way == 2 || way == 3 || way == 7 || way == 8) a = iw - 1 - a;
                if (way == 3 || way == 4 || way == 6 || way == 7) b = ih - 1 - b;
                up[(size_t)y * uw + x] = raw[(size_t)b * iw + a];
            }
        }
        free(raw);
        raw = up;
    }
    photo = raw;
    raw = NULL;
    photo_len = size;
    *w = uw;
    *h = uh;
done:
    free(raw);
    DROP(rgba);
    DROP(fit);
    DROP(frame);
    DROP(dec);
    DROP(f);
    free(name);
    return out;
}

// Hands over the pixels of the photo just opened (RGBA) and lets go of them.
int32_t sigil_photo_take(uint8_t *out, uint64_t len) {
    if (!photo || photo_len != len) return -1;
    memcpy(out, photo, (size_t)len);
    free(photo);
    photo = NULL;
    photo_len = 0;
    return 0;
}

int32_t sigil_png_save(const uint8_t *path, uint64_t len, const uint8_t *px, uint64_t n, uint32_t w, uint32_t h) {
    if (n != (uint64_t)w * h * 4 || n == 0) return -1;
    int32_t out = -2;
    wchar_t *name = wide(path, len);
    IWICImagingFactory *f = name ? pictures() : NULL;
    IWICStream *file = NULL;
    IWICBitmapEncoder *enc = NULL;
    IWICBitmapFrameEncode *frame = NULL;
    uint8_t *row = malloc((size_t)w * 3);
    if (!f || !row) goto done;
    if (FAILED(IWICImagingFactory_CreateStream(f, &file)) || FAILED(IWICStream_InitializeFromFilename(file, name, GENERIC_WRITE))) goto done;
    out = -3;
    if (FAILED(IWICImagingFactory_CreateEncoder(f, &GUID_ContainerFormatPng, NULL, &enc))) goto done;
    if (FAILED(IWICBitmapEncoder_Initialize(enc, (IStream *)file, WICBitmapEncoderNoCache))) goto done;
    if (FAILED(IWICBitmapEncoder_CreateNewFrame(enc, &frame, NULL)) || FAILED(IWICBitmapFrameEncode_Initialize(frame, NULL))) goto done;
    WICPixelFormatGUID bgr = GUID_WICPixelFormat24bppBGR;
    if (FAILED(IWICBitmapFrameEncode_SetSize(frame, w, h)) || FAILED(IWICBitmapFrameEncode_SetPixelFormat(frame, &bgr))) goto done;
    if (!IsEqualGUID(&bgr, &GUID_WICPixelFormat24bppBGR)) goto done;
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t *from = px + (size_t)y * w * 4;
        for (uint32_t x = 0; x < w; x++) {
            row[x * 3] = from[x * 4 + 2];
            row[x * 3 + 1] = from[x * 4 + 1];
            row[x * 3 + 2] = from[x * 4];
        }
        if (FAILED(IWICBitmapFrameEncode_WritePixels(frame, 1, w * 3, w * 3, row))) goto done;
    }
    if (SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(enc))) out = 0;
done:
    free(row);
    DROP(frame);
    DROP(enc);
    DROP(file);
    DROP(f);
    free(name);
    return out;
}

// Media Foundation is missing from the N editions of Windows, so it is looked up when a movie is
// asked for; without it everything but movies still works.
static struct {
    HRESULT(WINAPI *start)(ULONG, DWORD);
    HRESULT(WINAPI *stop)(void);
    HRESULT(WINAPI *type)(IMFMediaType **);
    HRESULT(WINAPI *sample)(IMFSample **);
    HRESULT(WINAPI *buffer)(DWORD, IMFMediaBuffer **);
    HRESULT(WINAPI *writer)(LPCWSTR, IMFByteStream *, IMFAttributes *, IMFSinkWriter **);
} mf;

static FARPROC from_system(const wchar_t *dll, const char *name) {
    HMODULE m = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? GetProcAddress(m, name) : NULL;
}

static bool movies(void) {
    if (mf.writer) return true;
    mf.start = (void *)from_system(L"mfplat.dll", "MFStartup");
    mf.stop = (void *)from_system(L"mfplat.dll", "MFShutdown");
    mf.type = (void *)from_system(L"mfplat.dll", "MFCreateMediaType");
    mf.sample = (void *)from_system(L"mfplat.dll", "MFCreateSample");
    mf.buffer = (void *)from_system(L"mfplat.dll", "MFCreateMemoryBuffer");
    if (!mf.start || !mf.stop || !mf.type || !mf.sample || !mf.buffer) return false;
    mf.writer = (void *)from_system(L"mfreadwrite.dll", "MFCreateSinkWriterFromURL");
    return mf.writer != NULL;
}

static IMFSinkWriter *writer = NULL;
static DWORD stream = 0;
static int64_t shown = 0;
static uint32_t clip_w = 0, clip_h = 0, clip_fps = 60;

// A video type of the clip's size and pace, in the colours of HD video.
static IMFMediaType *kind(const GUID *sub, uint32_t w, uint32_t h, uint32_t fps) {
    IMFMediaType *t = NULL;
    if (FAILED(mf.type(&t))) return NULL;
    IMFMediaType_SetGUID(t, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    IMFMediaType_SetGUID(t, &MF_MT_SUBTYPE, sub);
    IMFMediaType_SetUINT32(t, &MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType_SetUINT64(t, &MF_MT_FRAME_SIZE, ((uint64_t)w << 32) | h);
    IMFMediaType_SetUINT64(t, &MF_MT_FRAME_RATE, ((uint64_t)fps << 32) | 1);
    IMFMediaType_SetUINT64(t, &MF_MT_PIXEL_ASPECT_RATIO, (1ull << 32) | 1);
    IMFMediaType_SetUINT32(t, &MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
    IMFMediaType_SetUINT32(t, &MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709);
    IMFMediaType_SetUINT32(t, &MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
    IMFMediaType_SetUINT32(t, &MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
    return t;
}

int32_t sigil_clip_begin(const uint8_t *path, uint64_t len, uint32_t w, uint32_t h, uint32_t fps) {
    if (writer || w == 0 || h == 0 || fps == 0 || (w | h) & 1) return -1;
    wchar_t *name = wide(path, len);
    if (!name) return -1;
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (!movies() || FAILED(mf.start(MF_VERSION, MFSTARTUP_FULL))) { free(name); return -2; }
    int32_t out = -3;
    IMFSinkWriter *made = NULL;
    IMFMediaType *to = kind(&MFVideoFormat_H264, w, h, fps), *from = kind(&MFVideoFormat_NV12, w, h, fps);
    if (!to || !from) goto done;
    IMFMediaType_SetUINT32(to, &MF_MT_AVG_BITRATE, 14000000);
    IMFMediaType_SetUINT32(to, &MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High);
    IMFMediaType_SetUINT32(from, &MF_MT_DEFAULT_STRIDE, w);
    if (FAILED(mf.writer(name, NULL, NULL, &made))) goto done;
    out = -4;
    if (FAILED(IMFSinkWriter_AddStream(made, to, &stream)) || FAILED(IMFSinkWriter_SetInputMediaType(made, stream, from, NULL))) goto done;
    if (FAILED(IMFSinkWriter_BeginWriting(made))) goto done;
    writer = made;
    made = NULL;
    shown = 0;
    clip_w = w;
    clip_h = h;
    clip_fps = fps;
    out = 0;
done:
    DROP(made);
    DROP(to);
    DROP(from);
    free(name);
    if (out != 0) mf.stop();
    return out;
}

// RGBA to NV12, BT.709, 16 to 235.
static void to_nv12(const uint8_t *px, uint8_t *out, uint32_t w, uint32_t h) {
    for (size_t i = 0; i < (size_t)w * h; i++) {
        int r = px[i * 4], g = px[i * 4 + 1], b = px[i * 4 + 2];
        out[i] = (uint8_t)((11966 * r + 40254 * g + 4064 * b + (16 << 16) + 32768) >> 16);
    }
    uint8_t *uv = out + (size_t)w * h;
    for (uint32_t y = 0; y < h; y += 2) {
        const uint8_t *a = px + (size_t)y * w * 4, *c = a + (size_t)w * 4;
        for (uint32_t x = 0; x < w; x += 2) {
            size_t i = (size_t)x * 4;
            int r = a[i] + a[i + 4] + c[i] + c[i + 4];
            int g = a[i + 1] + a[i + 5] + c[i + 1] + c[i + 5];
            int b = a[i + 2] + a[i + 6] + c[i + 2] + c[i + 6];
            *uv++ = (uint8_t)((-6596 * r - 22189 * g + 28785 * b + (128 << 18) + 131072) >> 18);
            *uv++ = (uint8_t)((28785 * r - 26145 * g - 2640 * b + (128 << 18) + 131072) >> 18);
        }
    }
}

int32_t sigil_clip_frame(const uint8_t *px, uint64_t n) {
    if (!writer || n != (uint64_t)clip_w * clip_h * 4) return -1;
    int32_t out = -3;
    DWORD size = clip_w * clip_h * 3 / 2;
    IMFMediaBuffer *buf = NULL;
    IMFSample *one = NULL;
    BYTE *into = NULL;
    if (FAILED(mf.buffer(size, &buf)) || FAILED(IMFMediaBuffer_Lock(buf, &into, NULL, NULL))) goto done;
    to_nv12(px, into, clip_w, clip_h);
    IMFMediaBuffer_Unlock(buf);
    if (FAILED(IMFMediaBuffer_SetCurrentLength(buf, size)) || FAILED(mf.sample(&one)) || FAILED(IMFSample_AddBuffer(one, buf))) goto done;
    int64_t from = shown * 10000000 / clip_fps, to = (shown + 1) * 10000000 / clip_fps;
    IMFSample_SetSampleTime(one, from);
    IMFSample_SetSampleDuration(one, to - from);
    // Waits by itself when the encoder falls behind.
    out = SUCCEEDED(IMFSinkWriter_WriteSample(writer, stream, one)) ? 0 : -4;
    shown++;
done:
    DROP(one);
    DROP(buf);
    return out;
}

int32_t sigil_clip_end(void) {
    if (!writer) return -1;
    HRESULT hr = IMFSinkWriter_Finalize(writer);
    DROP(writer);
    mf.stop();
    return SUCCEEDED(hr) ? 0 : -2;
}

// Asks for a file: a new one named `name` when saving, else one to read. `ends` is a list such as
// "png;jpg". Returns the path's length in `out`, 0 when the hand thought better of it.
static int32_t ask(bool save, const uint8_t *name, uint64_t name_len, const uint8_t *ends, uint64_t ends_len, uint8_t *out, uint64_t cap) {
    int32_t got = -1;
    IFileDialog *d = NULL;
    IShellItem *item = NULL;
    wchar_t *start = wide(name, name_len), *list = wide(ends, ends_len), *path = NULL;
    // "png;jpg" as the dialog wants it: "*.png;*.jpg".
    wchar_t globs[256] = L"*.";
    size_t at = 2;
    for (const wchar_t *c = list; c && *c && at < 250; c++) {
        globs[at++] = *c;
        if (*c == L';') { globs[at++] = L'*'; globs[at++] = L'.'; }
    }
    globs[at] = 0;
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (!list || FAILED(CoCreateInstance(save ? &CLSID_FileSaveDialog : &CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog, (void **)&d))) goto done;
    COMDLG_FILTERSPEC kinds = { save ? L"File" : L"Pictures", globs };
    FILEOPENDIALOGOPTIONS how = 0;
    IFileDialog_GetOptions(d, &how);
    IFileDialog_SetOptions(d, how | FOS_FORCEFILESYSTEM);
    IFileDialog_SetFileTypes(d, 1, &kinds);
    if (save) {
        IFileDialog_SetDefaultExtension(d, list);
        if (start) IFileDialog_SetFileName(d, start);
    }
    HRESULT hr = IFileDialog_Show(d, GetActiveWindow());
    if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) { got = 0; goto done; }
    if (FAILED(hr) || FAILED(IFileDialog_GetResult(d, &item)) || FAILED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path))) goto done;
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, -1, NULL, 0, NULL, NULL);
    if (n > 1 && (uint64_t)n <= cap && WideCharToMultiByte(CP_UTF8, 0, path, -1, (char *)out, n, NULL, NULL) == n) got = n - 1;
done:
    CoTaskMemFree(path);
    DROP(item);
    DROP(d);
    free(start);
    free(list);
    return got;
}

int32_t sigil_ask_save(const uint8_t *name, uint64_t name_len, const uint8_t *end, uint64_t end_len, uint8_t *out, uint64_t cap) {
    return ask(true, name, name_len, end, end_len, out, cap);
}

int32_t sigil_ask_open(const uint8_t *ends, uint64_t ends_len, uint8_t *out, uint64_t cap) {
    return ask(false, NULL, 0, ends, ends_len, out, cap);
}

// Opens the folder a file is in, with the file picked out.
int32_t sigil_reveal(const uint8_t *path, uint64_t len) {
    wchar_t *name = wide(path, len);
    if (!name) return -1;
    (void)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    PIDLIST_ABSOLUTE id = ILCreateFromPathW(name);
    free(name);
    if (!id) return -2;
    HRESULT hr = SHOpenFolderAndSelectItems(id, 0, NULL, 0);
    ILFree(id);
    return SUCCEEDED(hr) ? 0 : -3;
}
