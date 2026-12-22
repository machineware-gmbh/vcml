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

    gpio_target_socket tx_watermark_irq;
    gpio_target_socket rx_watermark_irq;
    gpio_target_socket tx_empty_irq;
    gpio_target_socket tx_done_irq;
    gpio_target_socket rx_overflow_irq;
    gpio_target_socket rx_frame_err_irq;
    gpio_target_socket rx_break_err_irq;
    gpio_target_socket rx_timeout_irq;
    gpio_target_socket rx_parity_irq;

    serial_initiator_socket serial_tx;
    serial_target_socket serial_rx;

    serial::opentitan uart;

    opentitan_test(const sc_module_name& nm):
        test_base(nm),
        serial_host(),
        out("out"),
        reset_out("reset_out"),
        tx_watermark_irq("tx_watermark_irq"),
        rx_watermark_irq("rx_watermark_irq"),
        tx_empty_irq("tx_empty_irq"),
        tx_done_irq("tx_done_irq"),
        rx_overflow_irq("rx_overflow_irq"),
        rx_frame_err_irq("rx_frame_err_irq"),
        rx_break_err_irq("rx_break_err_irq"),
        rx_timeout_irq("rx_timeout_irq"),
        rx_parity_irq("rx_parity_irq"),
        serial_tx("serial_tx"),
        serial_rx("serial_rx"),
        uart("uart") {
        out.bind(uart.in);
        rst.bind(uart.rst);
        clk.bind(uart.clk);
        reset_out.bind(uart.rst);

        uart.tx_watermark_irq.bind(tx_watermark_irq);
        uart.rx_watermark_irq.bind(rx_watermark_irq);
        uart.tx_empty_irq.bind(tx_empty_irq);
        uart.tx_done_irq.bind(tx_done_irq);
        uart.rx_overflow_irq.bind(rx_overflow_irq);
        uart.rx_frame_err_irq.bind(rx_frame_err_irq);
        uart.rx_break_err_irq.bind(rx_break_err_irq);
        uart.rx_timeout_irq.bind(rx_timeout_irq);
        uart.rx_parity_irq.bind(rx_parity_irq);

        uart.serial_rx.bind(serial_tx);
        uart.serial_tx.bind(serial_rx);

        add_test("reset_values", &opentitan_test::test_reset_values);
        add_test("read_only", &opentitan_test::test_read_only);
        add_test("reserved", &opentitan_test::test_reserved);
        add_test("intr_state_rw1c", &opentitan_test::test_intr_state_rw1c);
        add_test("intr_enable", &opentitan_test::test_intr_enable);
    }

    virtual void serial_receive(u8 data) override {
        log_debug("received 0x%02hhx from uart", data);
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
};

TEST(serial, opentitan) {
    opentitan_test test("test");
    sc_core::sc_start();
}
