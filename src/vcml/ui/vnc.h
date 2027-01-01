/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef VCML_UI_VNC_H
#define VCML_UI_VNC_H

#include "vcml/core/types.h"
#include "vcml/core/systemc.h"

#include "vcml/logging/logger.h"

#include "vcml/ui/keymap.h"
#include "vcml/ui/video.h"
#include "vcml/ui/backend.h"

namespace vcml {
namespace ui {

enum vnc_requests : u8 {
    VNC_SET_PIXEL_FORMAT = 0,
    VNC_SET_ENCODINGS = 2,
    VNC_FRAMEBUFFER_REQUEST = 3,
    VNC_KEY_EVENT = 4,
    VNC_POINTER_EVENT = 5,
    VNC_CLIENT_CUT_TEXT = 6,
};

enum vnc_responses : u8 {
    VNC_FRAMEBUFFER_UPDATE = 0,
    VNC_SET_COLOR_MAP = 1,
    VNC_BELL = 2,
    VNC_SERVER_CUT_TEXT = 3,
};

enum vnc_buttons : u32 {
    VNC_BTN_LEFT = bit(0),
    VNC_BTN_MIDDLE = bit(1),
    VNC_BTN_RIGHT = bit(2),
    VNC_BTN_WHEEL_UP = bit(3),
    VNC_BTN_WHEEL_DOWN = bit(4),
    VNC_BTN_WHEEL_LEFT = bit(5),
    VNC_BTN_WHEEL_RIGHT = bit(6),
};

enum vnc_encodings : i32 {
    VNC_ENC_RAW = 0,
    VNC_ENC_COPYRECT = 1,
    VNC_ENC_RRE = 2,
    VNC_ENC_HEXTILE = 5,
    VNC_ENC_ZLIB = 6,
    VNC_ENC_TRLE = 15,
    VNC_ENC_ZRLE = 16,
    VNC_ENC_CURSOR = -239,
    VNC_ENC_DESKTOP_SIZE = -223,
};

struct vnc_pixelformat {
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
};

class vnc_deflater;

class vnc : public backend
{
private:
    int m_port;
    string m_host;
    u8 m_buttons;
    u16 m_ptr_x;
    u16 m_ptr_y;
    i32 m_encoding;
    vnc_pixelformat m_native;
    vnc_pixelformat m_client;

    bool m_can_resize;
    bool m_needs_resize;

    vector<u8> m_buffer;
    mwr::server_socket m_socket;

#ifdef HAVE_ZLIB
    vnc_deflater* m_zlib;
    vnc_deflater* m_zrle;
#endif

    atomic<bool> m_running;
    mutex m_mutex;
    thread m_thread;

    int client();
    void flush();

    template <typename T>
    T recv();
    void recv_padding(size_t n);

    template <typename T>
    void send(const T& data);

    void send(const u8* buf, size_t sz);
    void send_padding(size_t n);
    void send_pixel(u32 pixel);
    void send_pixels(u32 x, u32 y, u32 w, u32 h);

    void send_framebuffer_raw();
    void send_hextile(vector<u8>& d, u32 x, u32 y, u32 w, u32 h, u32 col);
    void send_framebuffer_hextile(u32 x, u32 y, u32 w, u32 h,
                                  optional<u32>& bg, optional<u32>& fg);
    void send_framebuffer_hextile();
#ifdef HAVE_ZLIB
    void send_framebuffer_zlib();
    void send_framebuffer_zrle();
#endif
    void send_framebuffer(i32 encoding);

    void handshake();
    void handle_set_encodings(const vector<i32>& encodings);
    void handle_set_pixel_format(const vnc_pixelformat& fmt);
    void handle_framebuffer_request(u8 inc, u16 x, u16 y, u16 w, u16 h);
    void handle_key_event(u32 key, u8 down);
    void handle_ptr_event(u8 buttons, u16 x, u16 y);
    void handle_cut_text(const string& text);
    void handle_command();
    void run();

protected:
    virtual void members_to_json(ostream& os) const override;

public:
    u16 port() const { return m_port; }

    vnc(u32 nr);
    virtual ~vnc();

    virtual void init(const videomode& mode, u8* fb) override;
    virtual void reinit(const videomode& newmode, u8* newfb) override;
    virtual void shutdown() override;

    virtual void handle_option(const string& option) override;

    static backend* create(u32 nr);
};

} // namespace ui
} // namespace vcml

#endif
