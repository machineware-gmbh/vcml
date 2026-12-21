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

class plic_stim : public test_base
{
public:
    tlm_initiator_socket out;

    gpio_target_socket irqt1;
    gpio_target_socket irqt2;

    gpio_initiator_socket irqs1;
    gpio_initiator_socket irqs2;
    gpio_initiator_socket irqs3;
    gpio_initiator_socket irqs33;

    size_t irqt1_edges;

    riscv::plic plic;

    tlm_initiator_socket out_narrow;
    gpio_target_socket irqt_narrow;
    gpio_initiator_socket irqs1_narrow;
    gpio_initiator_socket irqs2_narrow;

    riscv::plic plic_narrow;

    plic_stim(const sc_module_name& nm):
        test_base(nm),
        out("out"),
        irqt1("irqt1"),
        irqt2("irqt2"),
        irqs1("irqs1"),
        irqs2("irqs2"),
        irqs3("irqs3"),
        irqs33("irqs33"),
        irqt1_edges(),
        plic("PLIC"),
        out_narrow("out_narrow"),
        irqt_narrow("irqt_narrow"),
        irqs1_narrow("irqs1_narrow"),
        irqs2_narrow("irqs2_narrow"),
        plic_narrow("PLIC_NARROW") {
        clk.bind(plic.clk);
        rst.bind(plic.rst);

        out.bind(plic.in);

        plic.irqt[1].bind(irqt1);
        plic.irqt[2].bind(irqt2);

        irqs1.bind(plic.irqs[1]);
        irqs2.bind(plic.irqs[2]);
        irqs3.bind(plic.irqs[3]);
        irqs33.bind(plic.irqs[33]);

        clk.bind(plic_narrow.clk);
        rst.bind(plic_narrow.rst);

        out_narrow.bind(plic_narrow.in);

        plic_narrow.irqt[0].bind(irqt_narrow);

        irqs1_narrow.bind(plic_narrow.irqs[1]);
        irqs2_narrow.bind(plic_narrow.irqs[2]);

        add_test("strings", &plic_stim::test_strings);
        add_test("reset", &plic_stim::test_reset);
        add_test("claim", &plic_stim::test_claim);
        add_test("glitch", &plic_stim::test_glitch);
        add_test("pending", &plic_stim::test_pending);
        add_test("edge", &plic_stim::test_edge);
        add_test("priority", &plic_stim::test_priority);
        add_test("irq_reset", &plic_stim::test_irq_reset);
    }

    virtual void gpio_notify(const gpio_target_socket& socket,
                             bool state) override {
        if (&socket == &irqt1)
            irqt1_edges++;
    }

    void enable_irqs() {
        EXPECT_OK(out.writew(0x201000, 0u));
        EXPECT_OK(out.writew(0x202000, 0u));
        EXPECT_OK(out.writew(0x000004, 1u));
        EXPECT_OK(out.writew(0x000008, 1u));
        EXPECT_OK(out.writew(0x002080, 6u));
        EXPECT_OK(out.writew(0x002100, 6u));
        wait(SC_ZERO_TIME);
    }

    void test_strings() {
        EXPECT_STREQ(plic.kind(), "vcml::riscv::plic");
        EXPECT_STREQ(plic.version(), VCML_VERSION_STRING);
    }

    void test_reset() {
        // test that interrupts are reset
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not reset";
        EXPECT_FALSE(irqt2.read()) << "irqt2 not reset";
        EXPECT_FALSE(irqs1.read()) << "irqs1 not reset";
        EXPECT_FALSE(irqs2.read()) << "irqs2 not reset";
    }

    void test_claim() {
        // test that interrupts are disabled
        irqs1.write(true);
        irqs2.write(true);
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not disabled";
        EXPECT_FALSE(irqt2.read()) << "irqt2 not disabled";

        // test that irq propagation works
        EXPECT_OK(out.writew(0x201000, 0u)); // context 1 threshold
        EXPECT_OK(out.writew(0x202000, 0u)); // context 2 threshold
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 received though disabled";
        EXPECT_FALSE(irqt2.read()) << "irqt2 received though disabled";

        EXPECT_OK(out.writew(0x000004, 1u)); // irq 1 priority
        EXPECT_OK(out.writew(0x000008, 1u)); // irq 2 priority
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 received though disabled";
        EXPECT_FALSE(irqt2.read()) << "irqt2 received though disabled";

        EXPECT_OK(out.writew(0x002080, 6u)); // enable irq1+2 on ctx 1
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irqt1.read()) << "irqt1 not received";
        EXPECT_FALSE(irqt2.read()) << "irqt2 received though disabled";

        EXPECT_OK(out.writew(0x002100, 6u)); // enable irq1+2 on ctx 2
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irqt1.read()) << "irqt1 not received";
        EXPECT_TRUE(irqt2.read()) << "irqt2 not received";

        // test that claiming works
        vcml::u32 claim1, claim2;
        EXPECT_OK(out.readw(0x201004, claim1)) << "cannot read CTX1_CLAIM";
        EXPECT_OK(out.readw(0x202004, claim2)) << "cannot read CTX2_CLAIM";
        EXPECT_EQ(claim1, 1) << "irqs1 should have been claimed";
        EXPECT_EQ(claim2, 2) << "irqs2 should have been claimed";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not reset";
        EXPECT_FALSE(irqt2.read()) << "irqt2 not reset";

        // test that completing works
        irqs1.write(false);
        wait(SC_ZERO_TIME);
        EXPECT_OK(out.writew(0x201004, claim1))
            << "cannot write CTX1_COMPLETE";
        EXPECT_OK(out.writew(0x202004, claim2))
            << "cannot write CTX2_COMPLETE";
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irqt1.read()) << "irqt1 should be active due to irqs2";
        EXPECT_TRUE(irqt2.read()) << "irqt2 should be active due to irqs2";
        irqs2.write(false);
        wait(SC_ZERO_TIME);
        EXPECT_OK(out.writew(0x202004, claim2))
            << "cannot write CTX2_COMPLETE";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not disabled";
        EXPECT_FALSE(irqt2.read()) << "irqt2 not disabled";
    }

    void test_glitch() {
        enable_irqs();

        // test that re-evaluating does not toggle an already active line
        irqs1.write(true);
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irqt1.read()) << "irqt1 not received";

        irqt1_edges = 0;
        EXPECT_OK(out.writew(0x000008, 1u)); // irq 2 priority, irq 2 is low
        wait(SC_ZERO_TIME);
        EXPECT_EQ(irqt1_edges, 0) << "irqt1 glitched while irqs1 stayed high";
        EXPECT_TRUE(irqt1.read()) << "irqt1 lost";

        irqs1.write(false);
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not disabled";
    }

    void test_irq_reset() {
        enable_irqs();

        irqs1.write(true);
        wait(SC_ZERO_TIME);
        ASSERT_TRUE(irqt1.read());
        ASSERT_TRUE(irqt2.read());

        plic.reset();
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read());
        EXPECT_FALSE(irqt2.read());

        irqs1.write(false);
        wait(SC_ZERO_TIME);
    }

    void test_pending() {
        enable_irqs();

        // test that nothing is reported while no irq is pending
        vcml::u32 pending;
        EXPECT_OK(out.readw(0x001000, pending)) << "cannot read PENDING0";
        EXPECT_EQ(pending, 0) << "irqs reported though none are pending";
        EXPECT_OK(out.readw(0x001004, pending)) << "cannot read PENDING1";
        EXPECT_EQ(pending, 0) << "irqs reported though none are pending";

        // test that pending reports an irq above 31 against its own claim
        EXPECT_OK(out.writew(0x000084, 1u)); // irq 33 priority
        EXPECT_OK(out.writew(0x002084, 2u)); // enable irq 33 on ctx 1

        irqs1.write(true);
        irqs33.write(true);
        wait(SC_ZERO_TIME);

        EXPECT_OK(out.readw(0x001000, pending)) << "cannot read PENDING0";
        EXPECT_EQ(pending, bit(1)) << "only irqs1 should be pending";
        EXPECT_OK(out.readw(0x001004, pending)) << "cannot read PENDING1";
        EXPECT_EQ(pending, bit(1)) << "only irqs33 should be pending";

        u32 claim;
        EXPECT_OK(out.readw(0x201004, claim)) << "cannot read CTX1_CLAIM";
        EXPECT_EQ(claim, 1) << "irqs1 should have been claimed";

        EXPECT_OK(out.readw(0x001000, pending)) << "cannot read PENDING0";
        EXPECT_EQ(pending, 0) << "irqs1 still pending though claimed";
        EXPECT_OK(out.readw(0x001004, pending)) << "cannot read PENDING1";
        EXPECT_EQ(pending, bit(1)) << "irqs33 masked by the claim of irq 1";

        EXPECT_OK(out.writew(0x201004, claim)) << "cannot write CTX1_COMPLETE";
        irqs1.write(false);
        irqs33.write(false);
        wait(SC_ZERO_TIME);
    }

    void test_edge() {
        enable_irqs();

        u32 claim;

        // test that an edge-triggered source latches a pulse until claimed
        EXPECT_OK(out.writew(0x00000c, 1u)); // irq 3 priority
        EXPECT_OK(out.writew(0x002080, 8u)); // enable only irq 3 on ctx 1
        irqs3.write(true);
        irqs3.write(false);
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irqt1.read()) << "irqs3 pulse not latched";

        EXPECT_OK(out.readw(0x201004, claim)) << "cannot read CTX1_CLAIM";
        EXPECT_EQ(claim, 3) << "irqs3 pulse should have been claimed";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqt1 not reset";

        EXPECT_OK(out.writew(0x201004, claim)) << "cannot write CTX1_COMPLETE";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt1.read()) << "irqs3 pending again after complete";
    }

    void test_priority() {
        u32 val;

        // test that all priority bits are implemented by default
        EXPECT_OK(out.writew(0x000004, ~0u)); // irq 1 priority
        EXPECT_OK(out.readw(0x000004, val));
        EXPECT_EQ(val, ~0u) << "irq 1 priority truncated";
        EXPECT_OK(out.writew(0x201000, ~0u)); // context 1 threshold
        EXPECT_OK(out.readw(0x201000, val));
        EXPECT_EQ(val, ~0u) << "context 1 threshold truncated";

        // test that priority_bits limits priorities and thresholds
        EXPECT_OK(out_narrow.writew(0x000004, ~0u)); // irq 1 priority
        EXPECT_OK(out_narrow.readw(0x000004, val));
        EXPECT_EQ(val, 7) << "irq 1 priority not truncated to 3 bits";
        EXPECT_OK(out_narrow.writew(0x200000, ~0u)); // context 0 threshold
        EXPECT_OK(out_narrow.readw(0x200000, val));
        EXPECT_EQ(val, 7) << "context 0 threshold not truncated to 3 bits";

        // test that arbitration uses the truncated priorities
        EXPECT_OK(out_narrow.writew(0x200000, 0u));  // context 0 threshold
        EXPECT_OK(out_narrow.writew(0x000004, 5u));  // irq 1 priority
        EXPECT_OK(out_narrow.writew(0x000008, 10u)); // irq 2 priority
        EXPECT_OK(out_narrow.readw(0x000008, val));
        EXPECT_EQ(val, 2) << "irq 2 priority not truncated to 3 bits";
        EXPECT_OK(out_narrow.writew(0x002000, 6u)); // enable irq1+2 on ctx 0

        irqs1_narrow.write(true);
        irqs2_narrow.write(true);
        wait(SC_ZERO_TIME);
        EXPECT_TRUE(irqt_narrow.read()) << "irqt not received";

        u32 claim1, claim2;
        EXPECT_OK(out_narrow.readw(0x200004, claim1)) << "cannot read CLAIM";
        EXPECT_OK(out_narrow.readw(0x200004, claim2)) << "cannot read CLAIM";
        EXPECT_EQ(claim1, 1) << "irqs1 should have been claimed first";
        EXPECT_EQ(claim2, 2) << "irqs2 should have been claimed second";

        irqs1_narrow.write(false);
        irqs2_narrow.write(false);
        wait(SC_ZERO_TIME);
        EXPECT_OK(out_narrow.writew(0x200004, claim1)) << "cannot complete";
        EXPECT_OK(out_narrow.writew(0x200004, claim2)) << "cannot complete";
        wait(SC_ZERO_TIME);
        EXPECT_FALSE(irqt_narrow.read()) << "irqt not cleared";
    }
};

TEST(plic, plic) {
    vcml::broker broker("test");
    broker.define("STIM.PLIC.edge_irqs", "3");
    broker.define("STIM.PLIC_NARROW.priority_bits", "3");

    plic_stim stim("STIM");
    sc_core::sc_start();
}
