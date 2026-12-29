/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef VCML_SERIAL_OPENTITAN_H
#define VCML_SERIAL_OPENTITAN_H

#include "vcml/core/types.h"
#include "vcml/core/systemc.h"
#include "vcml/core/peripheral.h"
#include "vcml/core/model.h"

#include "vcml/protocols/tlm.h"
#include "vcml/protocols/gpio.h"
#include "vcml/protocols/serial.h"

namespace vcml {
namespace serial {

class opentitan : public peripheral, public serial_host
{
private:
    static constexpr size_t RX_FIFO_SIZE = 64;
    static constexpr size_t TX_FIFO_SIZE = 32;

    queue<u8> m_rx_fifo;
    queue<u8> m_tx_fifo;
    bool m_tx_busy;
    sc_event m_txev;
    sc_event m_txdone;

    bool is_rx_enabled() const;
    bool is_tx_enabled() const;

    bool is_rx_empty() const;
    bool is_tx_full() const;

    size_t rx_watermark() const;
    size_t tx_watermark() const;

    void update_serial();
    void update_irq();
    void update_rx(bool rx_overflow = false);
    void update_tx(bool tx_done = false);

    void rx_push(u8 data);

    void tx_thread();

    void write_intr_state(u32 val);
    void write_intr_enable(u32 val);
    void write_intr_test(u32 val);
    void write_alert_test(u32 val);
    void write_ctrl(u32 val);
    void write_wdata(u32 val);
    void write_fifo_ctrl(u32 val);
    void write_ovrd(u32 val);
    void write_timeout_ctrl(u32 val);

    u32 read_rdata();
    u32 read_fifo_status();

    virtual void handle_clock_update(hz_t oldclk, hz_t newclk) override;
    virtual void serial_receive(u8 data) override;

public:
    property<bool> untimed;

    reg<u32> intr_state;
    reg<u32> intr_enable;
    reg<u32> intr_test;
    reg<u32> alert_test;
    reg<u32> ctrl;
    reg<u32> status;
    reg<u32> rdata;
    reg<u32> wdata;
    reg<u32> fifo_ctrl;
    reg<u32> fifo_status;
    reg<u32> ovrd;
    reg<u32> val;
    reg<u32> timeout_ctrl;

    tlm_target_socket in;

    gpio_initiator_socket tx_watermark_irq;
    gpio_initiator_socket rx_watermark_irq;
    gpio_initiator_socket tx_empty_irq;
    gpio_initiator_socket tx_done_irq;
    gpio_initiator_socket rx_overflow_irq;
    gpio_initiator_socket rx_frame_err_irq;
    gpio_initiator_socket rx_break_err_irq;
    gpio_initiator_socket rx_timeout_irq;
    gpio_initiator_socket rx_parity_irq;

    gpio_initiator_socket fatal_fault_alert;

    serial_target_socket serial_rx;
    serial_initiator_socket serial_tx;

    opentitan(const sc_module_name& name);
    virtual ~opentitan();
    VCML_KIND(serial::opentitan);

    virtual void reset() override;
};

} // namespace serial
} // namespace vcml

#endif
