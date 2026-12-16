#include "pngscale.h"

#include <QtEndian>
#include <png.h>
#include <vector>

namespace
{
struct Sum {
    quint64 r, g, b, a;

    void add(const Sum &s, unsigned weight)
    {
        r += s.r * weight;
        g += s.g * weight;
        b += s.b * weight;
        a += s.a * weight;
    }
};

struct Rows {
    QByteArrayView input;
    std::vector<uchar> pixels;
    std::vector<Sum> line, total;
};

void readBytes(png_structp png, png_bytep dest, png_size_t count)
{
    auto &bytes = *static_cast<QByteArrayView *>(png_get_io_ptr(png));
    if (count > size_t(bytes.size())) {
        png_error(png, "Truncated PNG");
    }
    memcpy(dest, bytes.data(), count);
    bytes = bytes.sliced(count);
}

// Each source pixel spans 'out' units and each output pixel spans 'in'.
// During reduction a source pixel can straddle at most one boundary.
struct Axis {
    const int in, out;
    int remaining = in;
    int index = 0;

    template<typename F>
    void advance(F emitPart)
    {
        const int first = std::min(out, remaining);
        remaining -= first;
        emitPart(index, first, remaining == 0);
        if (!remaining) {
            ++index;
            remaining = in - (out - first);
            if (first < out) {
                emitPart(index, out - first, false);
            }
        }
    }
};

// RGB rows stay packed. Accumulate the horizontal average in registers,
// then apply the vertical weights without an intermediate scanline.
bool decodeRgb(png_structp png, Rows &rows, QImage &image, const std::atomic_bool &canceled, int w, int h)
{
    const double scale = 1.0 / (qint64(w) * h);
    Axis vertical{h, image.height()};
    for (int y = 0; y < h; ++y) {
        if (canceled.load(std::memory_order_relaxed)) {
            return false;
        }
        png_read_row(png, rows.pixels.data(), nullptr);
        const int first = std::min(vertical.out, vertical.remaining);
        const int carry = vertical.out - first;
        const bool complete = first == vertical.remaining;
        auto *dst = reinterpret_cast<QRgb *>(image.scanLine(vertical.index));
        Axis horizontal{w, image.width()};
        unsigned r = 0, g = 0, b = 0;
        for (int x = 0; x < w; ++x) {
            const auto *p = rows.pixels.data() + 3 * x;
            horizontal.advance([&](int i, unsigned weight, bool ready) {
                r += p[0] * weight;
                g += p[1] * weight;
                b += p[2] * weight;
                if (!ready) {
                    return;
                }
                auto &s = rows.total[i];
                s.r += qint64(r) * first;
                s.g += qint64(g) * first;
                s.b += qint64(b) * first;
                if (complete) {
                    auto rounded = [scale](qint64 v) { return int(v * scale + 0.5); };
                    dst[i] = qRgb(rounded(s.r), rounded(s.g), rounded(s.b));
                    s.r = qint64(r) * carry;
                    s.g = qint64(g) * carry;
                    s.b = qint64(b) * carry;
                }
                r = g = b = 0;
            });
        }
        vertical.advance([](int, int, bool) {});
    }
    png_read_end(png, nullptr);
    return true;
}

// Keep all owning objects outside libpng's longjmp boundary.
bool decode(png_structp png, png_infop info, Rows &rows, QImage &image, const std::atomic_bool &canceled)
{
    if (setjmp(png_jmpbuf(png))) {
        return false;
    }
    png_set_read_fn(png, &rows.input, readBytes);
    png_read_info(png, info);
    const int w = png_get_image_width(png, info);
    const int h = png_get_image_height(png, info);
    png_read_update_info(png, info);
    if (png_get_rowbytes(png, info) != rows.pixels.size()) {
        return false;
    }
    if (png_get_color_type(png, info) == PNG_COLOR_TYPE_RGB) {
        return decodeRgb(png, rows, image, canceled, w, h);
    }
    const quint64 divisor = quint64(w) * h * 255;
    Axis vertical{h, image.height()};
    for (int y = 0; y < h; ++y) {
        if (canceled.load(std::memory_order_relaxed)) {
            return false;
        }
        png_read_row(png, rows.pixels.data(), nullptr);
        std::fill(rows.line.begin(), rows.line.end(), Sum{});
        Axis horizontal{w, image.width()};
        for (int x = 0; x < w; ++x) {
            const auto *p = rows.pixels.data() + 4 * x;
            const unsigned a = p[3];
            const Sum pixel{p[0] * a, p[1] * a, p[2] * a, 255 * a};
            horizontal.advance([&](int i, int weight, bool) {
                rows.line[i].add(pixel, weight);
            });
        }
        vertical.advance([&](int j, int weight, bool complete) {
            auto *dst = reinterpret_cast<QRgb *>(image.scanLine(j));
            for (int i = 0; i < image.width(); ++i) {
                auto &s = rows.total[i];
                s.add(rows.line[i], weight);
                if (complete) {
                    auto round = [divisor](quint64 v) { return (v + divisor / 2) / divisor; };
                    dst[i] = qRgba(round(s.r), round(s.g), round(s.b), round(s.a));
                    s = {};
                }
            }
        });
    }
    png_read_end(png, nullptr);
    return true;
}
}

bool downscalePng(const QByteArray &data, QSize target, const std::atomic_bool &canceled, QImage &image)
{
    if (data.size() < 33 || QByteArrayView(data).sliced(8, 8) != QByteArrayView("\0\0\0\rIHDR", 8)) {
        return false;
    }
    if (target.isEmpty() || png_sig_cmp(reinterpret_cast<png_const_bytep>(data.constData()), 0, 8)) {
        return false;
    }
    const auto *p = data.constData();
    const unsigned w = qFromBigEndian<quint32>(p + 16);
    const unsigned h = qFromBigEndian<quint32>(p + 20);
    const quint64 area = quint64(w) * h;
    // Match the 1 GiB Qt fallback ceiling.
    if (area > (1ULL << 28) || w > 1000000 || h > 1000000
        || unsigned(target.width()) > w || unsigned(target.height()) > h || target == QSize(w, h)
        || p[24] != 8 || (p[25] != PNG_COLOR_TYPE_RGBA && p[25] != PNG_COLOR_TYPE_RGB) || p[28]) {
        return false;
    }
    // Leave metadata requiring special handling (profiles, transparency, EXIF) to Qt.
    qsizetype offset = 8;
    while (offset <= data.size() - 12) {
        const QByteArrayView type(p + offset + 4, 4);
        if (type == "IDAT") {
            break;
        }
        if (type != "IHDR" && type != "pHYs" && type != "sRGB" && type != "tEXt" && type != "tIME") {
            return false;
        }
        offset += 12LL + qFromBigEndian<quint32>(p + offset);
    }

    image = QImage(target, QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return true;
    }
    const bool rgb = p[25] == PNG_COLOR_TYPE_RGB;
    Rows rows{data, std::vector<uchar>((rgb ? 3 : 4) * w), std::vector<Sum>(rgb ? 0 : target.width()), std::vector<Sum>(target.width())};
    auto *png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    auto *info = png ? png_create_info_struct(png) : nullptr;
    if (!info || !decode(png, info, rows, image, canceled)) {
        image = {};
    }
    png_destroy_read_struct(&png, &info, nullptr);
    return true;
}
