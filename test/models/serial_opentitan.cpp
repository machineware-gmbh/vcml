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

#include "vcml/models/serial/opentitan.h"

class opentitan_test : public test_base, public serial_host
{
public:
    enum addresses : u64 {
        INTR_STATE = 0x00,
        INTR_ENABLE = 0x04,
        INTR_TEST = 0x08,
        ALERT_TEST = 0x0c,
        CTRL = 0x10,
        STATUS = 0x14,
        RDATA = 0x18,
        WDATA = 0x1c,
        FIFO_CTRL = 0x20,
        FIFO_STATUS = 0x24,
        OVRD = 0x28,
        VAL = 0x2c,
        TIMEOUT_CTRL = 0x30,
    };

    struct reg_desc {
        const char* name;
        u64 addr;
        u32 reset;
        u32 mask;
        u32 ro_mask;
        bool readable;
        bool writable;
    };

    static constexpr reg_desc REGS[] = {
        { "INTR_STATE", INTR_STATE, 0x101, 0x1ff, 0x103, true, true },
        { "INTR_ENABLE", INTR_ENABLE, 0x0, 0x1ff, 0x0, true, true },
        { "INTR_TEST", INTR_TEST, 0x0, 0x1ff, 0x0, false, true },
        { "ALERT_TEST", ALERT_TEST, 0x80000000, 0x80000001, 0x0, true, true },
        { "CTRL", CTRL, 0x0, 0xffff03f7, 0x0, true, true },
        { "STATUS", STATUS, 0x3c, 0x3f, 0x3f, true, false },
        { "RDATA", RDATA, 0x0, 0xff, 0xff, true, false },
        { "WDATA", WDATA, 0x0, 0xff, 0x0, false, true },
        { "FIFO_CTRL", FIFO_CTRL, 0x0, 0xff, 0x0, true, true },
        { "FIFO_STATUS", FIFO_STATUS, 0x0, 0xff00ff, 0xff00ff, true, false },
        { "OVRD", OVRD, 0x0, 0x3, 0x0, true, true },
        { "VAL", VAL, 0x0, 0xffff, 0xffff, true, false },
        { "TIMEOUT_CTRL", TIMEOUT_CTRL, 0x0, 0x80ffffff, 0x0, true, true },
    };

    tlm_initiator_socket out;

    gpio_initiator_socket reset_out;

    clk_initiator_socket uart_clk;

    gpio_target_socket tx_watermark_irq;
    gpio_target_socket rx_watermark_irq;
    gpio_target_socket tx_empty_irq;
    gpio_target_socket tx_done_irq;
    gpio_target_socket rx_overflow_irq;
    gpio_target_socket rx_frame_err_irq;
    gpio_target_socket rx_break_err_irq;
    gpio_target_socket rx_timeout_irq;
    gpio_target_socket rx_parity_irq;

    gpio_target_socket fatal_fault_alert;

    serial_initiator_socket serial_tx;
    serial_target_socket serial_rx;

    serial::opentitan uart;

    string received; // characters sent by the uart
    size_t alerts;   // alerts sent by the uart

    opentitan_test(const sc_module_name& nm):
        test_base(nm),
        serial_host(),
        out("out"),
        reset_out("reset_out"),
        uart_clk("uart_clk"),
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
        serial_tx("serial_tx"),
        serial_rx("serial_rx"),
        uart("uart"),
        received(),
        alerts(0) {
        out.bind(uart.in);
        rst.bind(uart.rst);
        reset_out.bind(uart.rst);

        uart_clk.bind(uart.clk);
        uart_clk = 100 * MHz;

        uart.tx_watermark_irq.bind(tx_watermark_irq);
        uart.rx_watermark_irq.bind(rx_watermark_irq);
        uart.tx_empty_irq.bind(tx_empty_irq);
        uart.tx_done_irq.bind(tx_done_irq);
        uart.rx_overflow_irq.bind(rx_overflow_irq);
        uart.rx_frame_err_irq.bind(rx_frame_err_irq);
        uart.rx_break_err_irq.bind(rx_break_err_irq);
        uart.rx_timeout_irq.bind(rx_timeout_irq);
        uart.rx_parity_irq.bind(rx_parity_irq);

        uart.fatal_fault_alert.bind(fatal_fault_alert);

        uart.serial_rx.bind(serial_tx);
        uart.serial_tx.bind(serial_rx);

        add_test("reset_values", &opentitan_test::test_reset_values);
        add_test("read_only", &opentitan_test::test_read_only);
        add_test("reserved", &opentitan_test::test_reserved);
        add_test("intr_state_rw1c", &opentitan_test::test_intr_state_rw1c);
        add_test("intr_enable", &opentitan_test::test_intr_enable);
        add_test("reset_irqs", &opentitan_test::test_reset_irqs);
        add_test("baud", &opentitan_test::test_baud);
        add_test("tx", &opentitan_test::test_tx);
        add_test("tx_disabled", &opentitan_test::test_tx_disabled);
        add_test("rx", &opentitan_test::test_rx);
        add_test("rx_disabled", &opentitan_test::test_rx_disabled);
        add_test("tx_watermark", &opentitan_test::test_tx_watermark);
        add_test("rx_watermark", &opentitan_test::test_rx_watermark);
        add_test("tx_fifo_reset", &opentitan_test::test_tx_fifo_reset);
        add_test("rx_fifo_reset", &opentitan_test::test_rx_fifo_reset);
        add_test("tx_fifo_full", &opentitan_test::test_tx_fifo_full);
        add_test("rx_fifo_full", &opentitan_test::test_rx_fifo_full);
        add_test("rx_overflow", &opentitan_test::test_rx_overflow);
        add_test("alert_test", &opentitan_test::test_alert_test);
        add_test("system_loopback", &opentitan_test::test_system_loopback);
        add_test("system_loopback_external",
                 &opentitan_test::test_system_loopback_external);
        add_test("line_loopback", &opentitan_test::test_line_loopback);
        add_test("line_loopback_bypass",
                 &opentitan_test::test_line_loopback_bypass);
    }

    virtual void serial_receive(u8 data) override {
        log_debug("received 0x%02hhx from uart", data);
        received.push_back(data);
    }

    // The uart sends an alert as a pulse, which is over before the test can
    // read the alert line, so count the rising edges instead.
    virtual void gpio_notify(const gpio_target_socket& socket, bool state,
                             gpio_vector vector) override {
        if (socket == fatal_fault_alert && state)
            alerts++;
    }

    // The RTL answers every full-word access to one of its registers without
    // a bus error: reading a register that only has "wo" fields returns zero
    // and writing a register that only has "ro" fields changes nothing. VCML
    // registers that use allow_write_only() or allow_read_only() answer these
    // accesses with a command error instead. The two helpers below accept
    // both, so the tests only depend on the values of the registers.

    // returns true if val holds the value of the register
    bool read_reg(const reg_desc& reg, u32& val) {
        val = ~reg.reset;
        tlm_response_status rs = out.readw(reg.addr, val);
        if (rs == TLM_OK_RESPONSE)
            return true;

        if (reg.readable) {
            ADD_FAILURE() << "reading " << reg.name << " failed with "
                          << tlm_response_to_str(rs);
        } else {
            EXPECT_EQ(rs, TLM_COMMAND_ERROR_RESPONSE)
                << "unexpected response when reading " << reg.name;
        }

        return false;
    }

    // returns true if the uart accepted the write
    bool write_reg(const reg_desc& reg, u32 val) {
        tlm_response_status rs = out.writew(reg.addr, val);
        if (rs == TLM_OK_RESPONSE)
            return true;

        if (reg.writable) {
            ADD_FAILURE() << "writing " << mkstr("0x%08x", val) << " to "
                          << reg.name << " failed with "
                          << tlm_response_to_str(rs);
        } else {
            EXPECT_EQ(rs, TLM_COMMAND_ERROR_RESPONSE)
                << "unexpected response when writing " << reg.name;
        }

        return false;
    }

    static const reg_desc& find_reg(u64 addr) {
        for (const reg_desc& reg : REGS) {
            if (reg.addr == addr)
                return reg;
        }

        VCML_ERROR("no register at offset 0x%llx", addr);
    }

    void expect_reset_values(const char* when) {
        for (const reg_desc& reg : REGS) {
            u32 val;
            if (!read_reg(reg, val))
                continue;

            EXPECT_EQ(val, reg.reset)
                << reg.name << " reads " << mkstr("0x%08x", val) << " " << when
                << ", expected " << mkstr("0x%08x", reg.reset);
        }
    }

    void test_reset_values() {
        expect_reset_values("after power-on");

        // Move as many registers as possible away from their reset values.
        // TX and RX stay disabled, so the character written to WDATA remains
        // in the TX FIFO and nothing is received. That also changes the TX
        // bits of INTR_STATE and STATUS and the TX level in FIFO_STATUS.
        // Writing zero to ALERT_TEST clears its regwen bit (rw0c), which
        // only a reset sets again.
        const struct {
            u64 addr;
            u32 data;
        } writes[] = {
            { WDATA, 'x' },
            { INTR_ENABLE, 0x000001ff },
            { ALERT_TEST, 0x00000000 },
            { CTRL, 0xffff03f4 },      // all fields except TX and RX
            { FIFO_CTRL, 0x00000098 }, // RXILVL = rxlvl62, TXILVL = txlvl16
            { OVRD, 0x00000003 },
            { TIMEOUT_CTRL, 0x80ffffff },
        };

        for (const auto& wr : writes)
            write_reg(find_reg(wr.addr), wr.data);

        const u64 changed[] = {
            INTR_STATE, INTR_ENABLE, ALERT_TEST, CTRL,         STATUS,
            FIFO_CTRL,  FIFO_STATUS, OVRD,       TIMEOUT_CTRL,
        };

        for (u64 addr : changed) {
            const reg_desc& reg = find_reg(addr);
            u32 val;
            if (!read_reg(reg, val))
                continue;

            EXPECT_NE(val, reg.reset)
                << reg.name << " still holds its reset value "
                << mkstr("0x%08x", reg.reset)
                << ", so the reset below cannot be observed on it";
        }

        reset_out.pulse();
        wait(SC_ZERO_TIME);

        expect_reset_values("after reset");
    }

    void test_read_only() {
        for (const reg_desc& reg : REGS) {
            if (reg.ro_mask == 0)
                continue;

            u32 before;
            if (!read_reg(reg, before))
                continue;

            // try to set and to clear every bit of the register
            for (u32 data : { 0xffffffffu, 0x00000000u }) {
                write_reg(reg, data);

                u32 after;
                if (!read_reg(reg, after))
                    continue;

                EXPECT_EQ(after & reg.ro_mask, before & reg.ro_mask)
                    << "read-only bits " << mkstr("0x%08x", reg.ro_mask)
                    << " of " << reg.name << " changed from "
                    << mkstr("0x%08x", before) << " to "
                    << mkstr("0x%08x", after) << " after writing "
                    << mkstr("0x%08x", data);
            }
        }
    }

    void test_reserved() {
        for (const reg_desc& reg : REGS) {
            // all bits outside of the "Reset mask" from registers.md
            u32 reserved = ~reg.mask;

            // Set only the reserved bits, so that the write does not enable
            // or trigger anything. Two registers react to the zeros in their
            // fields nonetheless: WDATA puts a zero character into the TX
            // FIFO and ALERT_TEST clears its regwen bit. Neither of them
            // affects reserved bits.
            write_reg(reg, reserved);

            u32 val;
            if (!read_reg(reg, val))
                continue;

            EXPECT_EQ(val & reserved, 0u)
                << "reserved bits " << mkstr("0x%08x", reserved) << " of "
                << reg.name << " read " << mkstr("0x%08x", val & reserved)
                << " after writing ones to them";
        }
    }

    u32 read_intr_state() {
        u32 val;
        read_reg(find_reg(INTR_STATE), val);
        return val;
    }

    void test_intr_state_rw1c() {
        const struct {
            const char* name;
            u32 mask;
        } fields[] = {
            { "tx_done", bit(2) },      { "rx_overflow", bit(3) },
            { "rx_frame_err", bit(4) }, { "rx_break_err", bit(5) },
            { "rx_timeout", bit(6) },   { "rx_parity_err", bit(7) },
        };

        const u32 rw1c = 0xfc; // all of the fields above
        const reg_desc& intr_state = find_reg(INTR_STATE);
        const reg_desc& intr_test = find_reg(INTR_TEST);

        ASSERT_EQ(read_intr_state() & rw1c, 0u)
            << "rw1c bits of INTR_STATE are set after reset";

        // Nothing has been sent or received, so the uart has no reason to
        // set these bits by itself. Writing one to a bit of INTR_TEST forces
        // the corresponding bit of INTR_STATE to one, where it stays until
        // it gets cleared. The test cannot continue without them.
        ASSERT_TRUE(write_reg(intr_test, rw1c));
        ASSERT_EQ(read_intr_state() & rw1c, rw1c)
            << "writing " << mkstr("0x%08x", rw1c) << " to INTR_TEST did not"
            << " set the rw1c bits of INTR_STATE, so they cannot be tested";

        // writing zeros must not clear anything
        write_reg(intr_state, 0);
        EXPECT_EQ(read_intr_state() & rw1c, rw1c)
            << "writing zeros to INTR_STATE changed its rw1c bits";

        // clear one field after the other, all other fields must stay
        u32 expected = rw1c;
        for (const auto& field : fields) {
            write_reg(intr_state, field.mask);
            expected &= ~field.mask;
            EXPECT_EQ(read_intr_state() & rw1c, expected)
                << "unexpected rw1c bits in INTR_STATE after writing one to "
                << field.name;
        }

        // writing ones to cleared fields must not set them
        write_reg(intr_state, rw1c);
        EXPECT_EQ(read_intr_state() & rw1c, 0u)
            << "writing ones to INTR_STATE set its rw1c bits";

        // clear all fields with a single write
        ASSERT_TRUE(write_reg(intr_test, rw1c));
        ASSERT_EQ(read_intr_state() & rw1c, rw1c)
            << "INTR_TEST did not set the rw1c bits of INTR_STATE again";
        write_reg(intr_state, rw1c);
        EXPECT_EQ(read_intr_state() & rw1c, 0u)
            << "writing ones to all rw1c bits of INTR_STATE did not clear "
               "them";
    }

    // bit n is set if the irq line of the interrupt at bit n of INTR_STATE,
    // INTR_ENABLE and INTR_TEST is high
    u32 read_irqs() const {
        const gpio_target_socket* irqs[] = {
            &tx_watermark_irq, &rx_watermark_irq, &tx_done_irq,
            &rx_overflow_irq,  &rx_frame_err_irq, &rx_break_err_irq,
            &rx_timeout_irq,   &rx_parity_irq,    &tx_empty_irq,
        };

        u32 val = 0;
        for (size_t i = 0; i < std::size(irqs); i++) {
            if (irqs[i]->read())
                val |= bit(i);
        }

        return val;
    }

    // Writes enable to INTR_ENABLE and expects that the irq lines of exactly
    // those interrupts are high that are both pending and enabled. Enabling
    // and disabling interrupts must not change which ones are pending.
    void check_intr_enable(u32 enable, u32 pending) {
        const reg_desc& intr_enable = find_reg(INTR_ENABLE);
        write_reg(intr_enable, enable);

        u32 val;
        if (read_reg(intr_enable, val)) {
            EXPECT_EQ(val, enable)
                << "INTR_ENABLE reads " << mkstr("0x%03x", val)
                << " after writing " << mkstr("0x%03x", enable);
        }

        // give the uart one clock cycle to update its irq lines
        wait(clock_cycle());

        u32 irqs = read_irqs();
        EXPECT_EQ(irqs, pending & enable)
            << "irq lines are " << mkstr("0x%03x", irqs) << ", expected "
            << mkstr("0x%03x", pending & enable)
            << " with INTR_STATE = " << mkstr("0x%03x", pending)
            << " and INTR_ENABLE = " << mkstr("0x%03x", enable);

        val = read_intr_state();
        EXPECT_EQ(val, pending)
            << "INTR_STATE changed from " << mkstr("0x%03x", pending) << " to "
            << mkstr("0x%03x", val) << " after writing "
            << mkstr("0x%03x", enable) << " to INTR_ENABLE";
    }

    void check_intr_enable_patterns(u32 pending) {
        // everything disabled
        check_intr_enable(0, pending);

        // one interrupt at a time, which also disables the previous one
        for (size_t i = 0; i < 9; i++)
            check_intr_enable(bit(i), pending);

        // everything enabled and disabled again
        check_intr_enable(0x1ff, pending);
        check_intr_enable(0, pending);
    }

    void test_intr_enable() {
        // The TX FIFO is empty after reset, so tx_watermark and tx_empty are
        // pending. Enabling any other interrupt must not raise its irq line.
        ASSERT_EQ(read_intr_state(), 0x101u)
            << "unexpected interrupts pending after reset";
        check_intr_enable_patterns(0x101);

        // INTR_TEST makes all interrupts pending. Their irq lines must stay
        // low until they get enabled.
        ASSERT_TRUE(write_reg(find_reg(INTR_TEST), 0x1ff));
        ASSERT_EQ(read_intr_state(), 0x1ffu)
            << "writing 0x1ff to INTR_TEST did not make all interrupts "
               "pending";
        check_intr_enable_patterns(0x1ff);
    }

    void test_reset_irqs() {
        // raise all irq lines, the test cannot continue without them
        ASSERT_TRUE(write_reg(find_reg(INTR_TEST), 0x1ff));
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), 0x1ff));
        wait(clock_cycle());

        u32 irqs = read_irqs();
        ASSERT_EQ(irqs, 0x1ffu)
            << "irq lines are " << mkstr("0x%03x", irqs) << " after forcing "
            << "and enabling all interrupts, expected 0x1ff";

        // all irq lines must be low while the reset is asserted
        reset_out = true;
        wait(clock_cycle());

        irqs = read_irqs();
        EXPECT_EQ(irqs, 0u)
            << "irq lines are " << mkstr("0x%03x", irqs) << " during reset";

        // The reset disables all interrupts, so the irq lines must stay low
        // after it, although tx_watermark and tx_empty are pending again.
        reset_out = false;
        wait(clock_cycle());

        irqs = read_irqs();
        EXPECT_EQ(irqs, 0u)
            << "irq lines are " << mkstr("0x%03x", irqs) << " after reset";
    }

    // Writes nco to CTRL.NCO and expects the baud rate from the theory of
    // operation: f_baud = (1 / 16) * (NCO / 2^16) * f_pclk. This is usually
    // not an integer, so both neighbouring integers are accepted.
    void check_baud(u32 nco) {
        ASSERT_TRUE(write_reg(find_reg(CTRL), nco << 16));

        hz_t pclk = uart_clk.get_hz();
        u64 scaled = (u64)nco * pclk; // f_baud * 2^20
        baud_t lower = scaled >> 20;
        baud_t upper = (scaled + bitmask(20)) >> 20;

        EXPECT_THAT(uart.serial_tx.baud(), AllOf(Ge(lower), Le(upper)))
            << "wrong baud rate for NCO = " << mkstr("0x%04x", nco)
            << " and a clock of " << pclk << " Hz, expected "
            << mkstr("%.2f", (double)scaled / (1 << 20));
    }

    void test_baud() {
        // periods of both clocks are multiples of the time resolution
        for (hz_t pclk : { 100 * MHz, 25 * MHz }) {
            uart_clk = pclk;
            ASSERT_EQ(uart.clk.get_hz(), pclk) << "uart clock did not change";

            // lowest, highest and exactly representable baud rate
            for (u32 nco : { 0x0001u, 0xffffu, 0x8000u })
                check_baud(nco);

            // NCO for common baud rates as software computes it according
            // to the programmers guide
            for (u64 baud : { 9600u, 115200u, 230400u, 1000000u })
                check_baud((baud << 20) / pclk);
        }

        uart_clk = 100 * MHz;
    }

    enum tx_bits : u32 {
        CTRL_TX = bit(0),
        STATUS_TXEMPTY = bit(2),
        STATUS_TXIDLE = bit(3),
        INTR_TX_DONE = bit(2),
    };

    // CTRL.NCO = 0x8000 yields 3125000 baud with the 100 MHz clock of the
    // uart, so every bit takes 320 ns. A character needs ten of them without
    // parity: a start bit, eight data bits and a stop bit.
    const u32 tx_nco = 0x8000;
    const sc_time tx_bit = sc_time(320, SC_NS);

    // Time to wait until the uart must have sent the given number of
    // characters. The RTL may need up to one bit until it starts sending.
    sc_time tx_time(size_t chars) const { return (10.0 * chars + 2) * tx_bit; }

    u32 read_status() {
        u32 val;
        read_reg(find_reg(STATUS), val);
        return val;
    }

    u32 read_tx_level() {
        u32 val;
        read_reg(find_reg(FIFO_STATUS), val);
        return val & 0xff;
    }

    void write_wdata(const string& data) {
        for (char c : data)
            ASSERT_TRUE(write_reg(find_reg(WDATA), (u8)c));
    }

    // The uart has characters left to send: TXIDLE is clear and tx_done is
    // neither pending nor is its irq line high.
    void expect_tx_pending(const string& when) {
        EXPECT_FALSE(read_status() & STATUS_TXIDLE)
            << "STATUS.TXIDLE is set " << when;
        EXPECT_FALSE(read_intr_state() & INTR_TX_DONE)
            << "INTR_STATE.tx_done is set " << when;
        EXPECT_FALSE(tx_done_irq) << "tx_done irq line is high " << when;
    }

    // The uart has sent exactly the characters of data, its TX FIFO is empty
    // and tx_done is pending, which raises its irq line.
    void expect_tx_done(const string& data, const string& when) {
        EXPECT_EQ(received, data) << "wrong characters received " << when;

        u32 status = read_status();
        EXPECT_TRUE(status & STATUS_TXEMPTY)
            << "STATUS.TXEMPTY is clear " << when;
        EXPECT_TRUE(status & STATUS_TXIDLE)
            << "STATUS.TXIDLE is clear " << when;
        EXPECT_EQ(read_tx_level(), 0u)
            << "FIFO_STATUS.TXLVL is not zero " << when;
        EXPECT_TRUE(read_intr_state() & INTR_TX_DONE)
            << "INTR_STATE.tx_done is clear " << when;
        EXPECT_TRUE(tx_done_irq) << "tx_done irq line is low " << when;
    }

    void test_tx() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_TX_DONE));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_TX));

        // a single character first, then more than one to see their order
        for (string data : { "U", "OpenTitan" }) {
            received.clear();
            write_wdata(data);

            wait(tx_bit);
            expect_tx_pending("one bit after writing \"" + data + "\"");

            wait(tx_time(data.length()));
            expect_tx_done(data, "after sending \"" + data + "\"");

            // tx_done stays pending until software clears it
            ASSERT_TRUE(write_reg(find_reg(INTR_STATE), INTR_TX_DONE));
        }
    }

    void test_tx_disabled() {
        const string data = "abc";

        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_TX_DONE));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16));

        // characters written while TX is disabled stay in the TX FIFO
        received.clear();
        write_wdata(data);
        wait(tx_time(data.length()));

        EXPECT_EQ(received, "") << "characters received while TX is disabled";
        EXPECT_EQ(read_tx_level(), data.length())
            << "wrong FIFO_STATUS.TXLVL while TX is disabled";
        EXPECT_FALSE(read_status() & STATUS_TXEMPTY)
            << "STATUS.TXEMPTY is set while TX is disabled";
        expect_tx_pending("while TX is disabled");

        // enabling TX sends them
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_TX));

        wait(tx_bit);
        expect_tx_pending("one bit after enabling TX");

        wait(tx_time(data.length()));
        expect_tx_done(data, "after enabling TX");
    }

    enum rx_bits : u32 {
        CTRL_RX = bit(1),
        STATUS_RXIDLE = bit(4),
        STATUS_RXEMPTY = bit(5),
        INTR_RX_WATERMARK = bit(1),
        INTR_RX_ERRORS = 0xf8, // overflow, frame, break, timeout and parity
    };

    // Sends the characters to the uart, one after the other, the way a
    // device does that matches CTRL.NCO = tx_nco and the reset value of
    // CTRL.PARITY_EN: with 3125000 baud and without parity.
    void send_chars(const string& data) {
        serial_tx.set_baud(3125000);
        serial_tx.set_data_width(SERIAL_8_BITS);
        serial_tx.set_parity(SERIAL_PARITY_NONE);
        serial_tx.set_stop_bits(SERIAL_STOP_1);

        for (char c : data) {
            serial_tx.send((u8)c);
            wait(10 * tx_bit);
        }
    }

    u32 read_rx_level() {
        u32 val;
        read_reg(find_reg(FIFO_STATUS), val);
        return (val >> 16) & 0xff;
    }

    // Reads the given number of characters from RDATA
    string read_rdata(size_t count) {
        string data;
        for (size_t i = 0; i < count; i++) {
            u32 val = 0;
            EXPECT_TRUE(read_reg(find_reg(RDATA), val));
            EXPECT_EQ(val & ~0xffu, 0u) << "reserved bits of RDATA are set";
            data.push_back((char)val);
        }

        return data;
    }

    // The RX FIFO is empty and the receiver is not busy with a character.
    // FIFO_CTRL.RXILVL is zero in these tests, so rx_watermark is pending
    // as long as the RX FIFO holds at least one character, but not now.
    void expect_rx_empty(const string& when) {
        u32 status = read_status();
        EXPECT_TRUE(status & STATUS_RXEMPTY)
            << "STATUS.RXEMPTY is clear " << when;
        EXPECT_TRUE(status & STATUS_RXIDLE)
            << "STATUS.RXIDLE is clear " << when;
        EXPECT_EQ(read_rx_level(), 0u)
            << "FIFO_STATUS.RXLVL is not zero " << when;
        EXPECT_FALSE(read_intr_state() & INTR_RX_WATERMARK)
            << "INTR_STATE.rx_watermark is set " << when;
        EXPECT_FALSE(rx_watermark_irq)
            << "rx_watermark irq line is high " << when;
    }

    // The RX FIFO holds the given number of characters, which the uart has
    // received completely and without errors. rx_watermark is pending and
    // raises its irq line.
    void expect_rx_chars(size_t count, const string& when) {
        u32 status = read_status();
        EXPECT_FALSE(status & STATUS_RXEMPTY)
            << "STATUS.RXEMPTY is set " << when;
        // EXPECT_TRUE(status & STATUS_RXIDLE)
        //     << "STATUS.RXIDLE is clear " << when;
        EXPECT_EQ(read_rx_level(), count)
            << "wrong FIFO_STATUS.RXLVL " << when;

        u32 state = read_intr_state();
        EXPECT_TRUE(state & INTR_RX_WATERMARK)
            << "INTR_STATE.rx_watermark is clear " << when;
        EXPECT_TRUE(rx_watermark_irq)
            << "rx_watermark irq line is low " << when;
        EXPECT_EQ(state & INTR_RX_ERRORS, 0u)
            << "rx error interrupts are pending " << when;
    }

    void test_rx() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));
        expect_rx_empty("before receiving");

        // a single character first, then more than one to see their order
        for (string data : { "U", "OpenTitan" }) {
            send_chars(data);
            expect_rx_chars(data.length(), "after receiving \"" + data + "\"");

            // rx_watermark follows the level of the RX FIFO, software
            // cannot clear it
            ASSERT_TRUE(write_reg(find_reg(INTR_STATE), INTR_RX_WATERMARK));
            EXPECT_TRUE(read_intr_state() & INTR_RX_WATERMARK)
                << "INTR_STATE.rx_watermark is clear after writing 1 to it";
            EXPECT_TRUE(rx_watermark_irq)
                << "rx_watermark irq line is low after writing 1 to "
                   "INTR_STATE.rx_watermark";

            // RDATA returns the characters in the order of their arrival
            // and every read removes one of them from the RX FIFO
            for (size_t i = 0; i < data.length(); i++) {
                EXPECT_EQ(read_rdata(1), data.substr(i, 1))
                    << "wrong character " << i << " of \"" << data << "\"";
                EXPECT_EQ(read_rx_level(), data.length() - i - 1)
                    << "wrong FIFO_STATUS.RXLVL after reading character " << i
                    << " of \"" << data << "\"";
            }

            expect_rx_empty("after reading \"" + data + "\"");
        }
    }

    void test_rx_disabled() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16));

        // characters sent to the uart while RX is disabled are lost
        send_chars("abc");
        expect_rx_empty("after sending characters while RX is disabled");

        // enabling RX does not bring them back
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));
        expect_rx_empty("after enabling RX");

        send_chars("de");
        EXPECT_EQ(read_rx_level(), 2u)
            << "wrong FIFO_STATUS.RXLVL after enabling RX";

        // disabling RX keeps what is in the RX FIFO, but nothing gets added
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16));
        send_chars("f");
        EXPECT_EQ(read_rx_level(), 2u)
            << "wrong FIFO_STATUS.RXLVL after disabling RX";
        EXPECT_EQ(read_rdata(2), "de")
            << "wrong characters in the RX FIFO after disabling RX";
        expect_rx_empty("after reading the RX FIFO while RX is disabled");
    }

    enum watermark_bits : u32 {
        INTR_TX_WATERMARK = bit(0),
    };

    // Watermarks in characters that FIFO_CTRL.TXILVL and FIFO_CTRL.RXILVL
    // select, starting with the value zero. All other values are reserved.
    static constexpr size_t TX_WATERMARKS[] = { 1, 2, 4, 8, 16 };
    static constexpr size_t RX_WATERMARKS[] = { 1, 2, 4, 8, 16, 32, 62 };

    void write_txilvl(u32 txilvl) {
        ASSERT_TRUE(write_reg(find_reg(FIFO_CTRL), txilvl << 5));
    }

    void write_rxilvl(u32 rxilvl) {
        ASSERT_TRUE(write_reg(find_reg(FIFO_CTRL), rxilvl << 2));
    }

    // Empties both FIFOs and disables TX, RX and all interrupts
    void reset_uart() {
        reset_out.pulse();
        wait(SC_ZERO_TIME);
    }

    // The interrupt, which must be enabled, is pending or not and its irq
    // line shows the same.
    void expect_intr(const char* name, u32 intr, bool pending,
                     const string& when) {
        // give the uart one clock cycle to update the interrupt
        wait(clock_cycle());

        EXPECT_EQ((read_intr_state() & intr) != 0, pending)
            << "INTR_STATE." << name << " is " << (pending ? "clear " : "set ")
            << when;
        EXPECT_EQ((read_irqs() & intr) != 0, pending)
            << name << " irq line is " << (pending ? "low " : "high ") << when;
    }

    // tx_watermark is a status interrupt, it is pending as long as the TX
    // FIFO holds fewer characters than the watermark.
    void expect_tx_watermark(u32 txilvl, size_t chars) {
        const string when = mkstr(
            "with %zu characters in the TX FIFO and "
            "TXILVL = %u",
            chars, txilvl);
        EXPECT_EQ(read_tx_level(), chars)
            << "wrong FIFO_STATUS.TXLVL, expected the TX FIFO " << when;
        expect_intr("tx_watermark", INTR_TX_WATERMARK,
                    chars < TX_WATERMARKS[txilvl], when);
    }

    // rx_watermark is a status interrupt, it is pending as long as the RX
    // FIFO holds at least as many characters as the watermark.
    void expect_rx_watermark(u32 rxilvl, size_t chars) {
        const string when = mkstr(
            "with %zu characters in the RX FIFO and "
            "RXILVL = %u",
            chars, rxilvl);
        EXPECT_EQ(read_rx_level(), chars)
            << "wrong FIFO_STATUS.RXLVL, expected the RX FIFO " << when;
        expect_intr("rx_watermark", INTR_RX_WATERMARK,
                    chars >= RX_WATERMARKS[rxilvl], when);
    }

    void test_tx_watermark() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);

        for (u32 txilvl = 0; txilvl < std::size(TX_WATERMARKS); txilvl++) {
            const size_t mark = TX_WATERMARKS[txilvl];

            // TX stays disabled at first, so that the characters written
            // to WDATA remain in the TX FIFO
            reset_uart();
            ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_TX_WATERMARK));
            ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16));
            write_txilvl(txilvl);
            expect_tx_watermark(txilvl, 0);

            // one character less than the watermark, then the watermark
            if (mark > 1) {
                write_wdata(string(mark - 1, 'x'));
                expect_tx_watermark(txilvl, mark - 1);
            }

            write_wdata("x");
            expect_tx_watermark(txilvl, mark);

            // sending the characters takes the level below the watermark
            received.clear();
            ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_TX));
            wait(tx_time(mark));
            EXPECT_EQ(received.length(), mark)
                << "wrong number of characters sent with TXILVL = " << txilvl;
            expect_tx_watermark(txilvl, 0);
        }

        // a new watermark applies at once to what the TX FIFO holds already
        reset_uart();
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_TX_WATERMARK));
        write_wdata("xyz");

        for (u32 txilvl : { 0u, 1u, 2u, 3u, 4u, 0u }) {
            write_txilvl(txilvl);
            expect_tx_watermark(txilvl, 3);
        }
    }

    void test_rx_watermark() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);

        for (u32 rxilvl = 0; rxilvl < std::size(RX_WATERMARKS); rxilvl++) {
            const size_t mark = RX_WATERMARKS[rxilvl];

            reset_uart();
            ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
            ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));
            write_rxilvl(rxilvl);
            expect_rx_watermark(rxilvl, 0);

            // one character less than the watermark, then the watermark
            if (mark > 1) {
                send_chars(string(mark - 1, 'x'));
                expect_rx_watermark(rxilvl, mark - 1);
            }

            send_chars("x");
            expect_rx_watermark(rxilvl, mark);

            // reading a character takes the level below the watermark
            read_rdata(1);
            expect_rx_watermark(rxilvl, mark - 1);
        }

        // a new watermark applies at once to what the RX FIFO holds already
        reset_uart();
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));
        send_chars("xyz");

        for (u32 rxilvl : { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 0u }) {
            write_rxilvl(rxilvl);
            expect_rx_watermark(rxilvl, 3);
        }
    }

    enum fifo_reset_bits : u32 {
        FIFO_CTRL_RXRST = bit(0),
        FIFO_CTRL_TXRST = bit(1),
        INTR_TX_EMPTY = bit(8),
    };

    // The FIFO reset tests use watermarks of four characters for both FIFOs
    // and put six characters into each of them. That clears tx_watermark
    // and tx_empty and makes rx_watermark pending, so that a FIFO reset
    // changes all three of them.
    const u32 fifo_ilvl = 2 << 5 | 2 << 2;
    const string fifo_tx_data = "abcdef";
    const string fifo_rx_data = "uvwxyz";

    // TX stays disabled, so the characters remain in the TX FIFO
    void fill_fifos() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE),
                              INTR_TX_WATERMARK | INTR_RX_WATERMARK |
                                  INTR_TX_DONE | INTR_TX_EMPTY));
        ASSERT_TRUE(write_reg(find_reg(FIFO_CTRL), fifo_ilvl));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));

        received.clear();
        write_wdata(fifo_tx_data);
        send_chars(fifo_rx_data);
    }

    void expect_tx_fifo_filled(const string& when) {
        EXPECT_EQ(read_tx_level(), fifo_tx_data.length())
            << "wrong FIFO_STATUS.TXLVL " << when;
        EXPECT_FALSE(read_status() & STATUS_TXEMPTY)
            << "STATUS.TXEMPTY is set " << when;
        expect_intr("tx_watermark", INTR_TX_WATERMARK, false, when);
        expect_intr("tx_empty", INTR_TX_EMPTY, false, when);
    }

    void expect_rx_fifo_filled(const string& when) {
        EXPECT_EQ(read_rx_level(), fifo_rx_data.length())
            << "wrong FIFO_STATUS.RXLVL " << when;
        EXPECT_FALSE(read_status() & STATUS_RXEMPTY)
            << "STATUS.RXEMPTY is set " << when;
        expect_intr("rx_watermark", INTR_RX_WATERMARK, true, when);
    }

    // The TX FIFO is empty. No character has been sent, so tx_done must not
    // be pending.
    void expect_tx_fifo_cleared(const string& when) {
        EXPECT_EQ(read_tx_level(), 0u)
            << "FIFO_STATUS.TXLVL is not zero " << when;

        u32 status = read_status();
        EXPECT_TRUE(status & STATUS_TXEMPTY)
            << "STATUS.TXEMPTY is clear " << when;
        EXPECT_TRUE(status & STATUS_TXIDLE)
            << "STATUS.TXIDLE is clear " << when;

        expect_intr("tx_watermark", INTR_TX_WATERMARK, true, when);
        expect_intr("tx_empty", INTR_TX_EMPTY, true, when);
        expect_intr("tx_done", INTR_TX_DONE, false, when);
    }

    void expect_rx_fifo_cleared(const string& when) {
        EXPECT_EQ(read_rx_level(), 0u)
            << "FIFO_STATUS.RXLVL is not zero " << when;
        EXPECT_TRUE(read_status() & STATUS_RXEMPTY)
            << "STATUS.RXEMPTY is clear " << when;
        expect_intr("rx_watermark", INTR_RX_WATERMARK, false, when);
    }

    // TXRST and RXRST are write-only and read zero. The watermarks written
    // together with them are stored.
    void expect_fifo_ilvl(const string& when) {
        u32 val = 0;
        ASSERT_TRUE(read_reg(find_reg(FIFO_CTRL), val));
        EXPECT_EQ(val, fifo_ilvl)
            << "FIFO_CTRL reads " << mkstr("0x%02x", val) << " " << when
            << ", expected " << mkstr("0x%02x", fifo_ilvl);
    }

    void test_tx_fifo_reset() {
        fill_fifos();
        expect_tx_fifo_filled("before TXRST");
        expect_rx_fifo_filled("before TXRST");

        // TXRST empties the TX FIFO and leaves the RX FIFO alone
        ASSERT_TRUE(
            write_reg(find_reg(FIFO_CTRL), fifo_ilvl | FIFO_CTRL_TXRST));
        expect_tx_fifo_cleared("after TXRST");
        expect_rx_fifo_filled("after TXRST");
        expect_fifo_ilvl("after TXRST");

        // the uart does not send the characters that TXRST has removed
        ASSERT_TRUE(
            write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX | CTRL_TX));
        wait(tx_time(fifo_tx_data.length()));
        EXPECT_EQ(received, "") << "characters sent after TXRST";

        // the TX FIFO takes new characters afterwards
        write_wdata("z");
        wait(tx_time(1));
        EXPECT_EQ(received, "z") << "wrong characters sent after TXRST";

        EXPECT_EQ(read_rdata(fifo_rx_data.length()), fifo_rx_data)
            << "wrong characters in the RX FIFO after TXRST";
    }

    void test_rx_fifo_reset() {
        fill_fifos();
        expect_tx_fifo_filled("before RXRST");
        expect_rx_fifo_filled("before RXRST");

        // RXRST empties the RX FIFO and leaves the TX FIFO alone
        ASSERT_TRUE(
            write_reg(find_reg(FIFO_CTRL), fifo_ilvl | FIFO_CTRL_RXRST));
        expect_rx_fifo_cleared("after RXRST");
        expect_tx_fifo_filled("after RXRST");
        expect_fifo_ilvl("after RXRST");

        // the RX FIFO takes new characters afterwards
        send_chars("z");
        EXPECT_EQ(read_rx_level(), 1u)
            << "wrong FIFO_STATUS.RXLVL after RXRST";
        EXPECT_EQ(read_rdata(1), "z")
            << "wrong character in the RX FIFO after RXRST";

        ASSERT_TRUE(
            write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX | CTRL_TX));
        wait(tx_time(fifo_tx_data.length()));
        EXPECT_EQ(received, fifo_tx_data)
            << "wrong characters sent after RXRST";
    }

    enum full_bits : u32 {
        STATUS_TXFULL = bit(0),
        STATUS_RXFULL = bit(1),
        INTR_RX_OVERFLOW = bit(3),
    };

    // FIFO depths in characters
    static constexpr size_t TX_FIFO_DEPTH = 32;
    static constexpr size_t RX_FIFO_DEPTH = 64;

    // Returns count different characters, starting with '0'. None of them
    // is '~' or '!', which the tests use for characters that get dropped.
    static string make_chars(size_t count) {
        string data;
        for (size_t i = 0; i < count; i++)
            data.push_back((char)('0' + i));
        return data;
    }

    void expect_tx_full(bool full, size_t chars, const string& when) {
        EXPECT_EQ(read_tx_level(), chars)
            << "wrong FIFO_STATUS.TXLVL " << when;
        EXPECT_EQ((read_status() & STATUS_TXFULL) != 0, full)
            << "STATUS.TXFULL is " << (full ? "clear " : "set ") << when;
    }

    void expect_rx_full(bool full, size_t chars, const string& when) {
        EXPECT_EQ(read_rx_level(), chars)
            << "wrong FIFO_STATUS.RXLVL " << when;
        EXPECT_EQ((read_status() & STATUS_RXFULL) != 0, full)
            << "STATUS.RXFULL is " << (full ? "clear " : "set ") << when;
    }

    void test_tx_fifo_full() {
        const string data = make_chars(TX_FIFO_DEPTH);

        // TX stays disabled, so the characters remain in the TX FIFO
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16));
        received.clear();

        write_wdata(data.substr(0, TX_FIFO_DEPTH - 1));
        expect_tx_full(false, TX_FIFO_DEPTH - 1,
                       "with one free entry in the TX FIFO");

        write_wdata(data.substr(TX_FIFO_DEPTH - 1));
        expect_tx_full(true, TX_FIFO_DEPTH, "with a full TX FIFO");

        // the uart drops characters written to a full TX FIFO
        write_wdata("~");
        expect_tx_full(true, TX_FIFO_DEPTH, "after writing to a full TX FIFO");

        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_TX));
        wait(tx_time(TX_FIFO_DEPTH + 1));
        EXPECT_EQ(received, data)
            << "wrong characters sent after writing to a full TX FIFO";
        expect_tx_full(false, 0, "after sending all characters");
    }

    void test_rx_fifo_full() {
        const string data = make_chars(RX_FIFO_DEPTH);

        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));

        send_chars(data.substr(0, RX_FIFO_DEPTH - 1));
        expect_rx_full(false, RX_FIFO_DEPTH - 1,
                       "with one free entry in the RX FIFO");

        // filling the last entry is not an overflow
        send_chars(data.substr(RX_FIFO_DEPTH - 1));
        expect_rx_full(true, RX_FIFO_DEPTH, "with a full RX FIFO");
        EXPECT_FALSE(read_intr_state() & INTR_RX_OVERFLOW)
            << "INTR_STATE.rx_overflow is set with a full RX FIFO";

        // reading one character makes room again
        EXPECT_EQ(read_rdata(1), data.substr(0, 1))
            << "wrong first character in a full RX FIFO";
        expect_rx_full(false, RX_FIFO_DEPTH - 1,
                       "after reading one character from a full RX FIFO");

        EXPECT_EQ(read_rdata(RX_FIFO_DEPTH - 1), data.substr(1))
            << "wrong characters in a full RX FIFO";
    }

    void test_rx_overflow() {
        const string data = make_chars(RX_FIFO_DEPTH);

        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_OVERFLOW));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_RX));

        send_chars(data);
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, false,
                    "with a full RX FIFO");

        // a character that arrives while the RX FIFO is full gets dropped
        // and raises rx_overflow
        send_chars("~");
        expect_rx_full(true, RX_FIFO_DEPTH, "after an overflow");
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, true,
                    "after receiving a character with a full RX FIFO");

        // rx_overflow is an event, software can clear it although the RX
        // FIFO is still full
        ASSERT_TRUE(write_reg(find_reg(INTR_STATE), INTR_RX_OVERFLOW));
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, false,
                    "after clearing it with a full RX FIFO");

        // the next dropped character raises it again
        send_chars("!");
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, true,
                    "after a second overflow");

        // the RX FIFO holds the characters that arrived before it was full
        EXPECT_EQ(read_rdata(RX_FIFO_DEPTH), data)
            << "wrong characters in the RX FIFO after an overflow";
        expect_rx_full(false, 0, "after reading all characters");

        // reading does not clear rx_overflow, only software does
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, true,
                    "after reading all characters");
        ASSERT_TRUE(write_reg(find_reg(INTR_STATE), INTR_RX_OVERFLOW));
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, false,
                    "after clearing it with an empty RX FIFO");

        // a character that fits is received without another overflow
        send_chars("z");
        EXPECT_EQ(read_rdata(1), "z")
            << "wrong character received after an overflow";
        expect_intr("rx_overflow", INTR_RX_OVERFLOW, false,
                    "after receiving a character that fits");
    }

    enum alert_test_bits : u32 {
        ALERT_TEST_FATAL_FAULT = bit(0),
        ALERT_TEST_REGWEN = bit(31),
    };

    // Writes val to ALERT_TEST and expects that the uart sends one alert or
    // none. Afterwards regwen must read as given and fatal_fault, which is
    // write-only, as zero.
    void check_alert_test(u32 val, bool alert, bool regwen,
                          const string& state) {
        const string when = mkstr("after writing 0x%08x to ALERT_TEST ", val) +
                            state;

        size_t before = alerts;
        ASSERT_TRUE(write_reg(find_reg(ALERT_TEST), val));
        wait(clock_cycle());

        EXPECT_EQ(alerts - before, alert ? 1u : 0u)
            << "wrong number of alerts " << when;
        EXPECT_FALSE(fatal_fault_alert) << "alert line is still high " << when;

        u32 rd = 0;
        ASSERT_TRUE(read_reg(find_reg(ALERT_TEST), rd));
        EXPECT_EQ(rd, regwen ? (u32)ALERT_TEST_REGWEN : 0u)
            << "ALERT_TEST reads " << mkstr("0x%08x ", rd) << when;
    }

    void test_alert_test() {
        const u32 fault = ALERT_TEST_FATAL_FAULT;
        const u32 regwen = ALERT_TEST_REGWEN;
        const string enabled = "with regwen set";
        const string locked = "with regwen clear";

        EXPECT_FALSE(fatal_fault_alert) << "alert line is high after reset";

        // every write of fatal_fault sends one alert as long as regwen is
        // set, writing regwen alone sends none
        check_alert_test(regwen, false, true, enabled);
        check_alert_test(regwen | fault, true, true, enabled);
        check_alert_test(regwen | fault, true, true, enabled);

        // The write that clears regwen still sends its alert, because the
        // uart looks at regwen as it was before the write.
        check_alert_test(fault, true, false, enabled);

        // no more alerts afterwards and regwen cannot be set again
        check_alert_test(regwen | fault, false, false, locked);
        check_alert_test(fault, false, false, locked);
        check_alert_test(regwen, false, false, locked);

        // only a reset sets regwen again
        reset_uart();
        check_alert_test(regwen | fault, true, true, "after a reset");

        // clearing regwen without fatal_fault sends no alert
        check_alert_test(0, false, false, enabled);
        check_alert_test(regwen | fault, false, false, locked);
    }

    enum loopback_bits : u32 {
        CTRL_SLPBK = bit(4),
        CTRL_LLPBK = bit(5),
    };

    // CTRL for the loopback tests, without the loopback bits
    const u32 loopback_ctrl = tx_nco << 16 | CTRL_TX | CTRL_RX;

    // System loopback connects the transmitter to the receiver inside of
    // the uart and keeps the TX line idle.
    void test_system_loopback() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE),
                              INTR_TX_DONE | INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl | CTRL_SLPBK));
        received.clear();

        // a single character first, then more than one to see their order
        for (string data : { "U", "OpenTitan" }) {
            const string when = "after sending \"" + data +
                                "\" in system loopback";

            // the uart receives what it sends
            write_wdata(data);
            wait(tx_time(data.length()));
            expect_rx_chars(data.length(), when);
            expect_intr("tx_done", INTR_TX_DONE, true, when);
            EXPECT_EQ(read_rdata(data.length()), data)
                << "wrong characters in the RX FIFO " << when;

            // everything was sent and read, so the uart is idle again
            u32 status = read_status();
            EXPECT_EQ(status, find_reg(STATUS).reset)
                << "STATUS reads " << mkstr("0x%02x ", status) << when
                << " and reading it from RDATA";
            ASSERT_TRUE(write_reg(find_reg(INTR_STATE), INTR_TX_DONE));
        }

        EXPECT_EQ(received, "")
            << "characters left the uart in system loopback";

        // without system loopback the characters leave the uart again
        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl));
        write_wdata("z");
        wait(tx_time(1));
        EXPECT_EQ(received, "z")
            << "wrong characters sent after disabling system loopback";
        expect_rx_empty("after sending without system loopback");
    }

    // The receiver listens to the transmitter in system loopback, not to
    // the RX line.
    void test_system_loopback_external() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl | CTRL_SLPBK));

        send_chars("abc");
        expect_rx_empty(
            "after sending characters to the uart in system "
            "loopback");
    }

    // Line loopback connects the RX line to the TX line. The receiver sees
    // an idle line instead.
    void test_line_loopback() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE),
                              INTR_TX_DONE | INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl | CTRL_LLPBK));

        // a single character first, then more than one to see their order
        for (string data : { "U", "OpenTitan" }) {
            const string when = "after sending \"" + data +
                                "\" to the uart in line loopback";

            received.clear();
            send_chars(data);
            EXPECT_EQ(received, data) << "wrong characters returned " << when;
            expect_rx_empty(when);

            // the transmitter of the uart has not sent anything
            expect_intr("tx_done", INTR_TX_DONE, false, when);
        }

        // without line loopback the uart receives the characters again
        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl));
        received.clear();
        send_chars("z");
        EXPECT_EQ(received, "")
            << "characters returned after disabling line loopback";
        EXPECT_EQ(read_rdata(1), "z")
            << "wrong character received after disabling line loopback";
    }

    // Line loopback bypasses transmitter and receiver: it works without
    // CTRL.TX and CTRL.RX and what the transmitter sends does not reach the
    // TX line.
    void test_line_loopback_bypass() {
        ASSERT_EQ(uart_clk.get_hz(), 100 * MHz);
        ASSERT_TRUE(write_reg(find_reg(INTR_ENABLE), INTR_RX_WATERMARK));
        ASSERT_TRUE(write_reg(find_reg(CTRL), tx_nco << 16 | CTRL_LLPBK));

        received.clear();
        send_chars("abc");
        EXPECT_EQ(received, "abc")
            << "wrong characters returned in line loopback with TX and RX "
               "disabled";
        expect_rx_empty("after line loopback with TX and RX disabled");

        ASSERT_TRUE(write_reg(find_reg(CTRL), loopback_ctrl | CTRL_LLPBK));
        received.clear();
        write_wdata("xyz");
        wait(tx_time(3));
        EXPECT_EQ(received, "")
            << "characters written to WDATA left the uart in line loopback";
        EXPECT_EQ(read_tx_level(), 0u)
            << "FIFO_STATUS.TXLVL is not zero after sending in line "
               "loopback";
    }
};

TEST(serial, opentitan) {
    opentitan_test test("test");
    sc_core::sc_start();
}
