/******************************************************************************
 *                                                                            *
 * Copyright (C) 2024 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/models/usb/hostdev.h"

#ifdef MWR_MSVC
#include <winsock2.h>
#else
#include <sys/time.h>
#endif

#include <libusb.h>

#if LIBUSB_API_VERSION < 0x0100010008
#define libusb_strerror(err) libusb_strerror((libusb_error)(err)) // NOLINT
#endif

namespace vcml {
namespace usb {

struct libusb {
    libusb_context* context;
    libusb(): context(nullptr) {
        if (libusb_init(&context) < 0)
            context = nullptr;
    }

    ~libusb() {
        if (context)
            libusb_exit(context);
    }

    static libusb& instance() {
        static libusb singleton;
        return singleton;
    }

    libusb_device* find_device(u32 bus, u32 addr) {
        if (!context)
            return nullptr;

        libusb_device* found = nullptr;
        libusb_device** list = nullptr;
        ssize_t n = libusb_get_device_list(context, &list);
        if (n < 0)
            return nullptr;

        for (ssize_t i = 0; i < n; i++) {
            if (libusb_get_bus_number(list[i]) == bus &&
                libusb_get_device_address(list[i]) == addr) {
                found = libusb_ref_device(list[i]);
                break;
            }
        }

        libusb_free_device_list(list, true);
        return found;
    }
};

constexpr usb_result usb_result_from_libusb(int r) {
    switch (r) {
    case LIBUSB_SUCCESS:
        return USB_RESULT_SUCCESS;
    case LIBUSB_ERROR_NO_DEVICE:
        return USB_RESULT_NODEV;
    case LIBUSB_ERROR_TIMEOUT:
        return USB_RESULT_STALL;
    case LIBUSB_ERROR_OVERFLOW:
        return USB_RESULT_BABBLE;
    case LIBUSB_ERROR_IO:
    default:
        return USB_RESULT_IOERROR;
    }
}

constexpr usb_result usb_result_from_libusb(libusb_transfer_status s) {
    switch (s) {
    case LIBUSB_TRANSFER_COMPLETED:
        return USB_RESULT_SUCCESS;
    case LIBUSB_TRANSFER_NO_DEVICE:
        return USB_RESULT_NODEV;
    case LIBUSB_TRANSFER_STALL:
        return USB_RESULT_STALL;
    case LIBUSB_TRANSFER_OVERFLOW:
        return USB_RESULT_BABBLE;
    case LIBUSB_TRANSFER_CANCELLED:
        return USB_RESULT_NACK;
    case LIBUSB_TRANSFER_TIMED_OUT:
    case LIBUSB_TRANSFER_ERROR:
    default:
        return USB_RESULT_IOERROR;
    }
}

constexpr unsigned int HOSTDEV_TIMEOUT_MS = 5000;

static string libusb_str_desc(libusb_device_handle* h, u16 idx) {
    unsigned char buffer[256]{};
    libusb_get_string_descriptor_ascii(h, idx, buffer, sizeof(buffer));
    return string((char*)buffer);
}

void hostdev::init_device() {
    int r = libusb_open(m_device, &m_handle);
    VCML_ERROR_ON(r, "Failed to open USB device: %s", libusb_strerror(r));

    libusb_device_descriptor desc;
    r = libusb_get_device_descriptor(m_device, &desc);
    VCML_ERROR_ON(r, "Failed to fetch USB descriptor: %s", libusb_strerror(r));

    m_desc.bcd_usb = desc.bcdUSB;
    m_desc.device_class = desc.bDeviceClass;
    m_desc.device_subclass = desc.bDeviceSubClass;
    m_desc.device_protocol = desc.bDeviceProtocol;
    m_desc.max_packet_size0 = desc.bMaxPacketSize0;
    m_desc.vendor_id = desc.idVendor;
    m_desc.product_id = desc.idProduct;
    m_desc.bcd_device = desc.bcdDevice;
    m_desc.manufacturer = libusb_str_desc(m_handle, desc.iManufacturer);
    m_desc.product = libusb_str_desc(m_handle, desc.iProduct);
    m_desc.serial_number = libusb_str_desc(m_handle, desc.iSerialNumber);

    for (size_t i = 0; i < MWR_ARRAY_SIZE(m_ifs); i++) {
        int r = libusb_kernel_driver_active(m_handle, i);
        if (r > 0) {
            log_debug("detaching kernel driver from interface %zu", i);
            r = libusb_detach_kernel_driver(m_handle, i);
            VCML_ERROR_ON(r < 0, "libusb_detach_kernel_driver: %s",
                          libusb_strerror(r));
            m_ifs[i].detached = true;
        }
    }

    log_debug("attached to device %04hx:%04hx (%s)", m_desc.vendor_id,
              m_desc.product_id, m_desc.product.c_str());
}

void hostdev::handle_events() {
    timeval tv{};
    libusb_context* ctx = libusb::instance().context;
    libusb_handle_events_timeout_completed(ctx, &tv, nullptr);
}

usb_result hostdev::submit_transfer(u32 ep, size_t len) {
    auto& tr = m_xfers[ep];

    u8 type = LIBUSB_TRANSFER_TYPE_BULK;
    size_t max_packet = 0;
    libusb_config_descriptor* cfg = nullptr;
    if (libusb_get_active_config_descriptor(m_device, &cfg) == 0) {
        for (u8 i = 0; i < cfg->bNumInterfaces; i++) {
            const auto& ifx = cfg->interface[i];
            for (int j = 0; j < ifx.num_altsetting; j++) {
                const auto& alt = ifx.altsetting[j];
                for (u8 k = 0; k < alt.bNumEndpoints; k++) {
                    const auto& epd = alt.endpoint[k];
                    if (epd.bEndpointAddress == usb_ep_in(ep)) {
                        type = epd.bmAttributes & LIBUSB_TRANSFER_TYPE_MASK;
                        max_packet = epd.wMaxPacketSize & 0x7ff;
                    }
                }
            }
        }

        libusb_free_config_descriptor(cfg);
    }

    if (type != LIBUSB_TRANSFER_TYPE_INTERRUPT)
        type = LIBUSB_TRANSFER_TYPE_BULK;

    if (!tr.xfer)
        tr.xfer = libusb_alloc_transfer(0);
    if (!tr.xfer)
        return USB_RESULT_IOERROR;

    tr.buffer.assign(max(len, max_packet), 0);
    tr.xfer->dev_handle = m_handle;
    tr.xfer->endpoint = usb_ep_in(ep);
    tr.xfer->type = type;
    tr.xfer->flags = 0;
    tr.xfer->timeout = 0;
    tr.xfer->buffer = tr.buffer.data();
    tr.xfer->length = (int)tr.buffer.size();
    tr.xfer->user_data = &tr;
    tr.xfer->callback = [](libusb_transfer* xfer) {
        auto* done = (hostdev_transfer*)xfer->user_data;
        done->state = hostdev_transfer::DONE;
    };

    int r = libusb_submit_transfer(tr.xfer);
    if (r < 0) {
        log_warn("failed to read from ep%u: %s", ep, libusb_strerror(r));
        return usb_result_from_libusb(r);
    }

    tr.state = hostdev_transfer::PENDING;
    return USB_RESULT_SUCCESS;
}

void hostdev::cancel_transfers() {
    libusb_context* ctx = libusb::instance().context;
    for (size_t ep = 0; ep < MWR_ARRAY_SIZE(m_xfers); ep++) {
        auto& tr = m_xfers[ep];
        if (tr.state == hostdev_transfer::PENDING) {
            log_debug("cancelling pending read from ep%zu", ep);
            libusb_cancel_transfer(tr.xfer);
            for (int i = 0; i < 50; i++) {
                if (tr.state != hostdev_transfer::PENDING)
                    break;
                timeval tv{ 0, 100000 };
                libusb_handle_events_timeout_completed(ctx, &tv, nullptr);
            }
        }

        if (tr.state == hostdev_transfer::PENDING) {
            log_warn("failed to cancel pending read from ep%zu", ep);
            auto* orphan = new hostdev_transfer();
            orphan->buffer.swap(tr.buffer);
            tr.xfer->user_data = orphan;
            tr.xfer = nullptr;
        }

        tr.state = hostdev_transfer::IDLE;
    }
}

usb_result hostdev::set_config(int config) {
    if (!m_handle)
        return USB_RESULT_NODEV;

    cancel_transfers();

    for (size_t i = 0; i < MWR_ARRAY_SIZE(m_ifs); i++) {
        if (m_ifs[i].claimed) {
            libusb_release_interface(m_handle, i);
            log_debug("released interface %zu", i);
        }

        m_ifs[i].claimed = false;
    }

    int r = libusb_set_configuration(m_handle, config);
    VCML_ERROR_ON(r < 0, "libusb_set_config: %s", libusb_strerror(r));

    for (size_t i = 0; i < MWR_ARRAY_SIZE(m_ifs); i++) {
        if (libusb_claim_interface(m_handle, i) == LIBUSB_SUCCESS) {
            log_debug("claimed interface %zu", i);
            m_ifs[i].claimed = true;
        }
    }

    return USB_RESULT_SUCCESS;
}

hostdev::hostdev(const sc_module_name& nm, u32 bus, u32 addr):
    device(nm, device_desc()),
    m_device(),
    m_handle(),
    m_ifs(),
    m_xfers(),
    hostbus("hostbus", bus),
    hostaddr("hostaddr", addr),
    usb_in("usb_in") {
    memset(m_ifs, 0, sizeof(m_ifs));
    if (hostbus > 0u && hostaddr > 0u) {
        if (!libusb::instance().context)
            log_error("failed to initialize libusb");
        m_device = libusb::instance().find_device(hostbus, hostaddr);
        if (!m_device) {
            log_error("no USB device on bus %u at address %u", hostbus.get(),
                      hostaddr.get());
        }
    }

    if (m_device)
        init_device();
}

hostdev::~hostdev() {
    if (m_handle)
        cancel_transfers();

    for (auto& tr : m_xfers) {
        if (tr.xfer)
            libusb_free_transfer(tr.xfer);
    }

    for (size_t i = 0; i < MWR_ARRAY_SIZE(m_ifs); i++) {
        if (m_ifs[i].claimed) {
            log_debug("releasing interface %zu", i);
            libusb_release_interface(m_handle, i);
        }

        if (m_ifs[i].detached) {
            log_debug("re-attaching kernel driver to interface %zu", i);
            libusb_attach_kernel_driver(m_handle, i);
        }
    }

    if (m_handle)
        libusb_close(m_handle);
    if (m_device)
        libusb_unref_device(m_device);
}

usb_result hostdev::get_data(u32 ep, u8* data, size_t len) {
    if (!m_handle)
        return USB_RESULT_NODEV;

    if (ep >= MWR_ARRAY_SIZE(m_xfers))
        return USB_RESULT_STALL;

    auto& tr = m_xfers[ep];
    if (tr.state == hostdev_transfer::IDLE) {
        usb_result res = submit_transfer(ep, len);
        if (failed(res))
            return res;
    }

    handle_events();

    if (tr.state != hostdev_transfer::DONE)
        return USB_RESULT_NACK;

    tr.state = hostdev_transfer::IDLE;

    usb_result res = usb_result_from_libusb(tr.xfer->status);
    if (failed(res))
        return res;

    size_t received = (size_t)tr.xfer->actual_length;
    if (received > len)
        return USB_RESULT_BABBLE;

    memcpy(data, tr.buffer.data(), received);
    memset(data + received, 0, len - received);
    return USB_RESULT_SUCCESS;
}

usb_result hostdev::set_data(u32 ep, const u8* data, size_t len) {
    if (!m_handle)
        return USB_RESULT_NODEV;

    u8* p = const_cast<u8*>(data);
    int r = libusb_bulk_transfer(m_handle, usb_ep_out(ep), p, len, NULL,
                                 HOSTDEV_TIMEOUT_MS);
    return usb_result_from_libusb(r);
}

usb_result hostdev::handle_control(u16 req, u16 val, u16 idx, u8* data,
                                   size_t length) {
    if (!m_handle)
        return USB_RESULT_NODEV;

    switch (req) {
    case USB_REQ_OUT | USB_REQ_DEVICE | USB_REQ_SET_ADDRESS:
        return device::handle_control(req, val, idx, data, length);
    case USB_REQ_OUT | USB_REQ_DEVICE | USB_REQ_SET_CONFIGURATION:
        return set_config(val & 0xff);
    }

    u16 t = req >> 8;
    u16 q = req & 0xff;
    int r = libusb_control_transfer(m_handle, t, q, val, idx, data, length,
                                    HOSTDEV_TIMEOUT_MS);
    if (r < 0)
        return usb_result_from_libusb(r);
    return USB_RESULT_SUCCESS;
}

void hostdev::usb_reset_device() {
    if (m_handle) {
        cancel_transfers();
        libusb_reset_device(m_handle);
    }

    device::usb_reset_device();
}

VCML_EXPORT_MODEL(vcml::usb::hostdev, name, args) {
    return new hostdev(name);
}

} // namespace usb
} // namespace vcml
