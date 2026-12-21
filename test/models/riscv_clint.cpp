/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "testing.h"

class clint_stim : public test_base
{
public:
    tlm_initiator_socket out;

    gpio_target_socket irq_sw_0;
    gpio_target_socket irq_sw_1;

    gpio_target_socket irq_timer_0;
    gpio_target_socket irq_timer_1;

    riscv::clint clint;

    clint_stim(const sc_module_name& nm):
        test_base(nm),
        out("out"),
        irq_sw_0("irq_sw_0"),
        irq_sw_1("irq_sw_1"),
        irq_timer_0("irq_timer_0"),
        irq_timer_1("irq_timer_1"),
        clint("clint") {
        clk.bind(clint.clk);
        rst.bind(clint.rst);
        out.bind(clint.in);

        clint.irq_sw[0].bind(irq_sw_0);
        clint.irq_sw[1].bind(irq_sw_1);

        clint.irq_timer[0].bind(irq_timer_0);
        clint.irq_timer[1].bind(irq_timer_1);

        add_test("strings", &clint_stim::test_strings);
        add_test("reset", &clint_stim::test_reset);
        add_test("timer", &clint_stim::test_timer);
        add_test("mtime", &clint_stim::test_mtime);
        add_test("swi", &clint_stim::test_swi);
        add_test("irq_reset", &clint_stim::test_irq_reset);
    }

    void test_strings() {
        EXPECT_STREQ(clint.kind(), "vcml::riscv::clint");
        EXPECT_STREQ(clint.version(), VCML_VERSION_STRING);
    }

    void test_reset() {
        ASSERT_FALSE(irq_sw_0.read()) << "IRQ_SW_0 not reset";
        ASSERT_FALSE(irq_sw_1.read()) << "IRQ_SW_1 not reset";
        ASSERT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 not reset";
        ASSERT_FALSE(irq_timer_1.read()) << "IRQ_TIMER_1 not reset";
    }

    void test_timer() {
        // test that time register counts correctly
        u64 mtime;
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        ASSERT_EQ(mtime, 0) << "mtime not reset";
        u64 cycles = 123;
        wait(clock_cycles(cycles));
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        ASSERT_EQ(mtime, cycles) << "mtime not counting";

        // trigger IRQ_TIMER0 at t + d and IRQ_TIMER1 at t + 2d
        u64 d = 456, mtimecmp0, mtimecmp1;
        ASSERT_OK(out.writew(0x4000, mtime + d)) << "cannot write mtimecmp0";
        ASSERT_OK(out.writew(0x4008, mtime + 2 * d))
            << "cannot write mtimecmp1";
        ASSERT_OK(out.readw(0x4000, mtimecmp0)) << "cannot read mtimecmp0";
        ASSERT_OK(out.readw(0x4008, mtimecmp1)) << "cannot read mtimecmp1";
        ASSERT_EQ(mtimecmp0, mtime + d) << "mtimecmp0 holds wrong value";
        ASSERT_EQ(mtimecmp1, mtime + 2 * d) << "mtimecmp1 holds wrong value";
        ASSERT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 triggered early";
        ASSERT_FALSE(irq_timer_1.read()) << "IRQ_TIMER_1 triggered early";
        wait(clock_cycles(d));
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irq_timer_0.read()) << "IRQ_TIMER_0 not triggered";
        ASSERT_FALSE(irq_timer_1.read()) << "IRQ_TIMER_1 triggered early";
        wait(clock_cycles(d));
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irq_timer_0.read()) << "IRQ_TIMER_0 not triggered";
        ASSERT_TRUE(irq_timer_1.read()) << "IRQ_TIMER_1 not triggered";

        // clear IRQ_TIMER0 and IRQ_TIMER1
        ASSERT_OK(out.writew(0x4000, ~0ul)) << "cannot write mtimecmp0";
        ASSERT_OK(out.writew(0x4008, ~0ul)) << "cannot write mtimecmp1";
        wait(SC_ZERO_TIME);
        ASSERT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 not cleared";
        ASSERT_FALSE(irq_timer_1.read()) << "IRQ_TIMER_1 not cleared";

        // schedule IRQ_TIMER0/1 in the past
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        ASSERT_OK(out.writew(0x4000, mtime - 1)) << "cannot write mtimecmp0";
        ASSERT_OK(out.writew(0x4008, mtime - 1)) << "cannot write mtimecmp1";
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irq_timer_0.read()) << "IRQ_TIMER_0 not triggered";
        ASSERT_TRUE(irq_timer_1.read()) << "IRQ_TIMER_1 not triggered";
    }

    void test_mtime() {
        // test that mtime can be written and continues counting
        u64 mtime;
        ASSERT_OK(out.writew(0xbff8, 0x1000ul)) << "cannot write mtime";
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        EXPECT_EQ(mtime, 0x1000) << "mtime holds wrong value";
        wait(clock_cycles(100));
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        EXPECT_EQ(mtime, 0x1000 + 100) << "mtime not counting after write";

        // test that the timer irq follows a write to mtime
        ASSERT_OK(out.writew(0x4000, 0x2000ul)) << "cannot write mtimecmp0";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 triggered early";
        ASSERT_OK(out.writew(0xbff8, 0x2000ul - 10)) << "cannot write mtime";
        wait(clock_cycles(9));
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 triggered early";
        wait(clock_cycles(1));
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irq_timer_0.read()) << "IRQ_TIMER_0 not triggered";
        ASSERT_OK(out.writew(0xbff8, 0ul)) << "cannot write mtime";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irq_timer_0.read()) << "IRQ_TIMER_0 not cleared";
        ASSERT_OK(out.writew(0x4000, ~0ul)) << "cannot write mtimecmp0";

        // test that mtime continues counting after it has been set back
        wait(clock_cycles(20));
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        EXPECT_EQ(mtime, 20) << "mtime not counting after being set back";

        // test that mtime can be written in two halves
        ASSERT_OK(out.writew(0xbff8, 5u)) << "cannot write mtime low";
        ASSERT_OK(out.writew(0xbffc, 7u)) << "cannot write mtime high";
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        EXPECT_EQ(mtime, 0x700000005) << "mtime holds wrong value";

        // test that a reset restarts mtime from zero
        clint.reset();
        ASSERT_OK(out.readw(0xbff8, mtime)) << "cannot read mtime";
        EXPECT_EQ(mtime, 0) << "mtime not reset";
    }

    void test_swi() {
        // test software generated interrupts
        u32 msip = ~0u;
        ASSERT_OK(out.writew(0x4, msip)) << "cannot write msip1";
        wait(SC_ZERO_TIME);
        ASSERT_OK(out.readw(0x4, msip)) << "cannot read msip1";
        ASSERT_EQ(msip, 1u) << "msip0 holds illegal value";
        ASSERT_FALSE(irq_sw_0.read()) << "IRQ_TIMER_0 triggered";
        ASSERT_TRUE(irq_sw_1.read()) << "IRQ_TIMER_1 not triggered";
        ASSERT_OK(out.writew(0x4, 0u)) << "cannot write msip1";
        wait(SC_ZERO_TIME);
        ASSERT_FALSE(irq_sw_1.read()) << "IRQ_TIMER_1 not cleared";
    }

    void test_irq_reset() {
        ASSERT_OK(out.writew(0x4, 1u));
        ASSERT_OK(out.writew(0x4000, 0ul));
        ASSERT_OK(out.writew(0x4008, 100ul));
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irq_sw_1.read());
        ASSERT_TRUE(irq_timer_0.read());
        ASSERT_FALSE(irq_timer_1.read());

        clint.reset();
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irq_sw_1.read());
        EXPECT_FALSE(irq_timer_0.read());
        EXPECT_FALSE(irq_timer_1.read());

        wait(clock_cycles(200));
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irq_timer_0.read());
        EXPECT_FALSE(irq_timer_1.read());
    }
};

TEST(clint, clint) {
    clint_stim stim("stim");
    sc_core::sc_start();
}
