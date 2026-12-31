#include <dlfcn.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui_types.h"
#include "shaders_msl.h"

typedef struct { double x, y; } CGSize;
typedef struct { double x, y, w, h; } CGRect;
typedef struct { double a, b, c, d, tx, ty; } CGAffineTransform;
typedef struct { uint64_t x, y, z; uint64_t width, height, depth; } MTLRegion;
typedef struct { double r, g, b, a; } MTLClearColor;
typedef struct { double x, y; } NSPoint;

typedef struct {
    void *lib_objc;
    void *lib_metal;
    void *lib_qc;
    void *lib_cg;
    void *lib_ct;
    void *lib_cf;
    void *lib_appkit;
    void *lib_foundation;
    void *msg;
    void *(*get_class)(const char *);
    void *(*sel)(const char *);
    void *(*pool_push)(void);
    void (*pool_pop)(void *);
    void *(*mtl_default_device)(void);
    void *(*cg_bitmap_create)(void *, size_t, size_t, size_t, size_t, void *, uint32_t);
    void *(*cg_bitmap_data)(void *);
    void (*cg_release_ctx)(void *);
    void (*cg_clear_rect)(void *, CGRect);
    void (*cg_set_text_matrix)(void *, CGAffineTransform);
    void (*cg_set_text_pos)(void *, double, double);
    void *(*cg_color_space_create_name)(void *);
    void *(*cg_color_create)(void *, const double *);
    void *(*ct_font_desc)(void *, double, CGAffineTransform *);
    void *(*ct_font_name)(void *, double, CGAffineTransform *);
    void *(*ct_font_ui)(uint32_t, double, void *);
    double (*ct_ascent)(void *);
    double (*ct_descent)(void *);
    double (*ct_leading)(void *);
    double (*ct_cap)(void *);
    void *(*ct_line_create)(void *);
    double (*ct_line_width)(void *, double *, double *, double *);
    void (*ct_line_draw)(void *, void *);
    void *(*cf_str)(void *, const uint8_t *, int64_t, uint32_t, bool);
    void *(*cf_dict)(void *, const void **, const void **, int64_t, void *, void *);
    void *(*cf_attr_str)(void *, void *, void *);
    void (*cf_release)(void *);
    void *key_font_attr;
    void *key_fg_attr;
    void *cb_key;
    void *cb_val;
    void *cg_srgb_name;
    void *cg_srgb_space;
    void *lib_dispatch;
    void *source_type_read;
    void *(*dispatch_main_q)(void);
    void *(*dispatch_global_q)(long, unsigned long);
    void *(*dispatch_src_create)(void *, uintptr_t, uintptr_t, void *);
    void (*dispatch_src_event_f)(void *, void (*)(void *));
    void (*dispatch_src_cancel_f)(void *, void (*)(void *));
    void (*dispatch_set_ctx)(void *, void *);
    void (*dispatch_resume)(void *);
    void (*dispatch_suspend)(void *);
    void (*dispatch_cancel)(void *);
    void (*dispatch_async_f)(void *, void *, void (*)(void *));
} Api;

static Api A;
static bool A_ready = false;

static void load_fn(void *lib, const char *name, void *slot, size_t sz) {
    void *p = lib ? dlsym(lib, name) : NULL;
    if (!p) memset(slot, 0, sz);
    else memcpy(slot, &p, sz < sizeof p ? sz : sizeof p);
}

static void *load_var(void *lib, const char *name) {
    void *p = lib ? dlsym(lib, name) : NULL;
    return p ? *(void **)p : NULL;
}

static void *open_fw(const char *root, const char *sub, const char *name) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s%s.framework/%s", root, sub, name, name);
    return dlopen(path, RTLD_LAZY | RTLD_LOCAL);
}

static bool api_init(void) {
    if (A_ready) return true;
    memset(&A, 0, sizeof A);
    A.lib_objc = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LAZY | RTLD_LOCAL);
    if (!A.lib_objc) return false;
    load_fn(A.lib_objc, "objc_msgSend", &A.msg, sizeof A.msg);
    load_fn(A.lib_objc, "objc_getClass", &A.get_class, sizeof A.get_class);
    load_fn(A.lib_objc, "sel_registerName", &A.sel, sizeof A.sel);
    load_fn(A.lib_objc, "objc_autoreleasePoolPush", &A.pool_push, sizeof A.pool_push);
    load_fn(A.lib_objc, "objc_autoreleasePoolPop", &A.pool_pop, sizeof A.pool_pop);
    A.lib_foundation = open_fw("/System/Library/Frameworks", "", "Foundation");
    A.lib_appkit = open_fw("/System/Library/Frameworks", "", "AppKit");
    A.lib_metal = open_fw("/System/Library/Frameworks", "", "Metal");
    A.lib_qc = open_fw("/System/Library/Frameworks", "", "QuartzCore");
    A.lib_cf = open_fw("/System/Library/Frameworks", "", "CoreFoundation");
    A.lib_cg = open_fw("/System/Library/Frameworks", "", "CoreGraphics");
    if (!A.lib_cg) A.lib_cg = open_fw("/System/Library/Frameworks", "ApplicationServices.framework/Frameworks/", "CoreGraphics");
    A.lib_ct = open_fw("/System/Library/Frameworks", "", "CoreText");
    if (!A.lib_ct) A.lib_ct = open_fw("/System/Library/Frameworks", "ApplicationServices.framework/Frameworks/", "CoreText");
    if (!A.lib_metal || !A.lib_qc || !A.lib_cg || !A.lib_ct || !A.lib_cf || !A.msg || !A.get_class || !A.sel) return false;
    load_fn(A.lib_metal, "MTLCreateSystemDefaultDevice", &A.mtl_default_device, sizeof A.mtl_default_device);
    load_fn(A.lib_cg, "CGBitmapContextCreate", &A.cg_bitmap_create, sizeof A.cg_bitmap_create);
    load_fn(A.lib_cg, "CGBitmapContextGetData", &A.cg_bitmap_data, sizeof A.cg_bitmap_data);
    load_fn(A.lib_cg, "CGContextRelease", &A.cg_release_ctx, sizeof A.cg_release_ctx);
    load_fn(A.lib_cg, "CGContextClearRect", &A.cg_clear_rect, sizeof A.cg_clear_rect);
    load_fn(A.lib_cg, "CGContextSetTextMatrix", &A.cg_set_text_matrix, sizeof A.cg_set_text_matrix);
    load_fn(A.lib_cg, "CGContextSetTextPosition", &A.cg_set_text_pos, sizeof A.cg_set_text_pos);
    load_fn(A.lib_cg, "CGColorSpaceCreateWithName", &A.cg_color_space_create_name, sizeof A.cg_color_space_create_name);
    load_fn(A.lib_cg, "CGColorCreate", &A.cg_color_create, sizeof A.cg_color_create);
    load_fn(A.lib_ct, "CTFontCreateWithFontDescriptor", &A.ct_font_desc, sizeof A.ct_font_desc);
    load_fn(A.lib_ct, "CTFontCreateWithName", &A.ct_font_name, sizeof A.ct_font_name);
    load_fn(A.lib_ct, "CTFontCreateUIFontForLanguage", &A.ct_font_ui, sizeof A.ct_font_ui);
    load_fn(A.lib_ct, "CTFontGetAscent", &A.ct_ascent, sizeof A.ct_ascent);
    load_fn(A.lib_ct, "CTFontGetDescent", &A.ct_descent, sizeof A.ct_descent);
    load_fn(A.lib_ct, "CTFontGetLeading", &A.ct_leading, sizeof A.ct_leading);
    load_fn(A.lib_ct, "CTFontGetCapHeight", &A.ct_cap, sizeof A.ct_cap);
    load_fn(A.lib_ct, "CTLineCreateWithAttributedString", &A.ct_line_create, sizeof A.ct_line_create);
    load_fn(A.lib_ct, "CTLineGetTypographicBounds", &A.ct_line_width, sizeof A.ct_line_width);
    load_fn(A.lib_ct, "CTLineDraw", &A.ct_line_draw, sizeof A.ct_line_draw);
    load_fn(A.lib_cf, "CFStringCreateWithBytes", &A.cf_str, sizeof A.cf_str);
    load_fn(A.lib_cf, "CFDictionaryCreate", &A.cf_dict, sizeof A.cf_dict);
    load_fn(A.lib_cf, "CFAttributedStringCreate", &A.cf_attr_str, sizeof A.cf_attr_str);
    load_fn(A.lib_cf, "CFRelease", &A.cf_release, sizeof A.cf_release);
    load_fn(A.lib_cf, "kCFTypeDictionaryKeyCallBacks", &A.cb_key, sizeof A.cb_key);
    load_fn(A.lib_cf, "kCFTypeDictionaryValueCallBacks", &A.cb_val, sizeof A.cb_val);
    A.key_font_attr = load_var(A.lib_ct, "kCTFontAttributeName");
    A.key_fg_attr = load_var(A.lib_ct, "kCTForegroundColorAttributeName");
    A.cg_srgb_name = load_var(A.lib_cg, "kCGColorSpaceSRGB");
    if (!A.cg_srgb_name) A.cg_srgb_name = load_var(A.lib_cg, "kCGColorSpaceSRGB");
    if (A.cg_color_space_create_name && A.cg_srgb_name) A.cg_srgb_space = A.cg_color_space_create_name(A.cg_srgb_name);
    A.lib_dispatch = dlopen("/usr/lib/system/libdispatch.dylib", RTLD_LAZY | RTLD_LOCAL);
    if (!A.lib_dispatch) A.lib_dispatch = dlopen("/usr/lib/libSystem.B.dylib", RTLD_LAZY | RTLD_LOCAL);
    if (A.lib_dispatch) {
        load_fn(A.lib_dispatch, "_dispatch_source_type_read", &A.source_type_read, sizeof A.source_type_read);
        load_fn(A.lib_dispatch, "dispatch_get_main_queue", &A.dispatch_main_q, sizeof A.dispatch_main_q);
        load_fn(A.lib_dispatch, "dispatch_get_global_queue", &A.dispatch_global_q, sizeof A.dispatch_global_q);
        load_fn(A.lib_dispatch, "dispatch_source_create", &A.dispatch_src_create, sizeof A.dispatch_src_create);
        load_fn(A.lib_dispatch, "dispatch_source_set_event_handler_f", &A.dispatch_src_event_f, sizeof A.dispatch_src_event_f);
        load_fn(A.lib_dispatch, "dispatch_source_set_cancel_handler_f", &A.dispatch_src_cancel_f, sizeof A.dispatch_src_cancel_f);
        load_fn(A.lib_dispatch, "dispatch_set_context", &A.dispatch_set_ctx, sizeof A.dispatch_set_ctx);
        load_fn(A.lib_dispatch, "dispatch_resume", &A.dispatch_resume, sizeof A.dispatch_resume);
        load_fn(A.lib_dispatch, "dispatch_suspend", &A.dispatch_suspend, sizeof A.dispatch_suspend);
        load_fn(A.lib_dispatch, "dispatch_source_cancel", &A.dispatch_cancel, sizeof A.dispatch_cancel);
        load_fn(A.lib_dispatch, "dispatch_async_f", &A.dispatch_async_f, sizeof A.dispatch_async_f);
    }
    A_ready = (A.mtl_default_device && A.cg_bitmap_create && A.ct_line_create && A.cf_attr_str && A.ct_line_draw && A.key_font_attr && A.key_fg_attr && A.cg_srgb_space);
    return A_ready;
}

static void *S(const char *s) { return A.sel(s); }
static void *C(const char *s) { return A.get_class(s); }

static void *m_obj0(void *o, const char *s) { return ((void *(*)(void *, void *))A.msg)(o, S(s)); }
static void *m_obj1(void *o, const char *s, void *a) { return ((void *(*)(void *, void *, void *))A.msg)(o, S(s), a); }
static void *m_obj1u(void *o, const char *s, uint64_t a) { return ((void *(*)(void *, void *, uint64_t))A.msg)(o, S(s), a); }
static void m_void0(void *o, const char *s) { ((void (*)(void *, void *))A.msg)(o, S(s)); }
static void m_void1(void *o, const char *s, void *a) { ((void (*)(void *, void *, void *))A.msg)(o, S(s), a); }
static void m_u64(void *o, const char *s, uint64_t v) { ((void (*)(void *, void *, uint64_t))A.msg)(o, S(s), v); }
static void m_bool(void *o, const char *s, bool v) { ((void (*)(void *, void *, signed char))A.msg)(o, S(s), v ? 1 : 0); }
static void m_double(void *o, const char *s, double v) { ((void (*)(void *, void *, double))A.msg)(o, S(s), v); }
static void m_size(void *o, const char *s, CGSize v) { ((void (*)(void *, void *, CGSize))A.msg)(o, S(s), v); }
static void m_rect(void *o, const char *s, CGRect v) { ((void (*)(void *, void *, CGRect))A.msg)(o, S(s), v); }
static void m_clear(void *o, const char *s, MTLClearColor v) { ((void (*)(void *, void *, MTLClearColor))A.msg)(o, S(s), v); }
static void m_texture_at(void *o, void *tex, uint64_t idx) { ((void (*)(void *, void *, void *, uint64_t))A.msg)(o, S("setFragmentTexture:atIndex:"), tex, idx); }
static uint64_t m_u64r(void *o, const char *s) { return ((uint64_t (*)(void *, void *))A.msg)(o, S(s)); }
static void *m_retain(void *o) { return m_obj0(o, "retain"); }
static void m_release(void *o) { if (o) m_void0(o, "release"); }


typedef struct WatchCtx {
    int32_t orig_fd;
    int32_t dup_fd;
    uint32_t kind;
    uint64_t gpu;
    void *src;
    bool armed;
    bool fired;
    bool canceled;
} WatchCtx;

#define WATCH_SLOTS 16u
static WatchCtx *g_watches[WATCH_SLOTS];
static uint32_t g_watch_gen[WATCH_SLOTS];
static pthread_mutex_t g_watch_mu = PTHREAD_MUTEX_INITIALIZER;
static int g_wake_pending = 0;

static void wake_post(void *unused) {
    (void)unused;
    __atomic_store_n(&g_wake_pending, 0, __ATOMIC_RELEASE);
    void *app = ((void *(*)(void *, void *))A.msg)(C("NSApplication"), S("sharedApplication"));
    if (!app) return;
    NSPoint zero = { 0.0, 0.0 };
    typedef void *(*OtherEventFn)(void *, void *, uint64_t, NSPoint, uint64_t, double, int64_t, void *, int16_t, int64_t, int64_t);
    void *ev = ((OtherEventFn)A.msg)(C("NSEvent"), S("otherEventWithType:location:modifierFlags:timestamp:windowNumber:context:subtype:data1:data2:"), 15u, zero, 0u, 0.0, 0, NULL, (int16_t)0, 0, 0);
    if (!ev) return;
    ((void (*)(void *, void *, void *, signed char))A.msg)(app, S("postEvent:atStart:"), ev, 0);
}

static void post_wake_event(void) {
    if (!A.dispatch_async_f || !A.dispatch_main_q) return;
    if (__atomic_exchange_n(&g_wake_pending, 1, __ATOMIC_ACQ_REL)) return;
    void *q = A.dispatch_main_q();
    if (!q) { __atomic_store_n(&g_wake_pending, 0, __ATOMIC_RELEASE); return; }
    A.dispatch_async_f(q, NULL, wake_post);
}

static void watch_fire(void *raw) {
    WatchCtx *w = (WatchCtx *)raw;
    if (!w) return;
    pthread_mutex_lock(&g_watch_mu);
    if (w->canceled || !w->armed) {
        pthread_mutex_unlock(&g_watch_mu);
        return;
    }
    w->armed = false;
    w->fired = true;
    if (A.dispatch_suspend) A.dispatch_suspend(w->src);
    pthread_mutex_unlock(&g_watch_mu);
    post_wake_event();
}

static void watch_cancel(void *raw) {
    WatchCtx *w = (WatchCtx *)raw;
    if (!w) return;
    if (w->dup_fd >= 0) close(w->dup_fd);
    free(w);
}

static void *make_string(const char *s, size_t n) {
    void *obj = m_obj0(C("NSString"), "alloc");
    if (!obj) return NULL;
    return ((void *(*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(obj, S("initWithBytes:length:encoding:"), s, n, 4);
}

static bool upload_region(void *tex, uint32_t w, uint32_t h, const void *pixels) {
    if (!tex || !pixels || !w || !h) return false;
    MTLRegion r = { 0, 0, 0, w, h, 1 };
    ((void (*)(void *, void *, MTLRegion, uint64_t, const void *, uint64_t))A.msg)(tex, S("replaceRegion:mipmapLevel:withBytes:bytesPerRow:"), r, 0, pixels, (uint64_t)w * 4u);
    return true;
}

typedef struct {
    uint32_t id;
    uint32_t w;
    uint32_t h;
    void *tex;
} ImgSlot;

typedef struct {
    uint64_t hash;
    uint32_t len;
    uint16_t size_milli;
    uint8_t face;
    uint32_t scale_milli;
    bool used;
    uint8_t *bytes;
    void *tex;
    uint32_t tex_w;
    uint32_t tex_h;
    float width_pt;
    float asc_pt;
    float desc_pt;
    float lead_pt;
    float cap_pt;
    uint64_t last_use;
} TextSlot;

#define IMG_SLOTS 1025u
#define TEXT_SLOTS 512u
#define TEXT_PAD 2.0f

typedef struct {
    void *device;
    void *queue;
    void *library;
    void *pso_quad;
    void *pso_tri;
    void *pso_stroke;
    void *pso_image;
    void *layer;
    uint32_t width;
    uint32_t height;
    float scale;
    uint64_t frame_ix;
    uint64_t font_buf;
    ImgSlot images[IMG_SLOTS];
    TextSlot texts[TEXT_SLOTS];
    uint64_t text_clock;
    void *buf_quads;
    size_t cap_quads;
    void *buf_tris;
    size_t cap_tris;
    void *buf_strokes;
    size_t cap_strokes;
    void *buf_images;
    size_t cap_images;
    void *buf_text;
    size_t cap_text;
    void *buf_clips;
    size_t cap_clips;
    QuadInst *q_sort;
    size_t q_cap;
    TriInst *t_sort;
    size_t t_cap;
    StrokeInst *s_sort;
    size_t s_cap;
    ImageInst *i_sort;
    size_t i_cap;
    ImageInst *x_sort;
    size_t x_cap;
    uint32_t *x_slot;
    size_t x_slot_cap;
} Gpu;

static void *new_texture(Gpu *g, uint32_t w, uint32_t h, uint32_t fmt) {
    void *desc = ((void *(*)(void *, void *, uint64_t, uint64_t, uint64_t, signed char))A.msg)(C("MTLTextureDescriptor"), S("texture2DDescriptorWithPixelFormat:width:height:mipmapped:"), fmt, w, h, 0);
    if (!desc) return NULL;
    m_u64(desc, "setUsage:", 1);
    signed char unified = ((signed char (*)(void *, void *))A.msg)(g->device, S("hasUnifiedMemory"));
    m_u64(desc, "setStorageMode:", unified ? 0u : 1u);
    return m_obj1(g->device, "newTextureWithDescriptor:", desc);
}

static bool ensure_buffer(Gpu *g, void **buf, size_t *cap, const void *data, size_t bytes) {
    if (!bytes) return true;
    if (bytes > *cap || !*buf) {
        size_t n = bytes < 65536u ? 65536u : bytes + bytes / 2u;
        void *nb = ((void *(*)(void *, void *, uint64_t, uint64_t))A.msg)(g->device, S("newBufferWithLength:options:"), (uint64_t)n, 0);
        if (!nb) return false;
        if (*buf) m_release(*buf);
        *buf = nb;
        *cap = n;
    }
    void *p = m_obj0(*buf, "contents");
    if (!p) return false;
    memcpy(p, data, bytes);
    return true;
}

static bool ensure_sort(void **ptr, size_t *cap, size_t need, size_t elem) {
    if (need <= *cap) return true;
    size_t n = need < 64u ? 64u : need + need / 2u;
    void *p = realloc(*ptr, n * elem);
    if (!p) return false;
    *ptr = p;
    *cap = n;
    return true;
}

static void *build_pso(Gpu *g, const char *vs_name, const char *fs_name, bool dual) {
    void *vstr = make_string(vs_name, strlen(vs_name));
    void *fstr = make_string(fs_name, strlen(fs_name));
    if (!vstr || !fstr) { m_release(vstr); m_release(fstr); return NULL; }
    void *vfn = m_obj1(g->library, "newFunctionWithName:", vstr);
    void *ffn = m_obj1(g->library, "newFunctionWithName:", fstr);
    m_release(vstr);
    m_release(fstr);
    if (!vfn || !ffn) { m_release(vfn); m_release(ffn); return NULL; }
    void *pd = m_obj0(C("MTLRenderPipelineDescriptor"), "new");
    if (!pd) { m_release(vfn); m_release(ffn); return NULL; }
    m_void1(pd, "setVertexFunction:", vfn);
    m_void1(pd, "setFragmentFunction:", ffn);
    void *ca = m_obj0(pd, "colorAttachments");
    void *att = m_obj1u(ca, "objectAtIndexedSubscript:", 0);
    m_u64(att, "setPixelFormat:", 81);
    m_bool(att, "setBlendingEnabled:", true);
    m_u64(att, "setSourceRGBBlendFactor:", 1);
    m_u64(att, "setDestinationRGBBlendFactor:", dual ? 18 : 5);
    m_u64(att, "setSourceAlphaBlendFactor:", 1);
    m_u64(att, "setDestinationAlphaBlendFactor:", dual ? 18 : 5);
    void *err = NULL;
    void *pso = ((void *(*)(void *, void *, void *, void *))A.msg)(g->device, S("newRenderPipelineStateWithDescriptor:error:"), pd, &err);
    m_release(pd);
    m_release(vfn);
    m_release(ffn);
    if (!pso && err) {
        void *msg = m_obj0(err, "localizedDescription");
        if (msg) {
            const char *c = m_obj0(msg, "UTF8String");
            if (c) fprintf(stderr, "bloody-apps mac gpu pipeline %s/%s: %s\n", vs_name, fs_name, c);
        }
    }
    return pso;
}

static uint64_t text_hash(const uint8_t *p, uint32_t n, uint16_t size_milli, uint8_t face, uint32_t scale_milli) {
    uint64_t h = 1469598103934665603ull;
    h ^= size_milli; h *= 1099511628211ull;
    h ^= face; h *= 1099511628211ull;
    h ^= scale_milli; h *= 1099511628211ull;
    for (uint32_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; }
    h ^= h >> 32;
    return h;
}

static void *make_font(Gpu *g, uint16_t size_milli, uint8_t face) {
    double pt = (double)(size_milli / 64.0f);
    if (!(pt > 0.0) || pt < 6.0) pt = 6.0;
    double px = pt * (double)g->scale;
    uint8_t *fb = (uint8_t *)(uintptr_t)g->font_buf;
    if (fb) {
        void *desc = *(void **)(fb + 128u + (size_t)face * 8u);
        if (desc && A.ct_font_desc) {
            void *f = A.ct_font_desc(desc, px, NULL);
            if (f) return f;
        }
        if ((face == 4u || face == 6u) && A.ct_font_name) {
            uint32_t n = 0;
            while (n < 127u && fb[n]) n++;
            if (n > 0) {
                void *str = A.cf_str(NULL, fb, (int64_t)n, 0x08000100u, false);
                if (str) {
                    void *f = A.ct_font_name(str, px, NULL);
                    A.cf_release(str);
                    if (f) return f;
                }
            }
        }
    }
    uint32_t kind = (face == 4u || face == 6u) ? 1u : ((face == 2u || face == 3u) ? 3u : 2u);
    return A.ct_font_ui(kind, px, NULL);
}

static void free_text_slot(TextSlot *t) {
    if (t->tex) m_release(t->tex);
    free(t->bytes);
    t->tex = NULL;
    t->bytes = NULL;
    t->used = false;
}

static TextSlot *find_text(Gpu *g, const uint8_t *bytes, uint32_t len, uint16_t size_milli, uint8_t face, uint32_t scale_milli, uint64_t h) {
    for (uint32_t i = 0; i < TEXT_SLOTS; i++) {
        TextSlot *t = &g->texts[i];
        if (t->used && t->hash == h && t->len == len && t->size_milli == size_milli && t->face == face && t->scale_milli == scale_milli) {
            if (memcmp(t->bytes, bytes, len) == 0) return t;
        }
    }
    return NULL;
}

static TextSlot *build_text(Gpu *g, const uint8_t *bytes, uint32_t len, uint16_t size_milli, uint8_t face, uint32_t scale_milli, uint64_t h) {
    void *font = make_font(g, size_milli, face);
    if (!font) return NULL;
    void *str = A.cf_str(NULL, bytes, (int64_t)len, 0x08000100u, false);
    if (!str) { A.cf_release(font); return NULL; }
    double comps[4] = { 1.0, 1.0, 1.0, 1.0 };
    void *color = A.cg_color_create(A.cg_srgb_space, comps);
    const void *keys[2] = { A.key_font_attr, A.key_fg_attr };
    const void *vals[2] = { font, color };
    void *attrs = color ? A.cf_dict(NULL, keys, vals, 2, A.cb_key, A.cb_val) : NULL;
    void *astr = attrs ? A.cf_attr_str(NULL, str, attrs) : NULL;
    void *line = astr ? A.ct_line_create(astr) : NULL;
    double asc = 0.0, desc = 0.0, lead = 0.0;
    double width = line ? A.ct_line_width(line, &asc, &desc, &lead) : 0.0;
    double cap = A.ct_cap(font);
    if (line && !(width > 0.0)) width = 0.0;
    uint32_t tw = (uint32_t)ceil(width) + (uint32_t)(TEXT_PAD * 2.0f);
    uint32_t th = (uint32_t)ceil(asc + desc + lead) + (uint32_t)(TEXT_PAD * 2.0f);
    if (tw < 2u) tw = 2u;
    if (th < 2u) th = 2u;
    if (tw > 8192u || th > 4096u) {
        if (line) A.cf_release(line);
        if (astr) A.cf_release(astr);
        if (attrs) A.cf_release(attrs);
        if (color) A.cf_release(color);
        A.cf_release(str);
        A.cf_release(font);
        return NULL;
    }
    void *ctx = A.cg_bitmap_create(NULL, tw, th, 8, (size_t)tw * 4u, A.cg_srgb_space, (2u << 12u) | 2u);
    void *tex = NULL;
    if (ctx && line) {
        A.cg_clear_rect(ctx, (CGRect){ 0.0, 0.0, (double)tw, (double)th });
        A.cg_set_text_matrix(ctx, (CGAffineTransform){ 1.0, 0.0, 0.0, 1.0, 0.0, 0.0 });
        A.cg_set_text_pos(ctx, (double)TEXT_PAD, (double)th - (double)TEXT_PAD - asc);
        A.ct_line_draw(line, ctx);
        void *data = A.cg_bitmap_data(ctx);
        tex = new_texture(g, tw, th, 80u);
        if (tex) {
            if (!upload_region(tex, tw, th, data)) { m_release(tex); tex = NULL; }
        }
    }
    if (ctx) A.cg_release_ctx(ctx);
    if (line) A.cf_release(line);
    if (astr) A.cf_release(astr);
    if (attrs) A.cf_release(attrs);
    if (color) A.cf_release(color);
    A.cf_release(str);
    A.cf_release(font);
    if (!tex) return NULL;
    uint32_t slot = TEXT_SLOTS;
    uint64_t oldest = UINT64_MAX;
    for (uint32_t i = 0; i < TEXT_SLOTS; i++) {
        if (!g->texts[i].used) { slot = i; break; }
        if (g->texts[i].last_use < oldest) { oldest = g->texts[i].last_use; slot = i; }
    }
    TextSlot *t = &g->texts[slot];
    free_text_slot(t);
    t->bytes = malloc(len);
    if (!t->bytes) { m_release(tex); return NULL; }
    memcpy(t->bytes, bytes, len);
    t->len = len;
    t->size_milli = size_milli;
    t->face = face;
    t->scale_milli = scale_milli;
    t->hash = h;
    t->tex = tex;
    t->tex_w = tw;
    t->tex_h = th;
    double sc = (double)g->scale;
    t->width_pt = (float)(width / sc);
    t->asc_pt = (float)(asc / sc);
    t->desc_pt = (float)(desc / sc);
    t->lead_pt = (float)(lead / sc);
    t->cap_pt = (float)(cap / sc);
    t->used = true;
    t->last_use = ++g->text_clock;
    return t;
}

static float lin_from_srgb(uint8_t v) {
    double c = (double)v / 255.0;
    double l = (c <= 0.04045) ? (c / 12.92) : pow((c + 0.055) / 1.055, 2.4);
    return (float)l;
}

static blood_f16x4 make_tint(uint8_t r, uint8_t g, uint8_t b, uint8_t a_u8) {
    float a = (float)a_u8 / 255.0f;
    blood_f16x4 out;
    out[0] = (_Float16)(lin_from_srgb(r) * a);
    out[1] = (_Float16)(lin_from_srgb(g) * a);
    out[2] = (_Float16)(lin_from_srgb(b) * a);
    out[3] = (_Float16)a;
    return out;
}

static uint32_t run_band(const TextRun *tr) {
    if ((tr->align & 0x48u) != 0x48u) return 0u;
    uint32_t lane1 = 0u;
    memcpy(&lane1, ((const uint8_t *)&tr->clip) + 4u, 4u);
    return lane1 & 0xFFu;
}

static uint32_t run_layer(const TextRun *tr) {
    return (tr->align & 0x80u) ? 1u : 0u;
}

static uint32_t quad_layer(const QuadInst *q) { return (q->flags & 4u) ? 1u : 0u; }
static uint32_t quad_band(const QuadInst *q) { return (q->flags >> 8u) & 0xFFu; }
static uint32_t tri_layer(const TriInst *t) { return (t->meta[1] & 4u) ? 1u : 0u; }
static uint32_t tri_band(const TriInst *t) { return (t->meta[1] >> 8u) & 0xFFu; }
static uint32_t stroke_layer(const StrokeInst *s) { return (s->meta[2] & 4u) ? 1u : 0u; }
static uint32_t stroke_band(const StrokeInst *s) { return (s->meta[2] >> 8u) & 0xFFu; }
static uint32_t image_layer(const ImageInst *im) { return (im->flags & 4u) ? 1u : 0u; }
static uint32_t image_band(const ImageInst *im) { return (im->flags >> 8u) & 0xFFu; }

static void bind_uniforms(void *enc, const FrameUniforms *u, float px[2], float proj[2], void *clips) {
    ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBytes:length:atIndex:"), u, sizeof(*u), 1);
    ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBytes:length:atIndex:"), proj, sizeof(float) * 2u, 4);
    ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), px, sizeof(float) * 2u, 4);
    ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), u, sizeof(*u), 1);
    (void)clips;
}

static void bind_clips(void *enc, void *clips) {
    ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), clips, 0, 2);
}

static void draw_range(void *enc, uint64_t inst_count, uint64_t base) {
    if (!inst_count) return;
    ((void (*)(void *, void *, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))A.msg)(enc, S("drawPrimitives:vertexStart:vertexCount:instanceCount:baseInstance:"), 3, 0, 6, inst_count, base);
}

static void draw_layer_band(Gpu *g, void *enc, const FrameUniforms *u, float px[2], float proj[2],
    uint32_t layer, uint32_t band,
    const QuadInst *q, uint32_t qn, const uint32_t *qoff,
    const TriInst *t, uint32_t tn, const uint32_t *toff,
    const ImageInst *im, uint32_t imn, const uint32_t *imoff,
    const StrokeInst *st, uint32_t stn, const uint32_t *stoff,
    const ImageInst *xt, uint32_t xtn, const uint32_t *xtoff, const uint32_t *xslot,
    void *bq, void *bt, void *bst, void *bim, void *bxt, void *bclips)
{
    uint32_t key = layer * 256u + band;
    uint32_t q0 = qoff[key], q1 = qoff[key + 1u];
    if (q1 > q0 && bq) {
        m_void1(enc, "setRenderPipelineState:", g->pso_quad);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBuffer:offset:atIndex:"), bq, 0, 0);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), bq, 0, 0);
        bind_uniforms(enc, u, px, proj, bclips);
        bind_clips(enc, bclips);
        draw_range(enc, q1 - q0, q0);
    }
    uint32_t t0 = toff[key], t1 = toff[key + 1u];
    if (t1 > t0 && bt) {
        m_void1(enc, "setRenderPipelineState:", g->pso_tri);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBuffer:offset:atIndex:"), bt, 0, 0);
        bind_uniforms(enc, u, px, proj, bclips);
        bind_clips(enc, bclips);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), bt, 0, 0);
        draw_range(enc, t1 - t0, t0);
    }
    uint32_t i0 = imoff[key], i1 = imoff[key + 1u];
    if (i1 > i0 && bim) {
        m_void1(enc, "setRenderPipelineState:", g->pso_image);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBuffer:offset:atIndex:"), bim, 0, 0);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), bim, 0, 0);
        bind_uniforms(enc, u, px, proj, bclips);
        bind_clips(enc, bclips);
        uint32_t i = i0;
        while (i < i1) {
            uint32_t img = im[i].image;
            uint32_t j = i + 1u;
            while (j < i1 && im[j].image == img) j++;
            if (img >= 1u && img <= 1024u && g->images[img].tex) {
                m_texture_at(enc, g->images[img].tex, 0);
                uint32_t texels = 0u;
                ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), &texels, 4, 1);
                ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), u, sizeof(*u), 3);
                draw_range(enc, j - i, i);
            }
            i = j;
        }
    }
    uint32_t s0 = stoff[key], s1 = stoff[key + 1u];
    if (s1 > s0 && bst) {
        m_void1(enc, "setRenderPipelineState:", g->pso_stroke);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBuffer:offset:atIndex:"), bst, 0, 0);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), bst, 0, 0);
        bind_uniforms(enc, u, px, proj, bclips);
        bind_clips(enc, bclips);
        draw_range(enc, s1 - s0, s0);
    }
    uint32_t x0 = xtoff[key], x1 = xtoff[key + 1u];
    if (x1 > x0 && bxt) {
        m_void1(enc, "setRenderPipelineState:", g->pso_image);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setVertexBuffer:offset:atIndex:"), bxt, 0, 0);
        ((void (*)(void *, void *, void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBuffer:offset:atIndex:"), bxt, 0, 0);
        bind_uniforms(enc, u, px, proj, bclips);
        bind_clips(enc, bclips);
        for (uint32_t i = x0; i < x1; i++) {
            uint32_t sl = xslot[i];
            if (sl >= TEXT_SLOTS || !g->texts[sl].tex) continue;
            m_texture_at(enc, g->texts[sl].tex, 0);
            uint32_t texels = 1u;
            ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), &texels, 4, 1);
            ((void (*)(void *, void *, const void *, uint64_t, uint64_t))A.msg)(enc, S("setFragmentBytes:length:atIndex:"), u, sizeof(*u), 3);
            draw_range(enc, 1u, i);
        }
    }
    (void)q; (void)qn; (void)t; (void)tn; (void)imn; (void)st; (void)stn; (void)xt; (void)xtn;
}

static void mapping_prefix(uint32_t counts[512], uint32_t off[513]) {
    off[0] = 0;
    for (uint32_t i = 0; i < 512; i++) off[i + 1u] = off[i] + counts[i];
}

static bool sort_quads(const QuadInst *src, uint32_t n, QuadInst *dst, uint32_t *cur, uint32_t *off) {
    for (uint32_t i = 0; i < 512; i++) cur[i] = 0;
    for (uint32_t i = 0; i < n; i++) cur[quad_layer(&src[i]) * 256u + quad_band(&src[i])]++;
    mapping_prefix(cur, off);
    for (uint32_t b = 0; b < 512; b++) cur[b] = off[b];
    for (uint32_t i = 0; i < n; i++) dst[cur[quad_layer(&src[i]) * 256u + quad_band(&src[i])]++] = src[i];
    return true;
}

static bool sort_tris(const TriInst *src, uint32_t n, TriInst *dst, uint32_t *cur, uint32_t *off) {
    for (uint32_t i = 0; i < 512; i++) cur[i] = 0;
    for (uint32_t i = 0; i < n; i++) cur[tri_layer(&src[i]) * 256u + tri_band(&src[i])]++;
    mapping_prefix(cur, off);
    for (uint32_t b = 0; b < 512; b++) cur[b] = off[b];
    for (uint32_t i = 0; i < n; i++) dst[cur[tri_layer(&src[i]) * 256u + tri_band(&src[i])]++] = src[i];
    return true;
}

static bool sort_strokes(const StrokeInst *src, uint32_t n, StrokeInst *dst, uint32_t *cur, uint32_t *off) {
    for (uint32_t i = 0; i < 512; i++) cur[i] = 0;
    for (uint32_t i = 0; i < n; i++) cur[stroke_layer(&src[i]) * 256u + stroke_band(&src[i])]++;
    mapping_prefix(cur, off);
    for (uint32_t b = 0; b < 512; b++) cur[b] = off[b];
    for (uint32_t i = 0; i < n; i++) dst[cur[stroke_layer(&src[i]) * 256u + stroke_band(&src[i])]++] = src[i];
    return true;
}

static bool sort_images(const ImageInst *src, uint32_t n, ImageInst *dst, uint32_t *cur, uint32_t *off) {
    for (uint32_t i = 0; i < 512; i++) cur[i] = 0;
    for (uint32_t i = 0; i < n; i++) cur[image_layer(&src[i]) * 256u + image_band(&src[i])]++;
    mapping_prefix(cur, off);
    for (uint32_t b = 0; b < 512; b++) cur[b] = off[b];
    for (uint32_t i = 0; i < n; i++) dst[cur[image_layer(&src[i]) * 256u + image_band(&src[i])]++] = src[i];
    return true;
}

static bool clip_intersect(float *rx, float *ry, float *rw, float *rh, float *uv,
    float cx, float cy, float cw, float ch) {
    if (!(cw > 0.0f) || !(ch > 0.0f)) return false;
    float ox = *rx, oy = *ry, ow = *rw, oh = *rh;
    float x0 = fmaxf(ox, cx), y0 = fmaxf(oy, cy);
    float x1 = fminf(ox + ow, cx + cw), y1 = fminf(oy + oh, cy + ch);
    if (!(x1 > x0 + 0.01f) || !(y1 > y0 + 0.01f)) return false;
    float u0 = uv[0], v0 = uv[1], u1 = uv[2], v1 = uv[3];
    float du = u1 - u0, dv = v1 - v0;
    uv[0] = u0 + (x0 - ox) / ow * du;
    uv[1] = v0 + (y0 - oy) / oh * dv;
    uv[2] = u0 + (x1 - ox) / ow * du;
    uv[3] = v0 + (y1 - oy) / oh * dv;
    *rx = x0; *ry = y0; *rw = x1 - x0; *rh = y1 - y0;
    return true;
}

static void build_text_line(Gpu *g, const TextRun *tr, const uint8_t *text_bytes, uint64_t text_len,
    ImageInst *out, uint32_t *out_slot, uint32_t *count, const ClipRect *clips, uint32_t clip_count, uint32_t xmax) {
    if (*count >= xmax) return;
    if (tr->size_milli == 0u || tr->byte_len == 0u || tr->rgba[3] == 0u || !text_bytes) return;
    if ((uint64_t)tr->byte_off + (uint64_t)tr->byte_len > text_len) return;
    if (!(tr->rect[2] > 1.0f) || !(tr->rect[3] > 1.0f)) return;
    if (!isfinite(tr->rect[0]) || !isfinite(tr->rect[1]) || !isfinite(tr->rect[2]) || !isfinite(tr->rect[3])) return;
    const uint8_t *bytes = text_bytes + tr->byte_off;
    uint32_t scale_milli = (uint32_t)lroundf(g->scale * 1000.0f);
    uint64_t h = text_hash(bytes, tr->byte_len, tr->size_milli, tr->face, scale_milli);
    TextSlot *ts = find_text(g, bytes, tr->byte_len, tr->size_milli, tr->face, scale_milli, h);
    if (!ts) ts = build_text(g, bytes, tr->byte_len, tr->size_milli, tr->face, scale_milli, h);
    if (!ts) return;
    ts->last_use = ++g->text_clock;
    uint32_t slot = (uint32_t)(ts - g->texts);
    float shift_x = isfinite(tr->shift[0]) ? tr->shift[0] : 0.0f;
    float shift_y = isfinite(tr->shift[1]) ? tr->shift[1] : 0.0f;
    bool clip_index = (tr->align & 0x40u) != 0u;
    uint32_t cix = 0u;
    bool has_inline_clip = false;
    float clx = 0.0f, cly = 0.0f, clw = 0.0f, clh = 0.0f;
    if (clip_index) {
        uint32_t raw = 0u;
        memcpy(&raw, &tr->clip, 4u);
        bool banded = (tr->align & 0x08u) != 0u;
        if (!(banded && raw == 0xFFFFFFFFu)) {
            if (raw >= clip_count) return;
            cix = raw;
        }
    } else if (tr->clip[0] != 0.0f || tr->clip[1] != 0.0f || tr->clip[2] != 0.0f || tr->clip[3] != 0.0f) {
        clx = tr->clip[0]; cly = tr->clip[1]; clw = tr->clip[2]; clh = tr->clip[3];
        if (!(clw > 0.0f) || !(clh > 0.0f)) return;
        has_inline_clip = true;
    }
    float rx = tr->rect[0] + shift_x;
    float ry = tr->rect[1] + shift_y;
    float rw = tr->rect[2];
    float rh = tr->rect[3];
    float align = (float)(tr->align & 3u);
    float ox = rx;
    if (align == 1.0f && ts->width_pt < rw) ox += (rw - ts->width_pt) * 0.5f;
    else if (align == 2.0f && ts->width_pt < rw) ox += rw - ts->width_pt;
    bool trim = (tr->align & 0x04u) != 0u;
    float base_y = (trim && ts->cap_pt > 0.0f) ? (ry + (rh + ts->cap_pt) * 0.5f) : (ry + (rh + ts->asc_pt - ts->desc_pt) * 0.5f);
    float pad_pt = TEXT_PAD / g->scale;
    float x = ox - pad_pt;
    float y = base_y - ts->asc_pt - pad_pt;
    float w = (float)ts->tex_w / g->scale;
    float hgt = (float)ts->tex_h / g->scale;
    float uv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
    if (!clip_intersect(&x, &y, &w, &hgt, uv, rx, ry, rw, rh)) return;
    if (has_inline_clip) {
        if (!clip_intersect(&x, &y, &w, &hgt, uv, clx, cly, clw, clh)) return;
    }
    uint32_t band = run_band(tr);
    uint32_t layer = run_layer(tr);
    uint32_t flags = (layer ? 4u : 0u) | ((band & 0xFFu) << 8u);
    if (clip_index) flags |= 32u | ((cix & 0xFFFFu) << 16u);
    ImageInst *im = &out[*count];
    memset(im, 0, sizeof(*im));
    im->rect = (blood_f32x4){ x, y, w, hgt };
    im->clip = (blood_f32x4){ 0.0f, 0.0f, 0.0f, 0.0f };
    im->uv = (blood_f32x4){ uv[0], uv[1], uv[2], uv[3] };
    im->tint = make_tint(tr->rgba[0], tr->rgba[1], tr->rgba[2], tr->rgba[3]);
    im->image = 0x40000000u | slot;
    im->flags = flags;
    out_slot[*count] = slot;
    (*count)++;
    (void)clips;
}

static void sort_texts(ImageInst *src, uint32_t n, uint32_t *slots, ImageInst *dst, uint32_t *dsts, uint32_t *cur, uint32_t *off) {
    for (uint32_t i = 0; i < 512; i++) cur[i] = 0;
    for (uint32_t i = 0; i < n; i++) cur[image_layer(&src[i]) * 256u + image_band(&src[i])]++;
    mapping_prefix(cur, off);
    uint32_t pos[512];
    for (uint32_t b = 0; b < 512; b++) pos[b] = off[b];
    for (uint32_t i = 0; i < n; i++) {
        uint32_t k = image_layer(&src[i]) * 256u + image_band(&src[i]);
        uint32_t at = pos[k]++;
        dst[at] = src[i];
        dsts[at] = slots[i];
    }
}

uint64_t bym_mac_gpu_create(uint64_t view, uint32_t w, uint32_t h, float scale, uint64_t font_buf) {
    if (!view || !w || !h || !api_init()) return 0;
    void *pool = A.pool_push();
    Gpu *g = calloc(1, sizeof(Gpu));
    if (!g) { A.pool_pop(pool); return 0; }
    g->width = w;
    g->height = h;
    g->scale = (scale > 0.0f && isfinite(scale)) ? scale : 2.0f;
    g->font_buf = font_buf;
    g->device = A.mtl_default_device();
    if (!g->device) { free(g); A.pool_pop(pool); return 0; }
    m_retain(g->device);
    g->queue = m_obj0(g->device, "newCommandQueue");
    if (!g->queue) { m_release(g->device); free(g); A.pool_pop(pool); return 0; }
    void *src = make_string(ui_shaders_msl, sizeof(ui_shaders_msl) - 1u);
    void *err = NULL;
    if (src) {
        g->library = ((void *(*)(void *, void *, void *, void *, void **))A.msg)(g->device, S("newLibraryWithSource:options:error:"), src, NULL, &err);
        m_release(src);
    }
    if (!g->library) {
        if (err) {
            void *msg = m_obj0(err, "localizedDescription");
            if (msg) { const char *c = m_obj0(msg, "UTF8String"); if (c) fprintf(stderr, "bloody-apps mac gpu shader: %s\n", c); }
        }
        m_release(g->queue);
        m_release(g->device);
        free(g);
        A.pool_pop(pool);
        return 0;
    }
    g->pso_quad = build_pso(g, "quad_vs", "quad_fs", true);
    g->pso_tri = build_pso(g, "tri_vs", "tri_fs", false);
    g->pso_stroke = build_pso(g, "stroke_vs", "stroke_fs", false);
    g->pso_image = build_pso(g, "image_vs", "image_fs", false);
    if (!g->pso_quad || !g->pso_tri || !g->pso_stroke || !g->pso_image) {
        m_release(g->pso_quad);
        m_release(g->pso_tri);
        m_release(g->pso_stroke);
        m_release(g->pso_image);
        m_release(g->library);
        m_release(g->queue);
        m_release(g->device);
        free(g);
        A.pool_pop(pool);
        return 0;
    }
    void *nsview = (void *)(uintptr_t)view;
    m_bool(nsview, "setWantsLayer:", true);
    void *root = m_obj0(nsview, "layer");
    void *layer = m_obj0(C("CAMetalLayer"), "layer");
    if (!layer) {
        m_release(g->pso_quad);
        m_release(g->pso_tri);
        m_release(g->pso_stroke);
        m_release(g->pso_image);
        m_release(g->library);
        m_release(g->queue);
        m_release(g->device);
        free(g);
        A.pool_pop(pool);
        return 0;
    }
    m_retain(layer);
    g->layer = layer;
    m_void1(layer, "setDevice:", g->device);
    m_u64(layer, "setPixelFormat:", 81);
    m_bool(layer, "setFramebufferOnly:", true);
    m_bool(layer, "setOpaque:", true);
    m_double(layer, "setContentsScale:", g->scale);
    m_size(layer, "setDrawableSize:", (CGSize){ (double)w * g->scale, (double)h * g->scale });
    m_u64(layer, "setMaximumDrawableCount:", 3);
    if (A.cg_srgb_space) m_void1(layer, "setColorspace:", A.cg_srgb_space);
    if (root) {
        m_bool(root, "setMasksToBounds:", true);
        m_rect(layer, "setFrame:", (CGRect){ 0.0, 0.0, (double)w, (double)h });
        m_void1(root, "addSublayer:", layer);
    } else {
        m_rect(layer, "setFrame:", (CGRect){ 0.0, 0.0, (double)w, (double)h });
        m_void1(nsview, "setLayer:", layer);
    }
    A.pool_pop(pool);
    return (uint64_t)(uintptr_t)g;
}

void bym_mac_gpu_destroy(uint64_t h) {
    Gpu *g = (Gpu *)(uintptr_t)h;
    if (!g) return;
    void *pool = A.pool_push();
    pthread_mutex_lock(&g_watch_mu);
    for (uint32_t i = 0; i < WATCH_SLOTS; i++) {
        WatchCtx *w = g_watches[i];
        if (w && w->gpu == h) {
            g_watches[i] = NULL;
            uint32_t ng = g_watch_gen[i] + 1u;
            g_watch_gen[i] = ng ? ng : 1u;
            w->canceled = true;
            bool need_resume = !w->armed;
            w->armed = true;
            pthread_mutex_unlock(&g_watch_mu);
            A.dispatch_cancel(w->src);
            if (need_resume && A.dispatch_resume) A.dispatch_resume(w->src);
            pthread_mutex_lock(&g_watch_mu);
        }
    }
    pthread_mutex_unlock(&g_watch_mu);
    for (uint32_t i = 0; i < TEXT_SLOTS; i++) free_text_slot(&g->texts[i]);
    for (uint32_t i = 0; i < IMG_SLOTS; i++) if (g->images[i].tex) m_release(g->images[i].tex);
    m_release(g->buf_quads);
    m_release(g->buf_tris);
    m_release(g->buf_strokes);
    m_release(g->buf_images);
    m_release(g->buf_text);
    m_release(g->buf_clips);
    free(g->q_sort);
    free(g->t_sort);
    free(g->s_sort);
    free(g->i_sort);
    free(g->x_sort);
    free(g->x_slot);
    m_release(g->pso_quad);
    m_release(g->pso_tri);
    m_release(g->pso_stroke);
    m_release(g->pso_image);
    m_release(g->library);
    m_release(g->queue);
    m_release(g->layer);
    m_release(g->device);
    free(g);
    A.pool_pop(pool);
}

void bym_mac_gpu_resize(uint64_t h, uint32_t w, uint32_t hh, float scale) {
    Gpu *g = (Gpu *)(uintptr_t)h;
    if (!g || !w || !hh) return;
    if (scale > 0.0f && isfinite(scale)) g->scale = scale;
    g->width = w;
    g->height = hh;
    void *pool = A.pool_push();
    m_rect(g->layer, "setBounds:", (CGRect){ 0.0, 0.0, (double)w, (double)hh });
    m_rect(g->layer, "setFrame:", (CGRect){ 0.0, 0.0, (double)w, (double)hh });
    m_double(g->layer, "setContentsScale:", g->scale);
    m_size(g->layer, "setDrawableSize:", (CGSize){ (double)w * g->scale, (double)hh * g->scale });
    A.pool_pop(pool);
}

void bym_mac_gpu_image(uint64_t h, uint64_t id, const uint8_t *rgba, uint64_t len, uint64_t w, uint64_t hh) {
    Gpu *g = (Gpu *)(uintptr_t)h;
    if (!g || id == 0u || id >= IMG_SLOTS || !rgba || !w || !hh || w > 8192u || hh > 8192u) return;
    if (len < w * hh * 4u) return;
    void *pool = A.pool_push();
    void *tex = new_texture(g, (uint32_t)w, (uint32_t)hh, 71u);
    if (tex) {
        if (upload_region(tex, (uint32_t)w, (uint32_t)hh, rgba)) {
            if (g->images[id].tex) m_release(g->images[id].tex);
            g->images[id].id = (uint32_t)id;
            g->images[id].w = (uint32_t)w;
            g->images[id].h = (uint32_t)hh;
            g->images[id].tex = tex;
        } else {
            m_release(tex);
        }
    }
    A.pool_pop(pool);
}

void bym_mac_gpu_image_release(uint64_t h, uint64_t id) {
    Gpu *g = (Gpu *)(uintptr_t)h;
    if (!g || id == 0u || id >= IMG_SLOTS) return;
    void *pool = A.pool_push();
    if (g->images[id].tex) m_release(g->images[id].tex);
    g->images[id].tex = NULL;
    g->images[id].id = 0u;
    A.pool_pop(pool);
}

uint64_t bym_mac_gpu_watch_fd(uint64_t h, int32_t fd, uint32_t kind) {
    if (!h || fd < 0 || !A.source_type_read || !A.dispatch_src_create || !A.dispatch_src_event_f || !A.dispatch_src_cancel_f || !A.dispatch_set_ctx || !A.dispatch_resume || !A.dispatch_global_q) return 0u;
    int32_t dup_fd = dup(fd);
    if (dup_fd < 0) return 0u;
    WatchCtx *w = calloc(1u, sizeof(*w));
    if (!w) { close(dup_fd); return 0u; }
    void *queue = A.dispatch_global_q(0, 0);
    if (!queue) { close(dup_fd); free(w); return 0u; }
    void *src = A.dispatch_src_create(A.source_type_read, (uintptr_t)dup_fd, 0u, queue);
    if (!src) { close(dup_fd); free(w); return 0u; }
    w->orig_fd = fd;
    w->dup_fd = dup_fd;
    w->kind = kind;
    w->gpu = h;
    w->src = src;
    w->armed = true;
    A.dispatch_set_ctx(src, w);
    A.dispatch_src_event_f(src, watch_fire);
    A.dispatch_src_cancel_f(src, watch_cancel);
    pthread_mutex_lock(&g_watch_mu);
    uint32_t idx = WATCH_SLOTS;
    for (uint32_t i = 0; i < WATCH_SLOTS; i++) {
        if (!g_watches[i]) { idx = i; break; }
    }
    if (idx == WATCH_SLOTS) {
        pthread_mutex_unlock(&g_watch_mu);
        w->canceled = true;
        w->armed = true;
        A.dispatch_set_ctx(src, w);
        A.dispatch_cancel(src);
        A.dispatch_resume(src);
        return 0u;
    }
    if (!g_watch_gen[idx]) g_watch_gen[idx] = 1u;
    uint32_t gen = g_watch_gen[idx];
    g_watches[idx] = w;
    pthread_mutex_unlock(&g_watch_mu);
    A.dispatch_resume(src);
    return ((uint64_t)gen << 16u) | (uint64_t)(idx + 1u);
}

uint64_t bym_mac_gpu_rearm_fd(uint64_t watch) {
    if (!watch) return 0u;
    uint32_t ix = (uint32_t)(watch & 0xFFFFu);
    if (ix == 0u || ix > WATCH_SLOTS) return 0u;
    pthread_mutex_lock(&g_watch_mu);
    WatchCtx *w = g_watches[ix - 1u];
    uint32_t gen = g_watch_gen[ix - 1u];
    if (!w || w->canceled || (uint32_t)(watch >> 16u) != gen) {
        pthread_mutex_unlock(&g_watch_mu);
        return 0u;
    }
    if (!w->armed) {
        w->fired = false;
        w->armed = true;
        if (A.dispatch_resume) A.dispatch_resume(w->src);
    }
    pthread_mutex_unlock(&g_watch_mu);
    return 1u;
}

uint64_t bym_mac_gpu_unwatch_fd(uint64_t watch) {
    if (!watch) return 0u;
    uint32_t ix = (uint32_t)(watch & 0xFFFFu);
    if (ix == 0u || ix > WATCH_SLOTS) return 0u;
    pthread_mutex_lock(&g_watch_mu);
    WatchCtx *w = g_watches[ix - 1u];
    uint32_t gen = g_watch_gen[ix - 1u];
    if (!w || w->canceled || (uint32_t)(watch >> 16u) != gen) {
        pthread_mutex_unlock(&g_watch_mu);
        return 0u;
    }
    g_watches[ix - 1u] = NULL;
    uint32_t ng = gen + 1u;
    g_watch_gen[ix - 1u] = ng ? ng : 1u;
    w->canceled = true;
    bool need_resume = !w->armed;
    w->armed = true;
    pthread_mutex_unlock(&g_watch_mu);
    A.dispatch_cancel(w->src);
    if (need_resume && A.dispatch_resume) A.dispatch_resume(w->src);
    return 1u;
}

uint64_t bym_mac_gpu_take_wake(uint64_t h) {
    uint64_t out = 0u;
    pthread_mutex_lock(&g_watch_mu);
    for (uint32_t i = 0; i < WATCH_SLOTS; i++) {
        WatchCtx *w = g_watches[i];
        if (w && !w->canceled && w->gpu == h && w->fired) {
            w->fired = false;
            out = ((uint64_t)w->kind << 32u) | (uint64_t)(uint32_t)w->orig_fd;
            break;
        }
    }
    pthread_mutex_unlock(&g_watch_mu);
    return out;
}

uint64_t bym_mac_gpu_present(uint64_t h,
    const QuadInst *quads, uint64_t quad_count,
    const TriInst *tris, uint64_t tri_count,
    const TextRun *runs, uint64_t run_count,
    const uint8_t *text_bytes, uint64_t text_len,
    const uint8_t *strokes_raw, uint64_t stroke_count,
    const ImageInst *images, uint64_t image_count,
    const ClipRect *clips, uint64_t clip_count,
    uint64_t flags, uint64_t sidebar_w_milli)
{
    Gpu *g = (Gpu *)(uintptr_t)h;
    if (!g) return 0;
    (void)flags; (void)sidebar_w_milli;
    void *pool = A.pool_push();
    uint32_t qn = (uint32_t)(quad_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : quad_count);
    uint32_t tn = (uint32_t)(tri_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : tri_count);
    uint32_t rn = (uint32_t)(run_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : run_count);
    uint32_t sn = (uint32_t)(stroke_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : stroke_count);
    uint32_t imn = (uint32_t)(image_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : image_count);
    uint32_t cn = (uint32_t)(clip_count > 0xFFFFFFFFu ? 0xFFFFFFFFu : clip_count);
    const StrokeInst *strokes = (const StrokeInst *)strokes_raw;
    if (!ensure_sort((void **)&g->q_sort, &g->q_cap, qn, sizeof(QuadInst)) ||
        !ensure_sort((void **)&g->t_sort, &g->t_cap, tn, sizeof(TriInst)) ||
        !ensure_sort((void **)&g->s_sort, &g->s_cap, sn, sizeof(StrokeInst)) ||
        !ensure_sort((void **)&g->i_sort, &g->i_cap, imn, sizeof(ImageInst)) ||
        !ensure_sort((void **)&g->x_sort, &g->x_cap, rn + 8u, sizeof(ImageInst)) ||
        !ensure_sort((void **)&g->x_slot, &g->x_slot_cap, rn + 8u, sizeof(uint32_t))) {
        A.pool_pop(pool);
        return 0;
    }
    uint32_t xtn = 0u;
    for (uint32_t i = 0; i < rn; i++) {
        build_text_line(g, &runs[i], text_bytes, text_len, g->x_sort, g->x_slot, &xtn, clips, cn, (uint32_t)(rn + 8u));
    }
    if (!g->x_sort) { A.pool_pop(pool); return 0; }
    ImageInst *x_sorted = calloc((size_t)(xtn + 1u), sizeof(ImageInst));
    uint32_t *x_sorted_slots = calloc((size_t)(xtn + 1u), sizeof(uint32_t));
    if (!x_sorted || !x_sorted_slots) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    uint32_t quads_cur[512], quads_off[513];
    uint32_t tris_cur[512], tris_off[513];
    uint32_t strokes_cur[512], strokes_off[513];
    uint32_t images_cur[512], images_off[513];
    uint32_t texts_cur[512], texts_off[513];
    sort_quads(quads, qn, g->q_sort, quads_cur, quads_off);
    sort_tris(tris, tn, g->t_sort, tris_cur, tris_off);
    sort_strokes(strokes, sn, g->s_sort, strokes_cur, strokes_off);
    sort_images(images, imn, g->i_sort, images_cur, images_off);
    sort_texts(g->x_sort, xtn, g->x_slot, x_sorted, x_sorted_slots, texts_cur, texts_off);
    ClipRect zero_clip;
    memset(&zero_clip, 0, sizeof(zero_clip));
    if (!ensure_buffer(g, &g->buf_quads, &g->cap_quads, g->q_sort, (size_t)qn * sizeof(QuadInst)) ||
        !ensure_buffer(g, &g->buf_tris, &g->cap_tris, g->t_sort, (size_t)tn * sizeof(TriInst)) ||
        !ensure_buffer(g, &g->buf_strokes, &g->cap_strokes, g->s_sort, (size_t)sn * sizeof(StrokeInst)) ||
        !ensure_buffer(g, &g->buf_images, &g->cap_images, g->i_sort, (size_t)imn * sizeof(ImageInst)) ||
        !ensure_buffer(g, &g->buf_text, &g->cap_text, x_sorted, (size_t)xtn * sizeof(ImageInst)) ||
        !ensure_buffer(g, &g->buf_clips, &g->cap_clips, cn ? (const void *)clips : (const void *)&zero_clip, cn ? (size_t)cn * sizeof(ClipRect) : sizeof(ClipRect))) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    void *drawable = m_obj0(g->layer, "nextDrawable");
    if (!drawable) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    void *target = m_obj0(drawable, "texture");
    if (!target) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    void *cb = m_obj0(g->queue, "commandBuffer");
    if (!cb) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    void *rpd = m_obj0(C("MTLRenderPassDescriptor"), "renderPassDescriptor");
    if (!rpd) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    void *ca = m_obj0(rpd, "colorAttachments");
    void *att = m_obj1u(ca, "objectAtIndexedSubscript:", 0);
    m_void1(att, "setTexture:", target);
    m_u64(att, "setLoadAction:", 2);
    m_u64(att, "setStoreAction:", 1);
    m_clear(att, "setClearColor:", (MTLClearColor){ 0.012, 0.012, 0.013, 1.0 });
    void *enc = m_obj1(cb, "renderCommandEncoderWithDescriptor:", rpd);
    if (!enc) {
        free(x_sorted); free(x_sorted_slots);
        A.pool_pop(pool);
        return 0;
    }
    uint32_t tex_w = (uint32_t)m_u64r(target, "width");
    uint32_t tex_h = (uint32_t)m_u64r(target, "height");
    if (!tex_w) tex_w = (uint32_t)llround((double)g->width * g->scale);
    if (!tex_h) tex_h = (uint32_t)llround((double)g->height * g->scale);
    FrameUniforms u;
    u.viewport_pt[0] = (float)g->width;
    u.viewport_pt[1] = (float)g->height;
    u.scale = g->scale;
    u.frame_ix = (uint32_t)(g->frame_ix++);
    float px[2] = { (float)tex_w, (float)tex_h };
    float proj[2] = { px[0], px[1] };
    for (uint32_t layer = 0; layer < 2u; layer++) {
        for (uint32_t band = 0; band < 256u; band++) {
            draw_layer_band(g, enc, &u, px, proj, layer, band,
                g->q_sort, qn, quads_off,
                g->t_sort, tn, tris_off,
                g->i_sort, imn, images_off,
                g->s_sort, sn, strokes_off,
                x_sorted, xtn, texts_off, x_sorted_slots,
                g->buf_quads, g->buf_tris, g->buf_strokes, g->buf_images, g->buf_text, g->buf_clips);
        }
    }
    m_void0(enc, "endEncoding");
    m_void1(cb, "presentDrawable:", drawable);
    m_void0(cb, "commit");
    m_void0(cb, "waitUntilCompleted");
    free(x_sorted);
    free(x_sorted_slots);
    A.pool_pop(pool);
    return 1u;
}
