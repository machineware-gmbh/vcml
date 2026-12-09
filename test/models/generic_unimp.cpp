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

class unimp_test : public test_base
{
public:
    generic::unimp unimp;
    tlm_initiator_socket out;

    unimp_test(const sc_module_name& nm):
        test_base(nm), unimp("unimp"), out("out") {
        out.bind(unimp.in);
        rst.bind(unimp.rst);
        clk.bind(unimp.clk);

        add_test("strings", &unimp_test::test_strings);
        add_test("read", &unimp_test::test_read);
        add_test("write", &unimp_test::test_write);
        add_test("debug", &unimp_test::test_debug);
        add_test("reset", &unimp_test::test_reset);
    }

    void test_strings() {
        EXPECT_STREQ(unimp.kind(), "vcml::generic::unimp");
        EXPECT_STREQ(unimp.version(), VCML_VERSION_STRING);
    }

    void test_read() {
        mock_publisher pub(LOG_WARN, LOG_DEBUG);
        unimp.loglvl = LOG_DEBUG;

        // first read from an address warns, later ones only log debug
        u32 data = 0xffffffff;
        pub.expect(LOG_WARN, "unimplemented read from 0x10");
        EXPECT_OK(out.readw(0x10, data));
        EXPECT_EQ(data, 0);

        data = 0xffffffff;
        pub.expect(LOG_DEBUG, "unimplemented read from 0x10");
        EXPECT_OK(out.readw(0x10, data));
        EXPECT_EQ(data, 0);

        u8 byte = 0xff;
        pub.expect(LOG_WARN, "unimplemented read from 0x20");
        EXPECT_OK(out.readw(0x20, byte));
        EXPECT_EQ(byte, 0);

        unimp.loglvl = LOG_INFO;
    }

    void test_write() {
        mock_publisher pub(LOG_WARN, LOG_DEBUG);
        unimp.loglvl = LOG_DEBUG;

        // first write to an address warns, later ones only log debug
        const u8 data[4] = { 0x78, 0x56, 0x34, 0x12 };
        pub.expect(LOG_WARN, "unimplemented write of [78 56 34 12] to 0x30");
        EXPECT_OK(out.write(0x30, data, sizeof(data)));

        const u8 byte = 0x0a;
        pub.expect(LOG_DEBUG, "unimplemented write of [0a] to 0x30");
        EXPECT_OK(out.write(0x30, &byte, sizeof(byte)));

        // reads and writes are tracked separately
        u32 val = 0xffffffff;
        pub.expect(LOG_WARN, "unimplemented read from 0x30");
        EXPECT_OK(out.readw(0x30, val));
        EXPECT_EQ(val, 0);

        const u8 big[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 0xff };
        pub.expect(LOG_WARN,
                   "unimplemented write of "
                   "[00 01 02 03 04 05 06 07 08 ff] to 0x50");
        EXPECT_OK(out.write(0x50, big, sizeof(big)));

        unimp.loglvl = LOG_INFO;
    }

    void test_debug() {
        mock_publisher pub(LOG_WARN, LOG_DEBUG);
        unimp.loglvl = LOG_DEBUG;

        // debug accesses succeed silently and do not count as seen
        u32 data = 0xffffffff;
        EXPECT_OK(out.readw(0x60, data, SBI_DEBUG));
        EXPECT_EQ(data, 0);
        EXPECT_OK(out.writew(0x60, data, SBI_DEBUG));

        pub.expect(LOG_WARN, "unimplemented read from 0x60");
        EXPECT_OK(out.readw(0x60, data));
        pub.expect(LOG_WARN, "unimplemented write of [00 00 00 00] to 0x60");
        EXPECT_OK(out.writew(0x60, data));

        unimp.loglvl = LOG_INFO;
    }

    void test_reset() {
        mock_publisher pub(LOG_WARN, LOG_DEBUG);

        // debug messages are hidden with the default log level
        u32 data = 0;
        pub.expect(LOG_WARN, "unimplemented read from 0x70");
        pub.expect(LOG_WARN, "unimplemented write of [00 00 00 00] to 0x70");
        EXPECT_OK(out.readw(0x70, data));
        EXPECT_OK(out.readw(0x70, data));
        EXPECT_OK(out.writew(0x70, data));
        EXPECT_OK(out.writew(0x70, data));
        ::testing::Mock::VerifyAndClearExpectations(&pub);

        // a reset makes the model warn again
        unimp.reset();
        pub.expect(LOG_WARN, "unimplemented read from 0x70");
        pub.expect(LOG_WARN, "unimplemented write of [00 00 00 00] to 0x70");
        EXPECT_OK(out.readw(0x70, data));
        EXPECT_OK(out.writew(0x70, data));
    }
};

TEST(generic, unimp) {
    unimp_test test("test");
    sc_core::sc_start();
}
