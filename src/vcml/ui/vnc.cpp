/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/ui/vnc.h"

#ifdef HAVE_ZLIB
#include <zlib.h>
#endif

namespace vcml {
namespace ui {

static const unordered_map<u32, u32> VNC_KEYSYMS = {
    { 0x0030, KEYSYM_0 },
    { 0x0031, KEYSYM_1 },
    { 0x0032, KEYSYM_2 },
    { 0x0033, KEYSYM_3 },
    { 0x0034, KEYSYM_4 },
    { 0x0035, KEYSYM_5 },
    { 0x0036, KEYSYM_6 },
    { 0x0037, KEYSYM_7 },
    { 0x0038, KEYSYM_8 },
    { 0x0039, KEYSYM_9 },

    { 0x0041, KEYSYM_A },
    { 0x0042, KEYSYM_B },
    { 0x0043, KEYSYM_C },
    { 0x0044, KEYSYM_D },
    { 0x0045, KEYSYM_E },
    { 0x0046, KEYSYM_F },
    { 0x0047, KEYSYM_G },
    { 0x0048, KEYSYM_H },
    { 0x0049, KEYSYM_I },
    { 0x004a, KEYSYM_J },
    { 0x004b, KEYSYM_K },
    { 0x004c, KEYSYM_L },
    { 0x004d, KEYSYM_M },
    { 0x004e, KEYSYM_N },
    { 0x004f, KEYSYM_O },
    { 0x0050, KEYSYM_P },
    { 0x0051, KEYSYM_Q },
    { 0x0052, KEYSYM_R },
    { 0x0053, KEYSYM_S },
    { 0x0054, KEYSYM_T },
    { 0x0055, KEYSYM_U },
    { 0x0056, KEYSYM_V },
    { 0x0057, KEYSYM_W },
    { 0x0058, KEYSYM_X },
    { 0x0059, KEYSYM_Y },
    { 0x005a, KEYSYM_Z },
    { 0x0061, KEYSYM_a },
    { 0x0062, KEYSYM_b },
    { 0x0063, KEYSYM_c },
    { 0x0064, KEYSYM_d },
    { 0x0065, KEYSYM_e },
    { 0x0066, KEYSYM_f },
    { 0x0067, KEYSYM_g },
    { 0x0068, KEYSYM_h },
    { 0x0069, KEYSYM_i },
    { 0x006a, KEYSYM_j },
    { 0x006b, KEYSYM_k },
    { 0x006c, KEYSYM_l },
    { 0x006d, KEYSYM_m },
    { 0x006e, KEYSYM_n },
    { 0x006f, KEYSYM_o },
    { 0x0070, KEYSYM_p },
    { 0x0071, KEYSYM_q },
    { 0x0072, KEYSYM_r },
    { 0x0073, KEYSYM_s },
    { 0x0074, KEYSYM_t },
    { 0x0075, KEYSYM_u },
    { 0x0076, KEYSYM_v },
    { 0x0077, KEYSYM_w },
    { 0x0078, KEYSYM_x },
    { 0x0079, KEYSYM_y },
    { 0x007a, KEYSYM_z },

    { 0x0021, KEYSYM_EXCLAIM },
    { 0x0022, KEYSYM_DBLQUOTE },
    { 0x0023, KEYSYM_HASH },
    { 0x0024, KEYSYM_DOLLAR },
    { 0x0025, KEYSYM_PERCENT },
    { 0x0026, KEYSYM_AMPERSAND },
    { 0x0027, KEYSYM_QUOTE },
    { 0x0028, KEYSYM_LEFTPAR },
    { 0x0029, KEYSYM_RIGHTPAR },
    { 0x002a, KEYSYM_ASTERISK },
    { 0x002b, KEYSYM_PLUS },
    { 0x002c, KEYSYM_COMMA },
    { 0x002d, KEYSYM_MINUS },
    { 0x002e, KEYSYM_DOT },
    { 0x002f, KEYSYM_SLASH },
    { 0x003a, KEYSYM_COLON },
    { 0x003b, KEYSYM_SEMICOLON },
    { 0x003c, KEYSYM_LESS },
    { 0x003d, KEYSYM_EQUAL },
    { 0x003e, KEYSYM_GREATER },
    { 0x003f, KEYSYM_QUESTION },
    { 0x0040, KEYSYM_AT },
    { 0x005b, KEYSYM_LEFTBRACKET },
    { 0x005c, KEYSYM_BACKSLASH },
    { 0x005d, KEYSYM_RIGHTBRACKET },
    { 0x005e, KEYSYM_CARET },
    { 0x005f, KEYSYM_UNDERSCORE },
    { 0x0060, KEYSYM_BACKQUOTE },
    { 0x007b, KEYSYM_LEFTBRACE },
    { 0x007c, KEYSYM_PIPE },
    { 0x007d, KEYSYM_RIGHTBRACE },
    { 0x007e, KEYSYM_TILDE },

    { 0xff1b, KEYSYM_ESC },
    { 0xff0d, KEYSYM_ENTER },
    { 0xff08, KEYSYM_BACKSPACE },
    { 0x0020, KEYSYM_SPACE },
    { 0xff09, KEYSYM_TAB },
    { 0xffe1, KEYSYM_LEFTSHIFT },
    { 0xffe2, KEYSYM_RIGHTSHIFT },
    { 0xffe3, KEYSYM_LEFTCTRL },
    { 0xffe4, KEYSYM_RIGHTCTRL },
    { 0xffe9, KEYSYM_LEFTALT },
    { 0xffea, KEYSYM_RIGHTALT },
    { 0xffe7, KEYSYM_LEFTMETA },
    { 0xffe8, KEYSYM_RIGHTMETA },
    { 0xff67, KEYSYM_MENU },
    { 0xffe5, KEYSYM_CAPSLOCK },

    { 0xffbe, KEYSYM_F1 },
    { 0xffbf, KEYSYM_F2 },
    { 0xffc0, KEYSYM_F3 },
    { 0xffc1, KEYSYM_F4 },
    { 0xffc2, KEYSYM_F5 },
    { 0xffc3, KEYSYM_F6 },
    { 0xffc4, KEYSYM_F7 },
    { 0xffc5, KEYSYM_F8 },
    { 0xffc6, KEYSYM_F9 },
    { 0xffc7, KEYSYM_F10 },
    { 0xffc8, KEYSYM_F11 },
    { 0xffc9, KEYSYM_F12 },

    { 0xff61, KEYSYM_PRINT },
    { 0xff14, KEYSYM_SCROLLOCK },
    { 0xff13, KEYSYM_PAUSE },

    { 0xff63, KEYSYM_INSERT },
    { 0xffff, KEYSYM_DELETE },
    { 0xff50, KEYSYM_HOME },
    { 0xff57, KEYSYM_END },
    { 0xff55, KEYSYM_PAGEUP },
    { 0xff56, KEYSYM_PAGEDOWN },

    { 0xff51, KEYSYM_LEFT },
    { 0xff53, KEYSYM_RIGHT },
    { 0xff52, KEYSYM_UP },
    { 0xff54, KEYSYM_DOWN },

    { 0xff7f, KEYSYM_NUMLOCK },
    { 0xffb0, KEYSYM_KP0 },
    { 0xffb1, KEYSYM_KP1 },
    { 0xffb2, KEYSYM_KP2 },
    { 0xffb3, KEYSYM_KP3 },
    { 0xffb4, KEYSYM_KP4 },
    { 0xffb5, KEYSYM_KP5 },
    { 0xffb6, KEYSYM_KP6 },
    { 0xffb7, KEYSYM_KP7 },
    { 0xffb8, KEYSYM_KP8 },
    { 0xffb9, KEYSYM_KP9 },
    { 0xff8d, KEYSYM_KPENTER },
    { 0xffab, KEYSYM_KPPLUS },
    { 0xffad, KEYSYM_KPMINUS },
    { 0xffaa, KEYSYM_KPMUL },
    { 0xffaf, KEYSYM_KPDIV },
    { 0xffac, KEYSYM_KPDOT },
    { 0xff97, KEYSYM_KPUP },
    { 0xff99, KEYSYM_KPDOWN },
    { 0xff96, KEYSYM_KPLEFT },
    { 0xff98, KEYSYM_KPRIGHT },
    { 0xff95, KEYSYM_KPHOME },
    { 0xff9c, KEYSYM_KPEND },
    { 0xff9a, KEYSYM_KPPAGEUP },
    { 0xff9b, KEYSYM_KPPAGEDOWN },
    { 0xff9e, KEYSYM_KPINSERT },
    { 0xff9f, KEYSYM_KPDELETE },
};

static u32 vnc_keysym_to_vcml_keysym(u32 keysym) {
    const auto it = VNC_KEYSYMS.find(keysym);
    if (it != VNC_KEYSYMS.end())
        return it->second;
    return KEYSYM_NONE;
}

static vnc_pixelformat pixelformat_from_mode(const videomode& vm) {
    vnc_pixelformat format{};
    format.bpp = vm.bpp * 8;
    format.depth = vm.r.size + vm.g.size + vm.b.size;
    format.endian = 0;
    format.truecolor = 1;
    format.rmax = bitmask(vm.r.size);
    format.gmax = bitmask(vm.g.size);
    format.bmax = bitmask(vm.b.size);
    format.roff = vm.r.offset;
    format.goff = vm.g.offset;
    format.boff = vm.b.offset;
    return format;
}

static bool operator==(const vnc_pixelformat& a, const vnc_pixelformat& b) {
    return a.bpp == b.bpp && a.depth == b.depth && a.endian == b.endian &&
           a.truecolor == b.truecolor && a.rmax == b.rmax &&
           a.gmax == b.gmax && a.bmax == b.bmax && a.roff == b.roff &&
           a.goff == b.goff && a.boff == b.boff;
}

static bool operator!=(const vnc_pixelformat& a, const vnc_pixelformat& b) {
    return !operator==(a, b);
}

static bool vnc_channel_fits(u16 max, u8 off, u8 bpp) {
    return off < bpp && max <= bitmask(bpp - off);
}

static u32 vnc_read_pixel(u32 x, u32 y, const u8* fb, const videomode& vm) {
    const u8* ptr = fb + y * vm.stride + x * vm.bpp;
    switch (vm.bpp) {
    case 1:
        return mwr::read_once<u8>(ptr);
    case 2:
        return mwr::read_once<u16>(ptr);
    case 3:
        return (u32)mwr::read_once<u8>(ptr) |
               (u32)mwr::read_once<u8>(ptr + 1) << 8 |
               (u32)mwr::read_once<u8>(ptr + 2) << 16;
    case 4:
        return mwr::read_once<u32>(ptr);
    default:
        VCML_ERROR("unsupported videomode");
    }
}

static u32 vnc_shift(u32 pixel, int shift) {
    if (shift > 0)
        return pixel >> shift;
    if (shift < 0)
        return pixel << -shift;
    return pixel;
}

static u32 vnc_bswap(u32 pixel, u8 bpp) {
    switch (bpp) {
    case 16:
        return bswap((u16)pixel);
    case 24:
        return bswap(pixel) >> 8;
    case 32:
        return bswap(pixel);
    default:
        return pixel;
    }
}

static u32 vnc_convert_pixel(u32 pixel, const vnc_pixelformat& src,
                             const vnc_pixelformat& dst) {
    if (src.endian)
        pixel = vnc_bswap(pixel, src.bpp);

    u32 r = (pixel >> src.roff) & src.rmax;
    u32 g = (pixel >> src.goff) & src.gmax;
    u32 b = (pixel >> src.boff) & src.bmax;

    r = vnc_shift(r, popcnt(src.rmax) - popcnt(dst.rmax));
    g = vnc_shift(g, popcnt(src.gmax) - popcnt(dst.gmax));
    b = vnc_shift(b, popcnt(src.bmax) - popcnt(dst.bmax));

    return r << dst.roff | g << dst.goff | b << dst.boff;
}

template <typename EMIT>
static void vnc_emit_pixel(u32 pixel, const vnc_pixelformat& fmt, EMIT emit) {
    u32 nbytes = fmt.bpp / 8;
    for (u32 i = 0; i < nbytes; i++) {
        u32 byte = fmt.endian ? nbytes - 1 - i : i;
        emit((u8)(pixel >> (byte * 8)));
    }
}

static void vnc_encode_hextile(vector<u8>& data, u32 x, u32 y, u32 w, u32 h) {
    assert(x < 16);
    assert(y < 16);
    assert(w > 0 && w <= 16);
    assert(h > 0 && h <= 16);
    data.push_back((x & 0xf) << 4 | (y & 0xf));
    data.push_back(((w - 1) & 0xf) << 4 | ((h - 1) & 0xf));
}

static void vnc_encode_hextile(vector<u8>& d, u32 x, u32 y, u32 w, u32 h,
                               u32 col, const vnc_pixelformat& s,
                               const vnc_pixelformat& c) {
    u32 pixel = vnc_convert_pixel(col, s, c);
    vnc_emit_pixel(pixel, c, [&d](u8 byte) { d.push_back(byte); });

    vnc_encode_hextile(d, x, y, w, h);
}

#ifdef HAVE_ZLIB

struct vnc_cpixel {
    u32 mask;  // bits of a pixel that hold color information
    u32 shift; // bits of a pixel below the bytes that get transmitted
    u32 size;  // bytes per compressed pixel
    bool big;  // most significant byte goes first
};

// ZRLE drops the unused byte of 32bit pixels, if the color information fits
// into the three least significant or the three most significant bytes (RFC
// 6143, section 7.7.5). The RFC also wants the depth to be 24 or less, but
// clients decide this using the color masks alone and ignore the depth.
static vnc_cpixel vnc_cpixel_from_format(const vnc_pixelformat& fmt) {
    vnc_cpixel cpx{};
    cpx.mask = (u32)fmt.rmax << fmt.roff | (u32)fmt.gmax << fmt.goff |
               (u32)fmt.bmax << fmt.boff;
    cpx.shift = 0;
    cpx.size = fmt.bpp / 8;
    cpx.big = fmt.endian;

    if (fmt.bpp == 32) {
        if (!(cpx.mask & 0xff000000)) {
            cpx.size = 3;
        } else if (!(cpx.mask & 0x000000ff)) {
            cpx.size = 3;
            cpx.shift = 8;
        }
    }

    return cpx;
}

static void vnc_emit_cpixel(vector<u8>& out, u32 pixel,
                            const vnc_cpixel& cpx) {
    pixel >>= cpx.shift;
    for (u32 i = 0; i < cpx.size; i++) {
        u32 byte = cpx.big ? cpx.size - 1 - i : i;
        out.push_back((u8)(pixel >> (byte * 8)));
    }
}

static size_t vnc_zrle_runlen_size(size_t len) {
    return (len - 1) / 255 + 1;
}

static void vnc_emit_zrle_runlen(vector<u8>& out, size_t len) {
    for (len--; len >= 255; len -= 255)
        out.push_back(255);
    out.push_back((u8)len);
}

static size_t vnc_zrle_run(const u32* pixels, size_t pos, size_t npixels) {
    size_t len = 1;
    while (pos + len < npixels && pixels[pos + len] == pixels[pos])
        len++;
    return len;
}

static void vnc_encode_zrle(vector<u8>& out, const u32* pixels, u32 w, u32 h,
                            const vnc_cpixel& cpx) {
    enum zrle_subencodings : u8 {
        ZRLE_RAW = 0,
        ZRLE_SOLID = 1,
        ZRLE_PACKED = 2, // 2..16, holds the palette size
        ZRLE_RLE = 128,
        ZRLE_PALETTE_RLE = 130, // 130..255, holds the palette size + 128
    };

    enum : size_t {
        ZRLE_MAX_PACKED = 16,
        ZRLE_MAX_COLORS = 127,
    };

    assert(w > 0 && w <= 64);
    assert(h > 0 && h <= 64);

    const size_t npixels = (size_t)w * h;

    // the palette index of every pixel is found using a small hash table
    // with open addressing, slots hold the palette index + 1 or 0 if unused
    u32 palette[ZRLE_MAX_COLORS];
    u32 keys[256];
    u8 slots[256] = {};
    u8 indices[64 * 64];
    size_t ncolors = 0;
    bool overflow = false;

    size_t rle_size = 0;
    size_t palette_rle_size = 0;

    for (size_t pos = 0; pos < npixels;) {
        u32 pixel = pixels[pos];
        size_t len = vnc_zrle_run(pixels, pos, npixels);

        rle_size += cpx.size + vnc_zrle_runlen_size(len);
        palette_rle_size += len > 1 ? 1 + vnc_zrle_runlen_size(len) : 1;

        if (!overflow) {
            u8 slot = (u8)((pixel * 0x9e3779b1u) >> 24);
            while (slots[slot] && keys[slot] != pixel)
                slot++;

            if (!slots[slot] && ncolors == ZRLE_MAX_COLORS) {
                overflow = true;
            } else {
                if (!slots[slot]) {
                    palette[ncolors++] = pixel;
                    keys[slot] = pixel;
                    slots[slot] = (u8)ncolors;
                }

                memset(indices + pos, slots[slot] - 1, len);
            }
        }

        pos += len;
    }

    u32 bits = ncolors > 4 ? 4 : ncolors > 2 ? 2 : 1;

    u8 type = ZRLE_RAW;
    size_t size = npixels * cpx.size;

    if (rle_size < size) {
        type = ZRLE_RLE;
        size = rle_size;
    }

    if (!overflow && ncolors <= ZRLE_MAX_PACKED) {
        size_t rowsz = (w * bits + 7) / 8;
        size_t packed_size = ncolors * cpx.size + h * rowsz;
        if (packed_size < size) {
            type = ZRLE_PACKED;
            size = packed_size;
        }
    }

    if (!overflow && ncolors * cpx.size + palette_rle_size < size)
        type = ZRLE_PALETTE_RLE;

    if (ncolors == 1)
        type = ZRLE_SOLID;

    switch (type) {
    case ZRLE_RAW:
        out.push_back(ZRLE_RAW);
        for (size_t pos = 0; pos < npixels; pos++)
            vnc_emit_cpixel(out, pixels[pos], cpx);
        break;

    case ZRLE_SOLID:
        out.push_back(ZRLE_SOLID);
        vnc_emit_cpixel(out, pixels[0], cpx);
        break;

    case ZRLE_PACKED:
        out.push_back((u8)ncolors);
        for (size_t i = 0; i < ncolors; i++)
            vnc_emit_cpixel(out, palette[i], cpx);

        // rows are padded to full bytes, the leftmost pixel uses the msbs
        for (u32 y = 0; y < h; y++) {
            u32 data = 0, nbits = 0;
            for (u32 x = 0; x < w; x++) {
                data = data << bits | indices[y * w + x];
                nbits += bits;
                if (nbits == 8) {
                    out.push_back((u8)data);
                    data = nbits = 0;
                }
            }

            if (nbits > 0)
                out.push_back((u8)(data << (8 - nbits)));
        }
        break;

    case ZRLE_RLE:
        out.push_back(ZRLE_RLE);
        for (size_t pos = 0, len = 0; pos < npixels; pos += len) {
            len = vnc_zrle_run(pixels, pos, npixels);
            vnc_emit_cpixel(out, pixels[pos], cpx);
            vnc_emit_zrle_runlen(out, len);
        }
        break;

    case ZRLE_PALETTE_RLE:
        out.push_back((u8)(ncolors + 128));
        for (size_t i = 0; i < ncolors; i++)
            vnc_emit_cpixel(out, palette[i], cpx);

        // runs of a single pixel are sent without a length
        for (size_t pos = 0, len = 0; pos < npixels; pos += len) {
            len = vnc_zrle_run(pixels, pos, npixels);
            if (len > 1) {
                out.push_back(indices[pos] | 0x80);
                vnc_emit_zrle_runlen(out, len);
            } else {
                out.push_back(indices[pos]);
            }
        }
        break;

    default:
        VCML_ERROR("invalid zrle subencoding: %hhu", type);
    }
}

class vnc_deflater
{
private:
    z_stream m_stream;
    u8 m_buffer[4096];

    void deflate(vector<u8>& out, const u8* data, size_t size, int flush) {
        m_stream.next_in = const_cast<u8*>(data);
        m_stream.avail_in = (uInt)size;

        do {
            m_stream.next_out = m_buffer;
            m_stream.avail_out = sizeof(m_buffer);
            int err = ::deflate(&m_stream, flush);
            VCML_REPORT_ON(err == Z_STREAM_ERROR, "deflate failed: %d", err);
            size_t n = sizeof(m_buffer) - m_stream.avail_out;
            out.insert(out.end(), m_buffer, m_buffer + n);
        } while (m_stream.avail_out == 0);
    }

public:
    vnc_deflater(): m_stream(), m_buffer() {
        int err = deflateInit(&m_stream, Z_BEST_SPEED);
        VCML_REPORT_ON(err != Z_OK, "deflateInit failed: %d", err);
    }

    ~vnc_deflater() { deflateEnd(&m_stream); }

    vnc_deflater(const vnc_deflater&) = delete;
    vnc_deflater& operator=(const vnc_deflater&) = delete;

    void write(vector<u8>& out, const u8* data, size_t size) {
        for (size_t n = 0; size > 0; data += n, size -= n) {
            n = min<size_t>(size, 1u << 30);
            deflate(out, data, n, Z_NO_FLUSH);
        }
    }

    void sync(vector<u8>& out) { deflate(out, nullptr, 0, Z_SYNC_FLUSH); }
};

#endif

int vnc::client() {
    const auto& clients = m_socket.clients();
    VCML_REPORT_ON(clients.empty(), "not connected");
    return clients[0];
}

void vnc::flush() {
    if (!m_buffer.empty() && m_socket.is_connected()) {
        m_socket.send(client(), m_buffer.data(), m_buffer.size());
        m_buffer.clear();
    }
}

template <typename T>
T vnc::recv() {
    MWR_REPORT_ON(!m_socket.is_connected(), "not connected");
    T val;
    m_socket.recv(client(), val);
    return host_endian() == ENDIAN_BIG ? val : bswap(val);
}

template <>
vnc_pixelformat vnc::recv() {
    vnc_pixelformat format;
    format.bpp = recv<u8>();
    format.depth = recv<u8>();
    format.endian = recv<u8>();
    format.truecolor = recv<u8>();
    format.rmax = recv<u16>();
    format.gmax = recv<u16>();
    format.bmax = recv<u16>();
    format.roff = recv<u8>();
    format.goff = recv<u8>();
    format.boff = recv<u8>();
    return format;
}

void vnc::recv_padding(size_t n) {
    while (n--)
        recv<u8>();
}

template <>
void vnc::send<u8>(const u8& data) {
    m_buffer.push_back(data);
    if (m_buffer.size() == m_buffer.capacity())
        flush();
}

template <>
void vnc::send(const u16& data) {
    send<u8>(data >> 8);
    send<u8>(data);
}

template <>
void vnc::send(const u32& data) {
    send<u8>(data >> 24);
    send<u8>(data >> 16);
    send<u8>(data >> 8);
    send<u8>(data);
}

template <>
void vnc::send(const i32& data) {
    send<u32>(data);
}

template <>
void vnc::send(const string& s) {
    send((u8*)s.data(), s.size());
}

template <>
void vnc::send(const vector<u8>& vec) {
    send(vec.data(), vec.size());
}

template <>
void vnc::send(const vnc_pixelformat& format) {
    send(format.bpp);
    send(format.depth);
    send(format.endian);
    send(format.truecolor);
    send(format.rmax);
    send(format.gmax);
    send(format.bmax);
    send(format.roff);
    send(format.goff);
    send(format.boff);
}

void vnc::send(const u8* buf, size_t sz) {
    if (sz < m_buffer.capacity() - m_buffer.size()) {
        m_buffer.insert(m_buffer.end(), buf, buf + sz);
        if (m_buffer.capacity() == m_buffer.size())
            flush();
    } else {
        flush();
        m_socket.send(client(), buf, sz);
    }
}

void vnc::send_padding(size_t n) {
    while (n--)
        send<u8>(0);
}

void vnc::send_pixel(u32 pixel) {
    u32 px = vnc_convert_pixel(pixel, m_native, m_client);
    vnc_emit_pixel(px, m_client, [this](u8 byte) { send<u8>(byte); });
}

void vnc::send_pixels(u32 x, u32 y, u32 w, u32 h) {
    const auto& vm = mode();
    bool conv = m_client != m_native;
    size_t size = w * h * m_client.bpp / 8;
    u8* fb = framebuffer() + (y * vm.stride) + (x * vm.bpp);

    if (x == 0 && y == 0 && w == vm.xres && h == vm.yres && !conv) {
        send(fb, size);
        return;
    }

    for (u32 j = 0; j < h; j++, fb += vm.stride) {
        if (!conv) {
            send(fb, w * vm.bpp);
        } else {
            for (u32 i = 0; i < w; i++)
                send_pixel(vnc_read_pixel(i, 0, fb, vm));
        }
    }
}

void vnc::send_framebuffer_raw() {
    send_pixels(0, 0, xres(), yres());
}

#ifdef MWR_GCC
// gcc 13+14 tsan falls over itself trying to compile this, so disable it
__attribute__((no_sanitize("thread")))
#endif
void vnc::send_framebuffer_hextile(u32 x, u32 y, u32 w, u32 h,
                                   optional<u32>& bg, optional<u32>& fg) {
    enum hextile_flags : u8 {
        HEXTILE_RAW = 1,
        HEXTILE_BACKGROUND = 2,
        HEXTILE_FOREGROUND = 4,
        HEXTILE_ANY_SUBRECTS = 8,
        HEXTILE_COLORED_SUBRECTS = 16,
    };

    const auto& vm = mode();
    size_t ntiles = 0, ncolors = 0, nback = 0, nfront = 0;

    u8* fb = framebuffer() + y * vm.stride + x * vm.bpp;
    u32 back = 0, front = 0;

    for (u32 j = 0; j < h; j++) {
        for (u32 i = 0; i < w; i++) {
            u32 pixel = vnc_read_pixel(i, j, fb, vm);
            switch (ncolors) {
            case 0:
                back = pixel;
                ncolors++;
                break;
            case 1:
                if (pixel != back) {
                    front = pixel;
                    ncolors++;
                }
                break;
            case 2:
                if (pixel == back)
                    nback++;
                else if (pixel == front)
                    nfront++;
                else
                    ncolors++;
                break;
            default:
                break;
            }
        }

        if (ncolors > 2)
            break;
    }

    if (ncolors > 1 && nfront > nback)
        std::swap(back, front);

    u8 flags = 0;
    if (!bg || *bg != back) {
        flags |= HEXTILE_BACKGROUND;
        bg = back;
    }

    if (ncolors > 1 && ncolors < 3 && (!fg || *fg != front)) {
        flags |= HEXTILE_FOREGROUND;
        fg = front;
    }

    vector<u8> tiles;
    switch (ncolors) {
    case 1: // single color tile
        break;
    case 2: { // tile with foreground and background
        flags |= HEXTILE_ANY_SUBRECTS;
        for (u32 j = 0; j < h; j++) {
            u32 left = w;
            for (u32 i = 0; i < w; i++) {
                u32 px = vnc_read_pixel(i, j, fb, vm);
                if (px == fg)
                    left = min(left, i);
                else if (left < w) {
                    vnc_encode_hextile(tiles, left, j, i - left, 1);
                    left = w;
                    ntiles++;
                }
            }

            if (left < w) {
                vnc_encode_hextile(tiles, left, j, w - left, 1);
                ntiles++;
            }
        }
        break;
    }

    default: // multicolor tile
        flags |= HEXTILE_ANY_SUBRECTS;
        flags |= HEXTILE_COLORED_SUBRECTS;
        fg = std::nullopt;
        for (u32 j = 0; j < h; j++) {
            u32 left = w;
            optional<u32> color;
            for (u32 i = 0; i < w; i++) {
                u32 px = vnc_read_pixel(i, j, fb, vm);
                if (!color && px != bg) {
                    color = px;
                    left = i;
                } else if (color && px != color) {
                    vnc_encode_hextile(tiles, left, j, i - left, 1, *color,
                                       m_native, m_client);
                    ntiles++;
                    color = std::nullopt;
                    if (px != bg) {
                        color = px;
                        left = i;
                    }
                }
            }

            if (color) {
                vnc_encode_hextile(tiles, left, j, w - left, 1, *color,
                                   m_native, m_client);
                color = std::nullopt;
                ntiles++;
            }
        }
        break;
    }

    // use raw encoding if tiles take up too much space
    if (tiles.size() > w * h * vm.bpp) {
        flags = HEXTILE_RAW;
        bg = std::nullopt;
        fg = std::nullopt;
    }

    send<u8>(flags);
    if (flags & HEXTILE_RAW)
        send_pixels(x, y, w, h);
    if (flags & HEXTILE_BACKGROUND)
        send_pixel(*bg);
    if (flags & HEXTILE_FOREGROUND)
        send_pixel(*fg);
    if (flags & HEXTILE_ANY_SUBRECTS) {
        send<u8>(ntiles);
        send(tiles);
    }
}

void vnc::send_framebuffer_hextile() {
    optional<u32> bg, fg;

    const videomode& vm = mode();
    for (u32 y = 0; y < vm.yres; y += 16) {
        for (u32 x = 0; x < vm.xres; x += 16) {
            u32 w = min(16u, vm.xres - x);
            u32 h = min(16u, vm.yres - y);
            send_framebuffer_hextile(x, y, w, h, bg, fg);
        }
    }
}

#ifdef HAVE_ZLIB
void vnc::send_framebuffer_zlib() {
    const videomode& vm = mode();
    const bool needs_conv = m_client != m_native;
    const u8* fb = framebuffer();

    if (!m_zlib)
        m_zlib = new vnc_deflater();

    vector<u8> row;
    vector<u8> zdata;

    auto emit = [&row](u8 byte) { row.push_back(byte); };

    for (u32 y = 0; y < vm.yres; y++, fb += vm.stride) {
        if (!needs_conv) {
            m_zlib->write(zdata, fb, vm.xres * vm.bpp);
        } else {
            row.clear();
            for (u32 x = 0; x < vm.xres; x++) {
                u32 pixel = vnc_read_pixel(x, 0, fb, vm);
                pixel = vnc_convert_pixel(pixel, m_native, m_client);
                vnc_emit_pixel(pixel, m_client, emit);
            }

            m_zlib->write(zdata, row.data(), row.size());
        }
    }

    m_zlib->sync(zdata);

    send<u32>(zdata.size());
    send(zdata);
}

void vnc::send_framebuffer_zrle() {
    const videomode& vm = mode();
    const vnc_cpixel cpx = vnc_cpixel_from_format(m_client);
    const bool conv = m_client != m_native;
    const u8* fb = framebuffer();

    u32 pixels[64 * 64];

    if (!m_zrle)
        m_zrle = new vnc_deflater();

    vector<u8> tile;
    vector<u8> zdata;

    for (u32 y = 0; y < vm.yres; y += 64) {
        for (u32 x = 0; x < vm.xres; x += 64) {
            u32 w = min(64u, vm.xres - x);
            u32 h = min(64u, vm.yres - y);

            u32* dest = pixels;
            for (u32 j = 0; j < h; j++) {
                for (u32 i = 0; i < w; i++) {
                    u32 pixel = vnc_read_pixel(x + i, y + j, fb, vm);
                    if (conv)
                        pixel = vnc_convert_pixel(pixel, m_native, m_client);
                    *dest++ = pixel & cpx.mask;
                }
            }

            tile.clear();
            vnc_encode_zrle(tile, pixels, w, h, cpx);
            m_zrle->write(zdata, tile.data(), tile.size());
        }
    }

    m_zrle->sync(zdata);

    send<u32>(zdata.size());
    send(zdata);
}

#endif

void vnc::send_framebuffer(i32 encoding) {
    const videomode& vm = mode();
    send<u8>(VNC_FRAMEBUFFER_UPDATE);
    send_padding(1);
    send<u16>(1); // one square
    send<u16>(0); // change caused by server
    send<u16>(0); // change caused no errors
    send<u16>(vm.xres);
    send<u16>(vm.yres);
    send<i32>(encoding);

    switch (encoding) {
    case VNC_ENC_RAW:
        send_framebuffer_raw();
        break;
    case VNC_ENC_HEXTILE:
        send_framebuffer_hextile();
        break;
#ifdef HAVE_ZLIB
    case VNC_ENC_ZLIB:
        send_framebuffer_zlib();
        break;
    case VNC_ENC_ZRLE:
        send_framebuffer_zrle();
        break;
#endif
    case VNC_ENC_DESKTOP_SIZE:
        break;
    default:
        VCML_REPORT("unsupported VNC encoding: 0x%08x", encoding);
    }

    flush();
}

void vnc::handshake() {
    // unsent data, encodings and compression state of the previous client
    // must never carry over to the next one
    m_buffer.clear();
    m_encoding = VNC_ENC_RAW;

#ifdef HAVE_ZLIB
    delete m_zlib;
    delete m_zrle;
    m_zlib = nullptr;
    m_zrle = nullptr;
#endif

    // protocol handshake
    char proto[13]{};
    string rfb_3_8 = "RFB 003.008\n";
    m_socket.send(client(), rfb_3_8);
    m_socket.recv(client(), proto, 12);
    log_debug("client requests protocol version: %s", proto);
    if (proto != rfb_3_8) {
        auto err = mkstr("unsupported RFB protocol version: %s", proto);
        send<u8>(0);
        send<u32>(err.length());
        send(err);
        flush();
        VCML_REPORT("%s", err.c_str());
    }

    // security handshake
    send<u8>(1);
    send<u8>(1);
    flush();
    u8 security = recv<u8>();
    log_debug("client requests security mode %hhu", security);
    if (security != 1) {
        auto err = mkstr("unsupported RFB security: %hhu", security);
        send<u32>(1);
        send<u32>(err.length());
        send(err);
        flush();
        VCML_REPORT("%s", err.c_str());
    }

    log_debug("reporting connection success");
    send<u32>(0);
    flush();

    // client init
    u8 shared = recv<u8>();
    log_debug("received client init 0x%02hhx", shared);

    // server init
    log_debug("sending server init");
    const videomode& vm = mode();
    m_native = pixelformat_from_mode(vm);
    m_client = m_native;
    send<u16>(vm.xres);
    send<u16>(vm.yres);
    send(m_native);
    send_padding(3);
    send<u32>(strlen(name()));
    send<string>(name());
    flush();

    log_debug("connection complete");
}

void vnc::handle_set_encodings(const vector<i32>& encodings) {
    // raw must always be supported, even if the client does not mention it
    m_encoding = VNC_ENC_RAW;

    // encodings come in the form of preferred to least preferred
    for (auto it = encodings.rbegin(); it != encodings.rend(); it++) {
        switch (*it) {
        case VNC_ENC_RAW:
            log_debug("raw encoding is supported");
            m_encoding = VNC_ENC_RAW;
            break;
        case VNC_ENC_HEXTILE:
            log_debug("hextile encoding is supported");
            m_encoding = VNC_ENC_HEXTILE;
            break;
#ifdef HAVE_ZLIB
        case VNC_ENC_ZLIB:
            log_debug("zlib encoding is supported");
            m_encoding = VNC_ENC_ZLIB;
            break;
        case VNC_ENC_ZRLE:
            log_debug("zrle encoding is supported");
            m_encoding = VNC_ENC_ZRLE;
            break;
#endif
        case VNC_ENC_CURSOR:
            log_debug("cursor extension is supported");
            break;
        case VNC_ENC_DESKTOP_SIZE:
            log_debug("desktop_size extension is supported");
            m_can_resize = true;
            break;
        default:
            log_debug("ignoring unknown encoding 0x%08x", *it);
            break;
        }
    }
}

void vnc::handle_set_pixel_format(const vnc_pixelformat& fmt) {
    VCML_REPORT_ON(!fmt.truecolor, "palette formats not supported");

    // pixels get shifted by whatever the client asks for, so hang up on
    // formats that would move color information outside of the pixel
    if (fmt.bpp != 8 && fmt.bpp != 16 && fmt.bpp != 32)
        VCML_REPORT("unsupported pixel size: %u bits", fmt.bpp);

    if (!vnc_channel_fits(fmt.rmax, fmt.roff, fmt.bpp) ||
        !vnc_channel_fits(fmt.gmax, fmt.goff, fmt.bpp) ||
        !vnc_channel_fits(fmt.bmax, fmt.boff, fmt.bpp)) {
        VCML_REPORT("colors exceed pixel size of %u bits", fmt.bpp);
    }

    m_client = fmt;
    log_debug("client pixel format");
    log_debug("  bpp: %u", fmt.bpp);
    log_debug("  depth: %u", fmt.depth);
    log_debug("  endian: %u", fmt.endian);
    log_debug("  red: %u, %u", fmt.rmax, fmt.roff);
    log_debug("  green: %u, %u", fmt.gmax, fmt.goff);
    log_debug("  blue: %u, %u", fmt.bmax, fmt.boff);
}

void vnc::handle_framebuffer_request(u8 inc, u16 x, u16 y, u16 w, u16 h) {
    log_debug("handle_framebuffer_request inc:%hhu x:%hu y:%hu w:%hu h:%hu",
              inc, x, y, w, h);

    if (m_needs_resize && m_can_resize) {
        send_framebuffer(VNC_ENC_DESKTOP_SIZE);
        m_needs_resize = false;
    } else {
        send_framebuffer(m_encoding);
    }
}

void vnc::handle_key_event(u32 key, u8 down) {
    log_debug("handle_key_event key:0x%x down:%hhu", key, down);
    u32 sym = vnc_keysym_to_vcml_keysym(key);
    if (sym != KEYSYM_NONE)
        notify_key(sym, down);
}

void vnc::handle_ptr_event(u8 buttons, u16 x, u16 y) {
    log_debug("handle_ptr_event buttons:0x%02hhx x:%hu y:%hu", buttons, x, y);

    u8 change = buttons ^ m_buttons;
    if (change & VNC_BTN_LEFT)
        notify_btn(BUTTON_LEFT, buttons & VNC_BTN_LEFT);
    if (change & VNC_BTN_MIDDLE)
        notify_btn(BUTTON_MIDDLE, buttons & VNC_BTN_MIDDLE);
    if (change & VNC_BTN_RIGHT)
        notify_btn(BUTTON_RIGHT, buttons & VNC_BTN_RIGHT);
    if (change & VNC_BTN_WHEEL_UP)
        notify_btn(BUTTON_WHEEL_UP, buttons & VNC_BTN_WHEEL_UP);
    if (change & VNC_BTN_WHEEL_DOWN)
        notify_btn(BUTTON_WHEEL_DOWN, buttons & VNC_BTN_WHEEL_DOWN);
    if (change & VNC_BTN_WHEEL_LEFT)
        notify_btn(BUTTON_WHEEL_LEFT, buttons & VNC_BTN_WHEEL_LEFT);
    if (change & VNC_BTN_WHEEL_RIGHT)
        notify_btn(BUTTON_WHEEL_RIGHT, buttons & VNC_BTN_WHEEL_RIGHT);

    m_buttons = buttons;

    if (m_ptr_x != x || m_ptr_y != y) {
        notify_pos(x, y);
        m_ptr_x = x;
        m_ptr_y = y;
    }
}

void vnc::handle_cut_text(const string& text) {
    log_debug("handle_cut_text: %s", text.c_str());
}

void vnc::handle_command() {
    u8 request = m_socket.recv_char(client());
    lock_guard<mutex> lock(m_mutex);
    switch (request) {
    case VNC_SET_PIXEL_FORMAT: {
        recv_padding(3);
        auto fmt = recv<vnc_pixelformat>();
        recv_padding(3);
        handle_set_pixel_format(fmt);
        break;
    }

    case VNC_SET_ENCODINGS: {
        recv_padding(1);
        u16 num = recv<u16>();
        vector<i32> encodings;
        while (num--)
            encodings.push_back(recv<u32>());
        handle_set_encodings(encodings);
        break;
    }

    case VNC_FRAMEBUFFER_REQUEST: {
        u8 inc = recv<u8>();
        u16 x = recv<u16>();
        u16 y = recv<u16>();
        u16 w = recv<u16>();
        u16 h = recv<u16>();
        handle_framebuffer_request(inc, x, y, w, h);
        break;
    }

    case VNC_KEY_EVENT: {
        u8 down = recv<u8>();
        recv_padding(2);
        u32 key = recv<u32>();
        handle_key_event(key, down);
        break;
    }

    case VNC_POINTER_EVENT: {
        u8 buttons = recv<u8>();
        u16 x = recv<u16>();
        u16 y = recv<u16>();
        handle_ptr_event(buttons, x, y);
        break;
    }

    case VNC_CLIENT_CUT_TEXT: {
        recv_padding(3);
        u32 len = recv<u32>();
        string text(len, ' ');
        m_socket.recv(client(), text.data(), len);
        handle_cut_text(text);
        break;
    }

    default:
        log_warn("unsupported VNC client request: 0x%02hhx", request);
    }
}

void vnc::run() {
    mwr::set_thread_name(mkstr("vnc_%u", id()));

    if (m_port < 0)
        m_port = id();
    if (m_port > U16_MAX)
        VCML_ERROR("%s: invalid port specified: %u", name(), m_port);
    if (m_host.empty())
        m_host = "localhost";

    while (m_running && sim_running()) {
        try {
            log_debug("listening...");
            m_socket.listen(m_port, m_host);
            m_port = m_socket.port();
        } catch (std::exception& ex) {
            log.error(ex);
            return;
        }

        try {
            while (m_running && sim_running() && !m_socket.is_connected())
                m_socket.poll(100);

            if (m_running)
                handshake();

            while (m_running && sim_running() && m_socket.is_connected()) {
                if (m_socket.poll(100) >= 0)
                    handle_command();
            }

        } catch (std::exception& ex) {
            if (sim_running())
                log.debug(ex);

            m_socket.unlisten();
            m_socket.disconnect_all();
        }
    }

    m_socket.unlisten();
    m_socket.disconnect_all();
}

vnc::vnc(u32 no):
    backend("vnc", no),
    m_port(-1),
    m_host(),
    m_buttons(),
    m_ptr_x(),
    m_ptr_y(),
    m_encoding(VNC_ENC_RAW),
    m_native(),
    m_client(),
    m_can_resize(false),
    m_needs_resize(false),
    m_buffer(),
    m_socket(1),
#ifdef HAVE_ZLIB
    m_zlib(nullptr),
    m_zrle(nullptr),
#endif
    m_running(),
    m_mutex(),
    m_thread() {
    static bool debug_vnc = [] {
        auto env = mwr::getenv("VCML_DEBUG_VNC");
        return env && *env != "0";
    }();

    log.set_level(debug_vnc ? LOG_DEBUG : LOG_INFO);

    m_buffer.reserve(4096);
    m_socket.set_tcp_nodelay(true);
}

vnc::~vnc() {
#ifdef HAVE_ZLIB
    delete m_zlib;
    delete m_zrle;
#endif
}

void vnc::init(const videomode& mode, u8* fb) {
    backend::init(mode, fb);
    m_running = true;
    m_thread = thread(&vnc::run, this);
}

void vnc::reinit(const videomode& newmode, u8* newfb) {
    lock_guard lock(m_mutex);
    if (!m_can_resize) {
        shutdown();
        init(newmode, newfb);
        return;
    }

    m_needs_resize = true;

    backend::shutdown();
    backend::init(newmode, newfb);

    m_native = pixelformat_from_mode(newmode);
}

void vnc::shutdown() {
    m_running = false;

    if (m_thread.joinable())
        m_thread.join();

    m_can_resize = false;
    m_needs_resize = false;

    m_encoding = VNC_ENC_RAW;

    backend::shutdown();
}

void vnc::handle_option(const string& option) {
    if (starts_with(option, "port=")) {
        u32 port = from_string<u32>(option.substr(5));
        if (port >= U16_MAX)
            VCML_REPORT("%s: invalid port %u", name(), port);
        if (m_port > 0 && port > 0 && port != (u32)m_port)
            VCML_REPORT("%s: port redefined %u -> %u", name(), m_port, port);

        m_port = port;
        return;
    }

    if (starts_with(option, "host=")) {
        string host = option.substr(5);
        if (!m_host.empty() && host != m_host) {
            VCML_REPORT("%s: host redefined %s -> %s", name(), m_host.c_str(),
                        host.c_str());
        }

        m_host = host;
        return;
    }

    backend::handle_option(option);
}

void vnc::members_to_json(ostream& os) const {
    backend::members_to_json(os);
    os << ",\"host\":\"" << (m_host.empty() ? "localhost" : m_host) << "\"";
    os << ",\"port\":" << m_port;
}

backend* vnc::create(u32 nr) {
    return new vnc(nr);
}

} // namespace ui
} // namespace vcml
