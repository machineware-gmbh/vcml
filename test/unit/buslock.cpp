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

class buslock_test : public test_base
{
public:
    tlm_initiator_socket out_a;
    tlm_initiator_socket out_b;
    tlm_initiator_socket out_c;
    generic::bus bus;
    generic::memory mem;

    buslock_test(const sc_module_name& nm):
        test_base(nm),
        out_a("out_a"),
        out_b("out_b"),
        out_c("out_c"),
        bus("bus"),
        mem("mem", 0x1000) {
        out_a.set_cpuid(1);
        out_b.set_cpuid(2);
        out_c.set_cpuid(3);

        bus.bind(out_a);
        bus.bind(out_b);
        bus.bind(out_c);
        bus.bind(mem.in, 0, mem.size - 1);

        clk.bind(bus.clk);
        clk.bind(mem.clk);
        rst.bind(bus.rst);
        rst.bind(mem.rst);

        add_test("lock", &buslock_test::test_lock);
    }

    u32 read_mem(u64 addr = 0) {
        u32 val = 0;
        memcpy(&val, &mem[addr], sizeof(val));
        return val;
    }

    void test_lock() {
        sc_time b_done = SC_ZERO_TIME;
        sc_time c_done = SC_ZERO_TIME;

        // b first gets a dmi pointer to the memory and then tries to write
        // to it at 2ns while a holds the bus lock from 1ns to 10ns
        sc_core::sc_spawn([&]() {
            u32 data = 0;
            ASSERT_OK(out_b.readw(0, data));
            ASSERT_TRUE(out_b.lookup_dmi_ptr(0, 4, VCML_ACCESS_WRITE));
            wait(2, SC_NS);
            ASSERT_OK(out_b.writew<u32>(0, 0xbb));
            b_done = sc_time_stamp();
        });

        // c also waits for the lock, even though it accesses another address
        sc_core::sc_spawn([&]() {
            wait(3, SC_NS);
            ASSERT_OK(out_c.writew<u32>(4, 0xcc, SBI_NODMI));
            c_done = sc_time_stamp();
        });

        u32 data = 0;
        wait(1, SC_NS);
        ASSERT_OK(out_a.readw(0, data, SBI_LOCK | SBI_NODMI));
        EXPECT_FALSE(out_b.lookup_dmi_ptr(0, 4, VCML_ACCESS_WRITE))
            << "locking did not invalidate dmi";

        // the lock owner must not queue up behind the waiting b and c
        wait(4, SC_NS);
        ASSERT_OK(out_a.readw(0, data, SBI_LOCK | SBI_NODMI));
        EXPECT_EQ(sc_time_stamp(), sc_time(5, SC_NS)) << "lock owner blocked";

        wait(5, SC_NS);
        EXPECT_EQ(b_done, SC_ZERO_TIME) << "b was not blocked by the lock";
        EXPECT_EQ(c_done, SC_ZERO_TIME) << "c was not blocked by the lock";
        EXPECT_EQ(read_mem(0), 0u);
        EXPECT_EQ(read_mem(4), 0u);

        // this write from a releases the bus lock
        ASSERT_OK(out_a.writew<u32>(0, 0xaa, SBI_NODMI));
        wait(1, SC_NS);
        EXPECT_EQ(b_done, sc_time(10, SC_NS)) << "b did not resume on unlock";
        EXPECT_EQ(c_done, sc_time(10, SC_NS)) << "c did not resume on unlock";
        EXPECT_EQ(read_mem(0), 0xbbu);
        EXPECT_EQ(read_mem(4), 0xccu);
    }
};

TEST(tlm, buslock) {
    buslock_test test("test");
    sc_core::sc_start();
}
