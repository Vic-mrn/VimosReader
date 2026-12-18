#include "mupdf_doc.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace vimo {

static std::string g_customEpubFontPath;

static fz_font* vimoLoadSystemFont(fz_context* ctx, const char* name, int /*bold*/, int /*italic*/, int /*needs_exact_metrics*/) {
    if (!name || g_customEpubFontPath.empty()) return nullptr;
    if (std::strcmp(name, "VimoUserFont") == 0) {
        return fz_new_font_from_file(ctx, nullptr, g_customEpubFontPath.c_str(), 0, 0);
    }
    return nullptr;
}

MuPdfDocument::MuPdfDocument(BookFormat fmt) : format_(fmt) {}

MuPdfDocument::~MuPdfDocument() {
    close();
}

void MuPdfDocument::close() {
    if (ctx_) {
        if (doc_) {
            fz_drop_document(ctx_, doc_);
            doc_ = nullptr;
        }
        fz_drop_context(ctx_);
        ctx_ = nullptr;
    }
    pageCount_ = 0;
    reflowable_ = false;
    title_.clear();
    author_.clear();
}

bool MuPdfDocument::open(const std::string& path, bool lowMemoryMode) {
    close();
    lastError_.clear();

    size_t storeSize = lowMemoryMode ? (40u * 1024u * 1024u) : (96u * 1024u * 1024u);
    ctx_ = fz_new_context(nullptr, nullptr, storeSize);
    if (!ctx_) {
        lastError_ = tr("Failed to initialize MuPDF engine.",
                        "No se pudo inicializar el motor MuPDF.",
                        "Não foi possível iniciar o motor MuPDF.");
        return false;
    }

    bool ok = false;
    const char* cpath = path.c_str();
    fz_var(ok);

    fz_try(ctx_) {
        fz_install_load_system_font_funcs(ctx_, vimoLoadSystemFont, nullptr, nullptr);
        fz_register_document_handlers(ctx_);
        doc_ = fz_open_document(ctx_, cpath);
        if (doc_) {
            if (fz_needs_password(ctx_, doc_)) {
                fz_authenticate_password(ctx_, doc_, "");
            }
            reflowable_ = (fz_is_document_reflowable(ctx_, doc_) != 0);
            if (reflowable_) {
                fz_layout_document(ctx_, doc_, 640.0f, 880.0f, 18.0f);
            }
            pageCount_ = fz_count_pages(ctx_, doc_);
            ok = (pageCount_ > 0);
        }
    }
    fz_catch(ctx_) {
        ok = false;
    }

    if (!ok) {
        lastError_ = tr("Could not open document (corrupted or protected).",
                        "No se pudo abrir el documento (archivo dañado o protegido).",
                        "Não foi possível abrir o documento (corrompido ou protegido).");
        close();
        return false;
    }

    loadMetadata();
    return true;
}

void MuPdfDocument::loadMetadata() {
    if (!ctx_ || !doc_) return;
    char buf[512];

    fz_try(ctx_) {
        std::memset(buf, 0, sizeof(buf));
        if (fz_lookup_metadata(ctx_, doc_, FZ_META_INFO_TITLE, buf, sizeof(buf)) > 0 && buf[0]) {
            title_ = buf;
        }
        std::memset(buf, 0, sizeof(buf));
        if (fz_lookup_metadata(ctx_, doc_, FZ_META_INFO_AUTHOR, buf, sizeof(buf)) > 0 && buf[0]) {
            author_ = buf;
        }
    }
    fz_catch(ctx_) {
        // Metadata is optional
    }
}

void MuPdfDocument::layout(float width, float height, float fontSize, int margin, float lineHeight,
                           const std::string& customFontPath) {
    if (!ctx_ || !doc_ || !reflowable_) return;
    width = std::clamp(width, 280.0f, 1800.0f);
    height = std::clamp(height, 280.0f, 1800.0f);
    fontSize = std::clamp(fontSize, 10.0f, 40.0f);
    margin = std::clamp(margin, 4, 120);
    lineHeight = std::clamp(lineHeight, 1.05f, 2.4f);

    g_customEpubFontPath = customFontPath;

    char css[768];
    if (!customFontPath.empty()) {
        std::snprintf(css, sizeof(css),
                      "@font-face { font-family: 'VimoUserFont'; src: local('VimoUserFont'); } "
                      "body, p, div, span, li { font-family: 'VimoUserFont', serif !important; } "
                      "body { margin: %dpx %dpx %dpx %dpx !important; line-height: %.2f !important; } "
                      "p { line-height: %.2f !important; }",
                      margin, margin, margin, margin, lineHeight, lineHeight);
    } else {
        std::snprintf(css, sizeof(css),
                      "body { margin: %dpx %dpx %dpx %dpx !important; line-height: %.2f !important; } "
                      "p { line-height: %.2f !important; }",
                      margin, margin, margin, margin, lineHeight, lineHeight);
    }

    fz_try(ctx_) {
        fz_set_user_css(ctx_, css);
        fz_set_use_document_css(ctx_, 1);
        fz_layout_document(ctx_, doc_, width, height, fontSize);
        pageCount_ = fz_count_pages(ctx_, doc_);
    }
    fz_catch(ctx_) {
        // Keep previous layout
    }
}

bool MuPdfDocument::pageSize(int index, float& outW, float& outH) {
    outW = 600.0f;
    outH = 800.0f;
    if (!ctx_ || !doc_ || index < 0 || index >= pageCount_) return false;

    fz_page* page = nullptr;
    bool ok = false;
    fz_var(page);
    fz_var(ok);

    fz_try(ctx_) {
        page = fz_load_page(ctx_, doc_, index);
        fz_rect r = fz_bound_page(ctx_, page);
        float w = r.x1 - r.x0;
        float h = r.y1 - r.y0;
        if (w > 1.0f && h > 1.0f) {
            outW = w;
            outH = h;
            ok = true;
        }
    }
    fz_always(ctx_) {
        if (page) fz_drop_page(ctx_, page);
    }
    fz_catch(ctx_) {
        ok = false;
    }
    return ok;
}

bool MuPdfDocument::renderPage(int index, float scale, int maxDim, RenderedPage& out) {
    out.width = 0;
    out.height = 0;
    out.rgba.clear();
    if (!ctx_ || !doc_ || index < 0 || index >= pageCount_) return false;

    float pw = 0.0f, ph = 0.0f;
    if (!pageSize(index, pw, ph)) return false;

    scale = std::clamp(scale, 0.1f, 4.5f);
    if (maxDim > 64) {
        float longest = std::max(pw * scale, ph * scale);
        if (longest > static_cast<float>(maxDim)) {
            scale *= static_cast<float>(maxDim) / longest;
        }
    }

    fz_page* page = nullptr;
    fz_pixmap* pix = nullptr;
    int w = 0, h = 0, n = 0, stride = 0;
    bool ok = false;
    fz_var(page);
    fz_var(pix);
    fz_var(ok);

    fz_try(ctx_) {
        page = fz_load_page(ctx_, doc_, index);
        fz_matrix ctm = fz_scale(scale, scale);
        pix = fz_new_pixmap_from_page(ctx_, page, ctm, fz_device_rgb(ctx_), 0);
        w = fz_pixmap_width(ctx_, pix);
        h = fz_pixmap_height(ctx_, pix);
        n = fz_pixmap_components(ctx_, pix);
        stride = fz_pixmap_stride(ctx_, pix);
        ok = (w > 0 && h > 0 && (n == 1 || n == 3 || n == 4));
    }
    fz_catch(ctx_) {
        ok = false;
    }

    if (ok && pix) {
        const unsigned char* samples = fz_pixmap_samples(ctx_, pix);
        out.width = w;
        out.height = h;
        out.rgba.resize(static_cast<size_t>(w) * h * 4);
        for (int y = 0; y < h; ++y) {
            const unsigned char* srcRow = samples + static_cast<size_t>(y) * stride;
            uint8_t* dstRow = out.rgba.data() + static_cast<size_t>(y) * w * 4;
            if (n == 3) {
                for (int x = 0; x < w; ++x) {
                    dstRow[x * 4 + 0] = srcRow[x * 3 + 0];
                    dstRow[x * 4 + 1] = srcRow[x * 3 + 1];
                    dstRow[x * 4 + 2] = srcRow[x * 3 + 2];
                    dstRow[x * 4 + 3] = 255;
                }
            } else if (n == 4) {
                std::memcpy(dstRow, srcRow, static_cast<size_t>(w) * 4);
            } else {
                for (int x = 0; x < w; ++x) {
                    uint8_t g = srcRow[x];
                    dstRow[x * 4 + 0] = g;
                    dstRow[x * 4 + 1] = g;
                    dstRow[x * 4 + 2] = g;
                    dstRow[x * 4 + 3] = 255;
                }
            }
        }
    }

    if (pix) fz_drop_pixmap(ctx_, pix);
    if (page) fz_drop_page(ctx_, page);
    return ok;
}

void MuPdfDocument::collectOutline(fz_outline* node, int depth, std::vector<TocEntry>& out) {
    while (node) {
        if (node->title && node->title[0]) {
            int pg = -1;
            if (node->uri) {
                fz_location loc = fz_resolve_link(ctx_, doc_, node->uri, nullptr, nullptr);
                pg = fz_page_number_from_location(ctx_, doc_, loc);
            }
            if (pg >= 0 && pg < pageCount_) {
                TocEntry e;
                e.title = node->title;
                e.page = pg;
                e.depth = std::min(depth, 4);
                out.push_back(std::move(e));
            }
        }
        if (node->down && out.size() < 2000) {
            collectOutline(node->down, depth + 1, out);
        }
        node = node->next;
    }
}

std::vector<TocEntry> MuPdfDocument::outline() {
    std::vector<TocEntry> result;
    if (!ctx_ || !doc_) return result;

    fz_outline* root = nullptr;
    fz_var(root);

    fz_try(ctx_) {
        root = fz_load_outline(ctx_, doc_);
        if (root) {
            collectOutline(root, 0, result);
        }
    }
    fz_always(ctx_) {
        if (root) fz_drop_outline(ctx_, root);
    }
    fz_catch(ctx_) {
        result.clear();
    }
    return result;
}

} // namespace vimo
