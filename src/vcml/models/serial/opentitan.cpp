/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/models/serial/opentitan.h"

namespace vcml {
namespace serial {

enum opentitan_intr_bits : u32 {
    INTR_TX_WATERMARK = bit(0),
    INTR_RX_WATERMARK = bit(1),
    INTR_TX_DONE = bit(2),
    INTR_RX_OVERFLOW = bit(3),
    INTR_RX_FRAME_ERR = bit(4),
    INTR_RX_BREAK_ERR = bit(5),
    INTR_RX_TIMEOUT = bit(6),
    INTR_RX_PARITY_ERR = bit(7),
    INTR_TX_EMPTY = bit(8),
    INTR_RW1C = bitmask(6, 2),
    INTR_MASK = bitmask(9),
};

enum opentitan_alert_test_bits : u32 {
    ALERT_TEST_FATAL_FAULT = bit(0),
    ALERT_TEST_REGWEN = bit(31)
};

using CTRL_RXBLVL = field<8, 2, u32>;
using CTRL_NCO = field<16, 16, u32>;

enum opentitan_ctrl_bits : u32 {
    CTRL_TX = bit(0),
    CTRL_RX = bit(1),
    CTRL_NF = bit(2),
    CTRL_SLPBK = bit(4),
    CTRL_LLPBK = bit(5),
    CTRL_PARITY_EN = bit(6),
    CTRL_PARITY_ODD = bit(7),
    CTRL_MASK = bitmask(3) | bitmask(6, 4) | CTRL_NCO::MASK,
};

enum opentitan_status_bits : u32 {
    STATUS_TXFULL = bit(0),
    STATUS_RXFULL = bit(1),
    STATUS_TXEMPTY = bit(2),
    STATUS_TXIDLE = bit(3),
    STATUS_RXIDLE = bit(4),
    STATUS_RXEMPTY = bit(5)
};

enum opentitan_fifo_ctrl_bits : u32 {
    FIFO_CTRL_RXRST = bit(0),
    FIFO_CTRL_TXRST = bit(1)
};

using FIFO_CTRL_RXILVL = field<2, 3, u32>;
using FIFO_CTRL_TXILVL = field<5, 3, u32>;

using FIFO_STATUS_TXLVL = field<0, 8, u32>;
using FIFO_STATUS_RXLVL = field<16, 8, u32>;

enum opentitan_ovrd_bits : u32 {
    OVRD_TXEN = bit(0),
    OVRD_TXVAL = bit(1),
};

enum opentitan_timeout_ctrl_bits : u32 { TIMEOUT_CTRL_EN = bit(31) };

using TIMEOUT_CTRL_VAL = field<0, 24, u32>;

bool opentitan::is_rx_enabled() const {
    return ctrl & CTRL_RX;
}

bool opentitan::is_tx_enabled() const {
    return (ctrl & CTRL_TX) && (ctrl.get_field<CTRL_NCO>() != 0);
}

bool opentitan::is_rx_empty() const {
    return m_rx_fifo.size() == 0;
}

bool opentitan::is_tx_full() const {
    return m_tx_fifo.size() >= TX_FIFO_SIZE;
}

size_t opentitan::rx_watermark() const {
    u32 val = fifo_ctrl.get_field<FIFO_CTRL_RXILVL>();
    switch (val) {
    case 0x0:
        return 1;
    case 0x1:
        return 2;
    case 0x2:
        return 4;
    case 0x3:
        return 8;
    case 0x4:
        return 16;
    case 0x5:
        return 32;
    case 0x6:
        return 62;
    default:
        log_warn("reserved rx watermark: 0x%x", val);
        return 62;
    }
}

size_t opentitan::tx_watermark() const {
    u32 val = fifo_ctrl.get_field<FIFO_CTRL_TXILVL>();
    switch (val) {
    case 0x0:
        return 1;
    case 0x1:
        return 2;
    case 0x2:
        return 4;
    case 0x3:
        return 8;
    case 0x4:
        return 16;
    default:
        log_warn("reserved tx watermark: 0x%x", val);
        return 16;
    }
}

void opentitan::update_serial() {
    u32 nco = ctrl.get_field<CTRL_NCO>();
    serial_tx.set_baud((u64)nco * clock_hz() >> 20);

    serial_parity parity = SERIAL_PARITY_NONE;
    if (ctrl & CTRL_PARITY_EN) {
        bool odd = ctrl & CTRL_PARITY_ODD;
        parity = odd ? SERIAL_PARITY_ODD : SERIAL_PARITY_EVEN;
    }

    serial_tx.set_parity(parity);
}

void opentitan::update_irq() {
    u32 irqs = intr_enable & intr_state;
    tx_watermark_irq = irqs & INTR_TX_WATERMARK;
    rx_watermark_irq = irqs & INTR_RX_WATERMARK;
    tx_done_irq = irqs & INTR_TX_DONE;
    rx_overflow_irq = irqs & INTR_RX_OVERFLOW;
    rx_frame_err_irq = irqs & INTR_RX_FRAME_ERR;
    rx_break_err_irq = irqs & INTR_RX_BREAK_ERR;
    rx_timeout_irq = irqs & INTR_RX_TIMEOUT;
    rx_parity_irq = irqs & INTR_RX_PARITY_ERR;
    tx_empty_irq = irqs & INTR_TX_EMPTY;
}

void opentitan::update_rx(bool rx_overflow) {
    bool rx_fifo_empty = m_rx_fifo.size() == 0;
    status.set_bit<STATUS_RXEMPTY>(rx_fifo_empty);

    bool rx_fifo_full = m_rx_fifo.size() == RX_FIFO_SIZE;
    status.set_bit<STATUS_RXFULL>(rx_fifo_full);

    bool rx_watermark_reached = m_rx_fifo.size() >= rx_watermark();
    intr_state.set_bit<INTR_RX_WATERMARK>(rx_watermark_reached);

    if (rx_overflow)
        intr_state.set_bit<INTR_RX_OVERFLOW>(true);

    update_irq();
}

void opentitan::update_tx(bool tx_done) {
    bool tx_fifo_empty = m_tx_fifo.size() == 0;
    status.set_bit<STATUS_TXEMPTY>(tx_fifo_empty);
    status.set_bit<STATUS_TXIDLE>(tx_fifo_empty && !m_tx_busy);
    intr_state.set_bit<INTR_TX_EMPTY>(tx_fifo_empty);

    bool tx_fifo_full = m_tx_fifo.size() == TX_FIFO_SIZE;
    status.set_bit<STATUS_TXFULL>(tx_fifo_full);

    bool tx_watermark_reached = m_tx_fifo.size() < tx_watermark();
    intr_state.set_bit<INTR_TX_WATERMARK>(tx_watermark_reached);

    if (tx_done)
        intr_state.set_bit<INTR_TX_DONE>(true);

    update_irq();
}

void opentitan::tx_thread() {
    while (true) {
        wait(m_txev);
        while (!m_tx_fifo.empty() && is_tx_enabled()) {
            if (ctrl & CTRL_SLPBK)
                rx_push(m_tx_fifo.front());
            else if (!(ctrl & CTRL_LLPBK))
                serial_tx.send(m_tx_fifo.front());
            m_tx_fifo.pop();

            m_tx_busy = true;
            update_tx();

            if (!untimed) {
                m_txdone.cancel();
                m_txdone.notify(serial_tx.cycle());
                wait(m_txdone);

                if (!m_tx_busy)
                    continue;
            }

            m_tx_busy = false;
            update_tx(m_tx_fifo.empty());
        }
    }
}

void opentitan::write_intr_state(u32 val) {
    intr_state &= ~(val & INTR_RW1C);
    update_irq();
}

void opentitan::write_intr_enable(u32 val) {
    intr_enable = val & INTR_MASK;
    update_irq();
}

void opentitan::write_intr_test(u32 val) {
    intr_test = val & INTR_MASK;
    intr_state |= intr_test;
    update_irq();
}

void opentitan::write_alert_test(u32 val) {
    if ((alert_test & ALERT_TEST_REGWEN) && (val & ALERT_TEST_FATAL_FAULT))
        fatal_fault_alert.pulse();

    alert_test = alert_test & val & ALERT_TEST_REGWEN;
}

void opentitan::write_ctrl(u32 val) {
    ctrl = val & CTRL_MASK;

    update_serial();

    if (is_tx_enabled())
        m_txev.notify(SC_ZERO_TIME);
}

void opentitan::write_wdata(u32 val) {
    if (!is_tx_full())
        m_tx_fifo.push(val & 0xff);

    update_tx();
    if (is_tx_enabled())
        m_txev.notify(SC_ZERO_TIME);
}

void opentitan::write_fifo_ctrl(u32 val) {
    fifo_ctrl = val & (FIFO_CTRL_RXILVL::MASK | FIFO_CTRL_TXILVL::MASK);

    if (val & FIFO_CTRL_RXRST)
        m_rx_fifo = {};

    if (val & FIFO_CTRL_TXRST)
        m_tx_fifo = {};

    update_tx();
    update_rx();
}

void opentitan::write_ovrd(u32 val) {
    ovrd = val & (OVRD_TXEN | OVRD_TXVAL);
    if (OVRD_TXEN & val)
        log_warn("tx override not supported");
}

void opentitan::write_timeout_ctrl(u32 val) {
    if (val & TIMEOUT_CTRL_EN)
        log_warn("timeout feature not available");
    timeout_ctrl = val & (TIMEOUT_CTRL_VAL::MASK | TIMEOUT_CTRL_EN);
}

u32 opentitan::read_rdata() {
    if (is_rx_empty())
        return 0;

    u32 val = m_rx_fifo.front();
    m_rx_fifo.pop();
    update_rx();
    return val;
}

u32 opentitan::read_fifo_status() {
    fifo_status.set_field<FIFO_STATUS_TXLVL>(m_tx_fifo.size());
    fifo_status.set_field<FIFO_STATUS_RXLVL>(m_rx_fifo.size());
    return fifo_status;
}

void opentitan::handle_clock_update(hz_t oldclk, hz_t newclk) {
    peripheral::handle_clock_update(oldclk, newclk);
    update_serial();
}

void opentitan::rx_push(u8 data) {
    if (is_rx_enabled()) {
        bool overflow = m_rx_fifo.size() >= RX_FIFO_SIZE;

        if (!overflow)
            m_rx_fifo.push(data);
        else
            log_debug("FIFO buffer overflow, data dropped");

        update_rx(overflow);
    }
}

void opentitan::serial_receive(u8 data) {
    if (ctrl & CTRL_LLPBK)
        serial_tx.send(data);
    else if (!(ctrl & CTRL_SLPBK))
        rx_push(data);
}

opentitan::opentitan(const sc_module_name& nm):
    peripheral(nm),
    serial_host(),
    m_rx_fifo(),
    m_tx_fifo(),
    m_tx_busy(false),
    m_txev("txev"),
    m_txdone("txdone"),
    untimed("untimed", false),
    intr_state("intr_state", 0x00, 0x101u),
    intr_enable("intr_enable", 0x04, 0),
    intr_test("intr_test", 0x08, 0),
    alert_test("alert_test", 0x0c, 0x80000000u),
    ctrl("ctrl", 0x10, 0),
    status("status", 0x14, 0x3cu),
    rdata("rdata", 0x18, 0),
    wdata("wdata", 0x1c, 0),
    fifo_ctrl("fifo_ctrl", 0x20, 0),
    fifo_status("fifo_status", 0x24, 0),
    ovrd("ovrd", 0x28, 0),
    val("val", 0x2c, 0),
    timeout_ctrl("timeout_ctrl", 0x30, 0),
    in("in"),
    tx_watermark_irq("tx_watermark_irq"),
    rx_watermark_irq("rx_watermark_irq"),
    tx_empty_irq("tx_empty_irq"),
    tx_done_irq("tx_done_irq"),
    rx_overflow_irq("rx_overflow_irq"),
    rx_frame_err_irq("rx_frame_err_irq"),
    rx_break_err_irq("rx_break_err_irq"),
    rx_timeout_irq("rx_timeout_irq"),
    rx_parity_irq("rx_parity_irq"),
    fatal_fault_alert("fatal_fault_alert"),
    serial_rx("serial_rx"),
    serial_tx("serial_tx") {
    intr_state.sync_always();
    intr_state.allow_read_write();
    intr_state.on_write(&opentitan::write_intr_state);

    intr_enable.sync_always();
    intr_enable.allow_read_write();
    intr_enable.on_write(&opentitan::write_intr_enable);

    intr_test.sync_always();
    intr_test.allow_read_write();
    intr_test.read_zero();
    intr_test.on_write(&opentitan::write_intr_test);

    alert_test.sync_always();
    alert_test.allow_read_write();
    alert_test.on_write(&opentitan::write_alert_test);

    ctrl.sync_always();
    ctrl.allow_read_write();
    ctrl.on_write(&opentitan::write_ctrl);

    status.sync_always();
    status.allow_read_ignore_write();

    rdata.sync_always();
    rdata.allow_read_ignore_write();
    rdata.on_read(&opentitan::read_rdata);

    wdata.sync_always();
    wdata.allow_read_write();
    wdata.read_zero();
    wdata.on_write(&opentitan::write_wdata);

    fifo_ctrl.sync_always();
    fifo_ctrl.allow_read_write();
    fifo_ctrl.on_write(&opentitan::write_fifo_ctrl);

    fifo_status.sync_always();
    fifo_status.allow_read_ignore_write();
    fifo_status.on_read(&opentitan::read_fifo_status);

    ovrd.sync_never();
    ovrd.allow_read_write();
    ovrd.on_write(&opentitan::write_ovrd);

    val.sync_always();
    val.allow_read_ignore_write();

    timeout_ctrl.sync_always();
    timeout_ctrl.allow_read_write();
    timeout_ctrl.on_write(&opentitan::write_timeout_ctrl);

    serial_tx.set_data_width(SERIAL_8_BITS);
    serial_tx.set_stop_bits(SERIAL_STOP_1);
    update_serial();

    SC_HAS_PROCESS(opentitan);
    SC_THREAD(tx_thread);
}

opentitan::~opentitan() {
    // nothing to do
}

void opentitan::reset() {
    peripheral::reset();

    m_rx_fifo = {};
    m_tx_fifo = {};

    m_txev.cancel();

    if (m_tx_busy) {
        m_tx_busy = false;
        m_txdone.notify(SC_ZERO_TIME);
    }

    update_irq();
    update_serial();
}

VCML_EXPORT_MODEL(vcml::serial::opentitan, name, args) {
    return new opentitan(name);
}

} // namespace serial
} // namespace vcml
