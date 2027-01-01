/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "testing.h"

#ifdef HAVE_ZLIB
#include <zlib.h>
#endif

static const char* const RFB_HOST = "127.0.0.1";

enum rfb_encodings : i32 {
    RFB_RAW = 0,
    RFB_HEXTILE = 5,
    RFB_ZLIB = 6,
    RFB_ZRLE = 16,
};

enum zrle_subencodings : u32 {
    ZRLE_RAW = 0,
    ZRLE_SOLID = 1,
    ZRLE_PACKED = 2,
    ZRLE_RLE = 128,
    ZRLE_PALETTE_RLE = 130,
};

struct rfb_format {
    u8 bpp;
    u8 depth;
    u8 endian;
    u8 truecolor;
    u16 rmax;
    u16 gmax;
    u16 bmax;
    u8 roff;
    u8 goff;
    u8 boff;

    u32 mask() const {
        return (u32)rmax << roff | (u32)gmax << goff | (u32)bmax << boff;
    }
};

class rfb_inflater
{
#ifdef HAVE_ZLIB
private:
    z_stream m_stream;

public:
    rfb_inflater(): m_stream() {
        if (inflateInit(&m_stream) != Z_OK)
            throw std::runtime_error("inflateInit failed");
    }

    ~rfb_inflater() { inflateEnd(&m_stream); }

    vector<u8> inflate(vector<u8>& input) {
        vector<u8> output;
        u8 buffer[4096];

        m_stream.next_in = input.data();
        m_stream.avail_in = (uInt)input.size();

        do {
            m_stream.next_out = buffer;
            m_stream.avail_out = sizeof(buffer);
            int err = ::inflate(&m_stream, Z_SYNC_FLUSH);
            if (err == Z_BUF_ERROR)
                break;
            if (err != Z_OK)
                throw std::runtime_error(mkstr("inflate failed: %d", err));
            size_t n = sizeof(buffer) - m_stream.avail_out;
            output.insert(output.end(), buffer, buffer + n);
        } while (m_stream.avail_in > 0 || m_stream.avail_out == 0);

        return output;
    }
#else
public:
    vector<u8> inflate(vector<u8>& input) {
        throw std::runtime_error("received compressed data without zlib");
    }
#endif
};

class rfb_client
{
private:
    mwr::socket m_socket;
    rfb_inflater m_zlib;
    rfb_inflater m_zrle;

    vector<u8> m_data;
    size_t m_pos;
    bool m_inflated;

    u8 next() {
        if (!m_inflated)
            return (u8)m_socket.recv_char();
        if (m_pos >= m_data.size())
            throw std::runtime_error("not enough compressed data");
        return m_data[m_pos++];
    }

    template <typename T>
    T recv() {
        T val = 0;
        for (size_t i = 0; i < sizeof(T); i++)
            val = (T)(val << 8 | (u8)m_socket.recv_char());
        return val;
    }

    template <typename T>
    void send(T val) {
        u8 bytes[sizeof(T)];
        for (size_t i = 0; i < sizeof(T); i++)
            bytes[i] = (u8)(val >> ((sizeof(T) - 1 - i) * 8));
        m_socket.send(bytes, sizeof(T));
    }

    void inflate(rfb_inflater& inflater) {
        vector<u8> compressed(recv<u32>());
        m_socket.recv(compressed.data(), compressed.size());
        m_data = inflater.inflate(compressed);
        m_pos = 0;
        m_inflated = true;
    }

    void finish() {
        if (m_inflated && m_pos != m_data.size())
            throw std::runtime_error("excess compressed data");
        m_inflated = false;
    }

    u32 next_pixel(u32 size, u32 shift = 0) {
        u32 pixel = 0;
        for (u32 i = 0; i < size; i++) {
            u32 byte = format.endian ? size - 1 - i : i;
            pixel |= (u32)next() << (byte * 8);
        }

        return pixel << shift;
    }

    u32 next_pixel() { return next_pixel(format.bpp / 8); }

    // same as real clients, this looks at the color masks and not the depth
    u32 next_cpixel() {
        if (format.bpp == 32) {
            if (!(format.mask() & 0xff000000))
                return next_pixel(3);
            if (!(format.mask() & 0x000000ff))
                return next_pixel(3, 8);
        }

        return next_pixel();
    }

    u32 next_runlen() {
        u32 len = 1;
        for (u8 byte = 255; byte == 255; len += byte)
            byte = next();
        return len;
    }

    void fill(u32 x, u32 y, u32 w, u32 h, u32 pixel) {
        if (x + w > width || y + h > height)
            throw std::runtime_error("rectangle outside of the framebuffer");
        for (u32 j = y; j < y + h; j++) {
            for (u32 i = x; i < x + w; i++)
                pixels[j * width + i] = pixel;
        }
    }

    void decode_raw() {
        for (u32& pixel : pixels)
            pixel = next_pixel();
    }

    void decode_hextile() {
        u32 bg = 0, fg = 0;
        for (u32 y = 0; y < height; y += 16) {
            for (u32 x = 0; x < width; x += 16) {
                u32 w = min(16u, width - x);
                u32 h = min(16u, height - y);
                u8 flags = next();

                if (flags & 1) {
                    for (u32 j = 0; j < h; j++) {
                        for (u32 i = 0; i < w; i++)
                            fill(x + i, y + j, 1, 1, next_pixel());
                    }
                    continue;
                }

                if (flags & 2)
                    bg = next_pixel();
                if (flags & 4)
                    fg = next_pixel();

                fill(x, y, w, h, bg);

                if (!(flags & 8))
                    continue;

                for (u32 n = next(); n > 0; n--) {
                    u32 color = (flags & 16) ? next_pixel() : fg;
                    u32 xy = next();
                    u32 wh = next();
                    u32 sx = xy >> 4, sw = (wh >> 4) + 1;
                    u32 sy = xy & 15, sh = (wh & 15) + 1;
                    if (sx + sw > w || sy + sh > h)
                        throw std::runtime_error("subrect outside of tile");
                    fill(x + sx, y + sy, sw, sh, color);
                }
            }
        }
    }

    void decode_zrle_tile(u32 x, u32 y, u32 w, u32 h) {
        u32 palette[127];
        u32 sub = next();

        if (sub == ZRLE_RAW) {
            subencodings.insert(ZRLE_RAW);
            for (u32 j = 0; j < h; j++) {
                for (u32 i = 0; i < w; i++)
                    fill(x + i, y + j, 1, 1, next_cpixel());
            }
            return;
        }

        if (sub == ZRLE_SOLID) {
            subencodings.insert(ZRLE_SOLID);
            fill(x, y, w, h, next_cpixel());
            return;
        }

        if (sub <= 16) {
            subencodings.insert(ZRLE_PACKED);
            for (u32 i = 0; i < sub; i++)
                palette[i] = next_cpixel();

            u32 bits = sub > 4 ? 4 : sub > 2 ? 2 : 1;
            for (u32 j = 0; j < h; j++) {
                u32 data = 0, nbits = 0;
                for (u32 i = 0; i < w; i++) {
                    if (nbits == 0) {
                        data = next();
                        nbits = 8;
                    }

                    nbits -= bits;
                    u32 idx = (data >> nbits) & ((1u << bits) - 1);
                    if (idx >= sub)
                        throw std::runtime_error("bad packed palette index");
                    fill(x + i, y + j, 1, 1, palette[idx]);
                }
            }

            return;
        }

        if (sub < ZRLE_RLE || sub == 129)
            throw std::runtime_error(mkstr("bad zrle subencoding %u", sub));

        subencodings.insert(sub == ZRLE_RLE ? ZRLE_RLE : ZRLE_PALETTE_RLE);
        for (u32 i = 0; i < sub - ZRLE_RLE; i++)
            palette[i] = next_cpixel();

        for (u32 pos = 0, len = 0; pos < w * h; pos += len) {
            u32 pixel = 0;
            if (sub == ZRLE_RLE) {
                pixel = next_cpixel();
                len = next_runlen();
            } else {
                u8 idx = next();
                if ((idx & 127u) >= sub - ZRLE_RLE)
                    throw std::runtime_error("bad rle palette index");
                pixel = palette[idx & 127];
                len = (idx & 128) ? next_runlen() : 1;
            }

            if (pos + len > w * h)
                throw std::runtime_error("run exceeds tile");
            for (u32 i = pos; i < pos + len; i++)
                fill(x + i % w, y + i / w, 1, 1, pixel);
        }
    }

    void decode_zrle() {
        for (u32 y = 0; y < height; y += 64) {
            for (u32 x = 0; x < width; x += 64) {
                u32 w = min(64u, width - x);
                u32 h = min(64u, height - y);
                decode_zrle_tile(x, y, w, h);
            }
        }
    }

    void handshake() {
        char version[13] = {};
        m_socket.recv(version, 12);
        if (strcmp(version, "RFB 003.008\n"))
            throw std::runtime_error("unexpected protocol version");
        m_socket.send(version, 12);

        if (recv<u8>() != 1 || recv<u8>() != 1)
            throw std::runtime_error("unexpected security types");
        send<u8>(1);
        if (recv<u32>() != 0)
            throw std::runtime_error("security handshake failed");

        send<u8>(1);
        width = recv<u16>();
        height = recv<u16>();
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
        recv<u8>();
        recv<u16>();

        name.resize(recv<u32>());
        m_socket.recv(name.data(), name.size());
    }

public:
    u16 width;
    u16 height;
    rfb_format format;
    string name;

    vector<u32> pixels;
    std::set<u32> subencodings;

    rfb_client(u16 port):
        m_socket(),
        m_zlib(),
        m_zrle(),
        m_data(),
        m_pos(),
        m_inflated(),
        width(),
        height(),
        format(),
        name(),
        pixels(),
        subencodings() {
        // the server needs a moment before it accepts (new) connections, so
        // retry on socket errors, but never if the server sends wrong data
        for (int attempt = 0;; attempt++) {
            try {
                m_socket.connect(RFB_HOST, port);
                handshake();
                return;
            } catch (mwr::report&) {
                if (attempt >= 500)
                    throw;
                m_socket.disconnect();
                mwr::usleep(10000);
            }
        }
    }

    void set_format(const rfb_format& fmt) {
        send<u8>(0);
        send<u8>(0);
        send<u16>(0);
        send<u8>(fmt.bpp);
        send<u8>(fmt.depth);
        send<u8>(fmt.endian);
        send<u8>(fmt.truecolor);
        send<u16>(fmt.rmax);
        send<u16>(fmt.gmax);
        send<u16>(fmt.bmax);
        send<u8>(fmt.roff);
        send<u8>(fmt.goff);
        send<u8>(fmt.boff);
        send<u8>(0);
        send<u16>(0);
        format = fmt;
    }

    void set_encodings(const vector<i32>& encodings) {
        send<u8>(2);
        send<u8>(0);
        send<u16>((u16)encodings.size());
        for (i32 encoding : encodings)
            send<u32>(encoding);
    }

    void request() {
        send<u8>(3);
        send<u8>(0);
        send<u16>(0);
        send<u16>(0);
        send<u16>(width);
        send<u16>(height);
    }

    // checks if the server closes the connection instead of sending a frame
    bool rejected() {
        try {
            request();
            recv<u8>();
            return false;
        } catch (mwr::report&) {
            return true;
        }
    }

    i32 update() {
        request();

        if (recv<u8>() != 0)
            throw std::runtime_error("unexpected server message");
        recv<u8>();
        if (recv<u16>() != 1)
            throw std::runtime_error("unexpected number of rectangles");
        if (recv<u16>() != 0 || recv<u16>() != 0)
            throw std::runtime_error("unexpected rectangle position");
        if (recv<u16>() != width || recv<u16>() != height)
            throw std::runtime_error("unexpected rectangle size");

        i32 encoding = (i32)recv<u32>();
        pixels.assign((size_t)width * height, 0xdeadbeef);

        switch (encoding) {
        case RFB_RAW:
            decode_raw();
            break;
        case RFB_HEXTILE:
            decode_hextile();
            break;
        case RFB_ZLIB:
            inflate(m_zlib);
            decode_raw();
            break;
        case RFB_ZRLE:
            inflate(m_zrle);
            decode_zrle();
            break;
        default:
            throw std::runtime_error(mkstr("bad encoding %d", encoding));
        }

        finish();
        return encoding;
    }
};

class vnc : public Test
{
public:
    enum : u32 {
        XRES = 200, // deliberately not a multiple of the tile sizes
        YRES = 150,
    };

    u16 port;
    ui::videomode mode;
    vector<u32> framebuffer;
    ui::backend* backend;

    vnc():
        port(),
        mode(ui::videomode::a8r8g8b8(XRES, YRES)),
        framebuffer(XRES * YRES),
        backend() {}

    static u32 random() {
        static u32 state = 0x12345678;
        state = state * 1664525 + 1013904223;
        return state >> 8;
    }

    // fills the framebuffer so that all zrle subencodings get used, assuming
    // that the format of the client leaves the colors below distinguishable
    void draw() {
        static const u32 colors[] = {
            0x000000, 0xffffff, 0xff0000, 0x00ff00, 0x0000ff, 0xffff00,
            0xff00ff, 0x00ffff, 0x800000, 0x008000, 0x000080, 0x808000,
            0x800080, 0x008080, 0x808080, 0xc0c0c0, 0xff8000, 0x80ff00,
            0x0080ff, 0xff0080, 0x8000ff, 0x00ff80, 0x804000, 0x408000,
        };

        for (u32 y = 0; y < YRES; y++) {
            for (u32 x = 0; x < XRES; x++) {
                u32 color = 0, alpha = 0xff;
                u32 tx = x % 64, ty = y % 64, n = tx + ty * 64;
                switch (x / 64 + y / 64 * 4) {
                case 0: // single color, but with changing alpha values
                    color = colors[2];
                    alpha = x ^ y;
                    break;
                case 1: // two alternating colors
                    color = colors[((x + y) % 2) % 24];
                    break;
                case 2: // four alternating colors
                    color = colors[((x + 2 * y) % 4) % 24];
                    break;
                case 3: // 16 alternating colors
                    color = colors[((x + 5 * y) % 16) % 24];
                    break;
                case 4: // long runs, every color is only used once
                    color = colors[(n / 320) % 24];
                    break;
                case 5: // short runs of 20 colors that get used repeatedly
                    color = colors[(tx / 4 + ty) % 20];
                    break;
                case 6: // noise
                    color = random();
                    alpha = random();
                    break;
                case 8: // long runs of three colors that get used repeatedly
                    color = colors[(n / 300) % 3];
                    break;
                case 9: // gradient
                    color = x << 16 | y << 8 | (x + y);
                    break;
                default: // changing runs of a few colors
                    color = colors[(x * y / 97) % 24];
                    break;
                }

                framebuffer[y * XRES + x] = alpha << 24 | (color & 0xffffff);
            }
        }
    }

    static u32 scale(u32 val, u32 from, u32 to) {
        return from > to ? val >> (from - to) : val << (to - from);
    }

    u32 expected(u32 x, u32 y, const rfb_format& fmt) const {
        u32 pixel = framebuffer[y * XRES + x];
        u32 r = scale((pixel >> 16) & 0xff, 8, (u32)mwr::popcnt(fmt.rmax));
        u32 g = scale((pixel >> 8) & 0xff, 8, (u32)mwr::popcnt(fmt.gmax));
        u32 b = scale((pixel >> 0) & 0xff, 8, (u32)mwr::popcnt(fmt.bmax));
        return r << fmt.roff | g << fmt.goff | b << fmt.boff;
    }

    void expect_frame(const rfb_client& client) const {
        ASSERT_EQ(client.width, XRES);
        ASSERT_EQ(client.height, YRES);
        ASSERT_EQ(client.pixels.size(), framebuffer.size());

        size_t errors = 0;
        for (u32 y = 0; y < YRES; y++) {
            for (u32 x = 0; x < XRES; x++) {
                u32 mask = client.format.mask();
                u32 pixel = client.pixels[y * XRES + x] & mask;
                u32 wanted = expected(x, y, client.format);
                if (pixel != wanted && errors++ == 0) {
                    ADD_FAILURE() << mkstr("pixel %u,%u is 0x%x, wanted 0x%x",
                                           x, y, pixel, wanted);
                }
            }
        }

        EXPECT_EQ(errors, 0) << "mismatching pixels";
    }

    void expect_update(rfb_client& client, i32 encoding) {
        ASSERT_EQ(client.update(), encoding);
        expect_frame(client);
    }

    virtual void SetUp() override {
        // "localhost" may resolve to both ipv4 and ipv6, which would allow
        // the client to end up at a foreign service that uses the same port
        // on the other address family while the server is not yet listening
        mwr::server_socket probe(1);
        probe.listen(0, RFB_HOST);
        port = probe.port();
        probe.unlisten();

        backend = ui::backend::create(
            mkstr("vnc:%hu,host=%s", port, RFB_HOST));
        if (strcmp(backend->type(), "vnc")) {
            ui::backend::destroy(backend);
            backend = nullptr;
            GTEST_SKIP() << "vnc backend not available";
        }

        // the server reads the framebuffer from its own thread whenever a
        // client asks for an update, so it must not be changed afterwards
        draw();
        backend->setup(mode, (u8*)framebuffer.data());
    }

    virtual void TearDown() override {
        if (backend)
            ui::backend::destroy(backend);
    }
};

static const rfb_format RFB_FORMATS[] = {
    { 32, 24, 0, 1, 255, 255, 255, 16, 8, 0 },     // xrgb8888 little endian
    { 32, 24, 1, 1, 255, 255, 255, 16, 8, 0 },     // xrgb8888 big endian
    { 32, 24, 0, 1, 255, 255, 255, 0, 8, 16 },     // xbgr8888 little endian
    { 32, 24, 0, 1, 255, 255, 255, 24, 16, 8 },    // rgbx8888 little endian
    { 32, 24, 1, 1, 255, 255, 255, 24, 16, 8 },    // rgbx8888 big endian
    { 32, 32, 0, 1, 255, 255, 255, 16, 8, 0 },     // argb8888 little endian
    { 32, 30, 0, 1, 1023, 1023, 1023, 20, 10, 0 }, // xrgb2101010
    { 16, 16, 0, 1, 31, 63, 31, 11, 5, 0 },        // rgb565 little endian
    { 16, 16, 1, 1, 31, 63, 31, 11, 5, 0 },        // rgb565 big endian
    { 16, 15, 0, 1, 31, 31, 31, 10, 5, 0 },        // xrgb1555 little endian
    { 8, 8, 0, 1, 7, 7, 3, 5, 2, 0 },              // rgb332
};

TEST_F(vnc, handshake) {
    rfb_client client(port);
    EXPECT_EQ(client.name, backend->name());
    EXPECT_EQ(client.width, XRES);
    EXPECT_EQ(client.height, YRES);
    EXPECT_EQ(client.format.bpp, 32);
    EXPECT_EQ(client.format.depth, 24);
    EXPECT_EQ(client.format.endian, 0);
    EXPECT_EQ(client.format.truecolor, 1);
    EXPECT_EQ(client.format.mask(), 0xffffff);
}

TEST_F(vnc, raw) {
    rfb_client client(port);
    expect_update(client, RFB_RAW);

    client.set_encodings({ RFB_RAW });
    expect_update(client, RFB_RAW);

    for (const rfb_format& format : RFB_FORMATS) {
        client.set_format(format);
        expect_update(client, RFB_RAW);
    }
}

TEST_F(vnc, hextile) {
    rfb_client client(port);
    client.set_encodings({ RFB_HEXTILE, RFB_RAW });
    expect_update(client, RFB_HEXTILE);
    expect_update(client, RFB_HEXTILE);

    for (const rfb_format& format : RFB_FORMATS) {
        client.set_format(format);
        expect_update(client, RFB_HEXTILE);
    }
}

TEST_F(vnc, unsupported_encodings) {
    rfb_client client(port);
    client.set_encodings({ 7, 1, 2, -239, RFB_HEXTILE });
    expect_update(client, RFB_HEXTILE);

    // raw is the fallback, even if the client does not ask for it
    client.set_encodings({ 7, 1, 2, -239 });
    expect_update(client, RFB_RAW);
}

TEST_F(vnc, invalid_formats) {
    static const rfb_format formats[] = {
        { 32, 24, 0, 0, 255, 255, 255, 16, 8, 0 },    // no truecolor
        { 0, 24, 0, 1, 255, 255, 255, 16, 8, 0 },     // empty pixels
        { 24, 24, 0, 1, 255, 255, 255, 16, 8, 0 },    // unsupported size
        { 248, 24, 0, 1, 255, 255, 255, 16, 8, 0 },   // oversized pixels
        { 32, 24, 0, 1, 255, 255, 255, 200, 8, 0 },   // red outside of pixel
        { 32, 24, 0, 1, 255, 255, 255, 16, 32, 0 },   // green outside of pixel
        { 32, 24, 0, 1, 255, 255, 65535, 16, 8, 24 }, // blue exceeds pixel
        { 16, 16, 0, 1, 255, 255, 255, 16, 8, 0 },    // red exceeds pixel
        { 8, 8, 0, 1, 7, 7, 7, 6, 3, 0 },             // red exceeds pixel
    };

    // clients must not be able to make the server shift pixels by more bits
    // than they have, so it is supposed to hang up on anyone who tries
    for (const rfb_format& format : formats) {
        rfb_client client(port);
        client.set_format(format);
        EXPECT_TRUE(client.rejected())
            << mkstr("format bpp:%u red:%u,%u green:%u,%u blue:%u,%u",
                     format.bpp, format.rmax, format.roff, format.gmax,
                     format.goff, format.bmax, format.boff);
    }

    rfb_client client(port);
    expect_update(client, RFB_RAW);
}

TEST_F(vnc, disconnect_during_update) {
    // clients that leave in the middle of an update must not leave anything
    // behind that would end up in the connection of the next client
    for (i32 encoding : { RFB_RAW, RFB_HEXTILE, RFB_ZLIB, RFB_ZRLE }) {
        for (u32 i = 0; i < 4; i++) {
            rfb_client client(port);
            client.set_encodings({ encoding });
            for (u32 j = 0; j < i; j++)
                client.request();
        }
    }

    rfb_client client(port);
    client.set_encodings({ RFB_HEXTILE });
    expect_update(client, RFB_HEXTILE);
}

#ifdef HAVE_ZLIB

TEST_F(vnc, zlib) {
    rfb_client client(port);
    client.set_encodings({ RFB_ZLIB, RFB_HEXTILE, RFB_RAW });

    // all updates of a connection share one compression stream
    for (u32 i = 0; i < 4; i++)
        expect_update(client, RFB_ZLIB);

    for (const rfb_format& format : RFB_FORMATS) {
        client.set_format(format);
        expect_update(client, RFB_ZLIB);
    }
}

TEST_F(vnc, zrle) {
    rfb_client client(port);
    client.set_encodings({ RFB_ZRLE, RFB_ZLIB, RFB_HEXTILE, RFB_RAW });

    // all updates of a connection share one compression stream
    for (u32 i = 0; i < 4; i++)
        expect_update(client, RFB_ZRLE);

    EXPECT_THAT(client.subencodings,
                ElementsAre(ZRLE_RAW, ZRLE_SOLID, ZRLE_PACKED, ZRLE_RLE,
                            ZRLE_PALETTE_RLE));

    for (const rfb_format& format : RFB_FORMATS) {
        client.set_format(format);
        expect_update(client, RFB_ZRLE);
    }
}

TEST_F(vnc, zrle_resolutions) {
    // tiles at the right and bottom edges may have any size
    for (u32 size : { 1u, 7u, 63u, 64u, 65u, 129u }) {
        mode = ui::videomode::a8r8g8b8(size, YRES - size);
        backend->setup(mode, (u8*)framebuffer.data());

        rfb_client client(port);
        client.set_encodings({ RFB_ZRLE });
        ASSERT_EQ(client.update(), RFB_ZRLE);
        ASSERT_EQ(client.width, size);
        ASSERT_EQ(client.height, YRES - size);

        for (u32 y = 0; y < client.height; y++) {
            for (u32 x = 0; x < client.width; x++) {
                ASSERT_EQ(client.pixels[y * size + x],
                          framebuffer[y * size + x] & 0xffffff)
                    << "resolution " << size << "x" << YRES - size
                    << ", pixel " << x << "," << y;
            }
        }
    }
}

TEST_F(vnc, switch_encodings) {
    rfb_client client(port);

    const i32 encodings[] = {
        RFB_ZRLE, RFB_ZLIB, RFB_RAW,  RFB_ZLIB, RFB_HEXTILE,
        RFB_ZRLE, RFB_ZRLE, RFB_ZLIB, RFB_ZLIB, RFB_RAW,
    };

    for (i32 encoding : encodings) {
        client.set_encodings({ encoding });
        expect_update(client, encoding);
    }
}

TEST_F(vnc, reconnect) {
    // a new client must not see the compression state of the previous one
    for (u32 i = 0; i < 3; i++) {
        rfb_client client(port);
        client.set_encodings({ RFB_ZRLE });
        expect_update(client, RFB_ZRLE);
        client.set_encodings({ RFB_ZLIB });
        expect_update(client, RFB_ZLIB);
    }

    // encodings must not carry over to the next client either
    rfb_client client(port);
    expect_update(client, RFB_RAW);
}

#else

TEST_F(vnc, no_compression) {
    rfb_client client(port);
    client.set_encodings({ RFB_ZRLE, RFB_ZLIB, RFB_HEXTILE, RFB_RAW });
    expect_update(client, RFB_HEXTILE);

    client.set_encodings({ RFB_ZRLE, RFB_ZLIB });
    expect_update(client, RFB_RAW);
}

#endif
