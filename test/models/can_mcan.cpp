/******************************************************************************
 *                                                                            *
 * Copyright (C) 2024 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "testing.h"

enum m_can_addr : u64 {
    REG_CREL = 0x00,
    REG_ENDN = 0x04,
    REG_CUST = 0x08,
    REG_DBTP = 0x0c,
    REG_TEST = 0x10,
    REG_RWD = 0x14,
    REG_CCCR = 0x18,
    REG_NBTP = 0x1c,
    REG_TSCC = 0x20,
    REG_TSCV = 0x24,
    REG_TOCC = 0x28,
    REG_TOCV = 0x2c,
    REG_ECR = 0x40,
    REG_PSR = 0x44,
    REG_TDCR = 0x48,
    REG_IR = 0x50,
    REG_IE = 0x54,
    REG_ILS = 0x58,
    REG_ILE = 0x5c,
    REG_GFC = 0x80,
    REG_SIDFC = 0x84,
    REG_XIDFC = 0x88,
    REG_XIDAM = 0x90,
    REG_HPMS = 0x94,
    REG_NDAT1 = 0x98,
    REG_NDAT2 = 0x9c,
    REG_RXF0C = 0xa0,
    REG_RXF0S = 0xa4,
    REG_RXF0A = 0xa8,
    REG_RXBC = 0xac,
    REG_RXF1C = 0xb0,
    REG_RXF1S = 0xb4,
    REG_RXF1A = 0xb8,
    REG_RXESC = 0xbc,
    REG_TXBC = 0xc0,
    REG_TXFQS = 0xc4,
    REG_TXESC = 0xc8,
    REG_TXBRP = 0xcc,
    REG_TXBAR = 0xd0,
    REG_TXBCR = 0xd4,
    REG_TXBTO = 0xd8,
    REG_TXBCF = 0xdc,
    REG_TXBTIE = 0xe0,
    REG_TXBCIE = 0xe4,
    REG_TXEFC = 0xf0,
    REG_TXEFS = 0xf4,
    REG_TXEFA = 0xf8,
};

enum cccr_bits : u32 {
    CCCR_INIT = bit(0),
    CCCR_CCE = bit(1),
    CCCR_ASM = bit(2),
    CCCR_CSA = bit(3),
    CCCR_CSR = bit(4),
    CCCR_MON = bit(5),
    CCCR_DAR = bit(6),
    CCCR_TEST = bit(7),
    CCCR_FDOE = bit(8),
    CCCR_BRSE = bit(9),
    CCCR_UTSU = bit(10),
    CCCR_WMM = bit(11),
    CCCR_TXP = bit(14),
};

enum test_bits : u32 {
    TEST_LBCK = bit(4),
    TEST_RX = bit(7),
    TEST_PVAL = bit(13),
    TEST_SVAL = bit(21),
};

enum psr_bits : u32 {
    PSR_EP = bit(5),
    PSR_EW = bit(6),
    PSR_BO = bit(7),
    PSR_RESI = bit(11),
    PSR_RBRS = bit(12),
    PSR_RFDF = bit(13),
};

typedef field<0, 3, u32> PSR_LEC;
typedef field<3, 2, u32> PSR_ACT;
typedef field<8, 3, u32> PSR_DLEC;
typedef field<16, 7, u32> PSR_TDCV;

typedef field<0, 8, u32> ECR_TEC;
typedef field<8, 7, u32> ECR_REC;
typedef field<16, 8, u32> ECR_CEL;

enum ecr_bits : u32 {
    ECR_RP = bit(15),
};

enum ir_bits : u32 {
    IR_RF0N = bit(0),
    IR_RF0W = bit(1),
    IR_RF0F = bit(2),
    IR_RF0L = bit(3),
    IR_RF1N = bit(4),
    IR_RF1W = bit(5),
    IR_RF1F = bit(6),
    IR_RF1L = bit(7),
    IR_HPM = bit(8),
    IR_TC = bit(9),
    IR_TCF = bit(10),
    IR_TFE = bit(11),
    IR_TEFN = bit(12),
    IR_TEFW = bit(13),
    IR_TEFF = bit(14),
    IR_TEFL = bit(15),
    IR_TSW = bit(16),
    IR_MRAF = bit(17),
    IR_TOO = bit(18),
    IR_DRX = bit(19),
    IR_ELO = bit(22),
    IR_EP = bit(23),
    IR_EW = bit(24),
    IR_BO = bit(25),
    IR_PEA = bit(27),
    IR_PED = bit(28),
    IR_ARA = bit(29),
    IR_ALL = bitmask(30),
};

typedef field<16, 7, u32> RXFC_FS;
typedef field<24, 7, u32> RXFC_FWM;

enum rxfc_bits : u32 {
    RXFC_FOM = bit(31),
};

typedef field<0, 7, u32> RXFS_FFL;
typedef field<8, 6, u32> RXFS_FGI;
typedef field<16, 6, u32> RXFS_FPI;
typedef field<30, 2, u32> RXF1S_DMS;

enum rxfs_bits : u32 {
    RXFS_FF = bit(24),
    RXFS_RFL = bit(25),
};

typedef field<16, 6, u32> TXBC_NDTB;
typedef field<24, 6, u32> TXBC_TFQS;

enum txbc_bits : u32 {
    TXBC_TFQM = bit(30),
};

typedef field<0, 6, u32> TXFQS_TFFL;
typedef field<8, 5, u32> TXFQS_TFGI;
typedef field<16, 5, u32> TXFQS_TFQPI;

enum txfqs_bits : u32 {
    TXFQS_TFQF = bit(21),
};

typedef field<16, 6, u32> TXEFC_EFS;
typedef field<24, 6, u32> TXEFC_EFWM;

typedef field<0, 6, u32> TXEFS_EFFL;
typedef field<8, 5, u32> TXEFS_EFGI;
typedef field<16, 5, u32> TXEFS_EFPI;

enum txefs_bits : u32 {
    TXEFS_EFF = bit(24),
    TXEFS_TEFL = bit(25),
};

typedef field<0, 29, u32> HDR0_ID_XTD;
typedef field<18, 11, u32> HDR0_ID_STD;

enum hdr0_bits : u32 {
    HDR0_RTR = bit(29),
    HDR0_XTD = bit(30),
    HDR0_ESI = bit(31),
};

typedef field<0, 16, u32> HDR1_TS;
typedef field<8, 8, u32> HDR1_MM_HI;
typedef field<16, 4, u32> HDR1_DLC;
typedef field<22, 2, u32> HDR1_ET;
typedef field<24, 8, u32> HDR1_MM;
typedef field<24, 7, u32> HDR1_FIDX;

enum hdr1_bits : u32 {
    HDR1_BRS = bit(20),
    HDR1_FDF = bit(21),
    HDR1_EFC = bit(23),
    HDR1_ANMF = bit(31),
};

// message ram layout used by all tests
constexpr u32 RAM_STD_FILTERS = 0x0000;
constexpr u32 RAM_XTD_FILTERS = 0x0200;
constexpr u32 RAM_RX_FIFO0 = 0x0400;
constexpr u32 RAM_RX_FIFO1 = 0x0800;
constexpr u32 RAM_RX_BUFFERS = 0x0c00;
constexpr u32 RAM_TX_EVENTS = 0x1e00;
constexpr u32 RAM_TX_BUFFERS = 0x2000;
constexpr u32 RAM_UNMAPPED = 0xf000;

constexpr u32 ELEM_SIZE = 8 + 64; // all elements use 64 byte data fields

// bit time is 160ns with the 100MHz test clock and the reset value of NBTP
static sc_time bits(u64 n) {
    return time_from_value(sc_time(160, SC_NS).value() * n);
}

static u32 std_filter(u32 type, u32 fec, u32 id1, u32 id2) {
    return type << 30 | fec << 27 | id1 << 16 | id2;
}

static can_frame make_frame(u32 id, bool eff = false, size_t len = 4,
                            bool fdf = false) {
    can_frame frame{};
    frame.canid = id;
    frame.eff = eff;
    frame.fdf = fdf;
    frame.dlc = len2dlc(len);
    frame.data.resize(len);
    for (size_t i = 0; i < len; i++)
        frame.data[i] = (u8)((0xa0 + i + id) & 0xff);
    return frame;
}

class mock_can : public peripheral, public can_host
{
public:
    can_target_socket can_in;
    can_initiator_socket can_out;

    std::deque<can_frame> frames;
    std::deque<sc_time> times;

    mock_can(const sc_module_name& nm):
        peripheral(nm), can_in("can_in"), can_out("can_out") {}

    virtual void can_receive(const can_target_socket& socket,
                             can_frame& frame) override {
        frames.push_back(frame);
        times.push_back(sc_time_stamp());
    }

    void clear() {
        frames.clear();
        times.clear();
    }
};

class m_can_bench : public test_base
{
public:
    vcml::range addr_m_can;
    vcml::range addr_msgram;

    can::m_can m_can;
    generic::memory msgram;

    generic::bus bus;

    tlm_initiator_socket out;

    mock_can can;

    gpio_target_socket irq0;
    gpio_target_socket irq1;
    gpio_initiator_socket dma_ack;
    clk_initiator_socket can_clk;

    m_can_bench(const sc_module_name& nm):
        test_base(nm),
        addr_m_can(0x0, 0x3fff),
        addr_msgram(0x4000, 0x7fff),
        m_can("m_can", addr_msgram),
        msgram("msgram", addr_msgram.length()),
        bus("bus"),
        out("out"),
        can("mock_can"),
        irq0("irq0"),
        irq1("irq1"),
        dma_ack("dma_ack"),
        can_clk("can_clk") {
        rst.bind(m_can.rst);
        rst.bind(msgram.rst);
        rst.bind(bus.rst);
        rst.bind(can.rst);

        can_clk.bind(m_can.clk);
        can_clk = 100 * MHz;
        clk.bind(msgram.clk);
        clk.bind(bus.clk);
        clk.bind(can.clk);

        bus.bind(m_can.in, addr_m_can);
        bus.bind(m_can.dma);
        bus.bind(msgram.in, addr_msgram);
        bus.bind(out);

        m_can.can_tx.bind(can.can_in);
        can.can_out.bind(m_can.can_rx);

        m_can.irq0.bind(irq0);
        m_can.irq1.bind(irq1);
        dma_ack.bind(m_can.dma_ack); // dma_req is left to be stubbed

        add_test("strings", &m_can_bench::test_strings);
        add_test("reset_values", &m_can_bench::test_reset_values);
        add_test("protection", &m_can_bench::test_protection);
        add_test("reserved", &m_can_bench::test_reserved);
        add_test("irq_lines", &m_can_bench::test_irq_lines);
        add_test("tx", &m_can_bench::test_tx);
        add_test("tx_fd", &m_can_bench::test_tx_fd);
        add_test("tx_fifo", &m_can_bench::test_tx_fifo);
        add_test("tx_queue", &m_can_bench::test_tx_queue);
        add_test("tx_cancel", &m_can_bench::test_tx_cancel);
        add_test("tx_fifo_cancel", &m_can_bench::test_tx_fifo_cancel);
        add_test("tx_dar", &m_can_bench::test_tx_dar);
        add_test("tx_events", &m_can_bench::test_tx_events);
        add_test("tx_pause", &m_can_bench::test_tx_pause);
        add_test("tx_abort", &m_can_bench::test_tx_abort);
        add_test("rx", &m_can_bench::test_rx);
        add_test("rx_fifo", &m_can_bench::test_rx_fifo);
        add_test("rx_filter_std", &m_can_bench::test_rx_filter_std);
        add_test("rx_filter_xtd", &m_can_bench::test_rx_filter_xtd);
        add_test("rx_debug", &m_can_bench::test_rx_debug);
        add_test("timestamp", &m_can_bench::test_timestamp);
        add_test("timeout", &m_can_bench::test_timeout);
        add_test("timeout_fifo", &m_can_bench::test_timeout_fifo);
        add_test("loopback", &m_can_bench::test_loopback);
        add_test("monitor", &m_can_bench::test_monitor);
        add_test("restricted", &m_can_bench::test_restricted);
        add_test("clock_stop", &m_can_bench::test_clock_stop);
        add_test("rx_errors", &m_can_bench::test_rx_errors);
        add_test("tx_errors", &m_can_bench::test_tx_errors);
        add_test("bus_off", &m_can_bench::test_bus_off);
        add_test("ram_failures", &m_can_bench::test_ram_failures);
        add_test("commands", &m_can_bench::test_commands);
    };

    u32 rd(u64 addr) {
        u32 val = 0;
        EXPECT_OK(out.readw(addr, val)) << "read failed at " << addr;
        return val;
    }

    void wr(u64 addr, u64 val) {
        u32 data = (u32)val;
        EXPECT_OK(out.writew(addr, data)) << "write failed at " << addr;
    }

    u32 ram_rd(u32 offset) { return rd(addr_msgram.start + offset); }

    void ram_wr(u32 offset, u32 val) { wr(addr_msgram.start + offset, val); }

    u32 take_ir() {
        u32 val = rd(REG_IR);
        wr(REG_IR, val);
        return val;
    }

    void settle() {
        wait(1, SC_MS);
        can.times.clear();
    }

    // enters configuration mode and sets protected mode bits
    void config(u32 mode = 0) {
        wr(REG_CCCR, CCCR_INIT);
        wr(REG_CCCR, CCCR_INIT | CCCR_CCE);
        if (mode)
            wr(REG_CCCR, CCCR_INIT | CCCR_CCE | mode);
    }

    void start(u32 mode = 0) {
        wr(REG_CCCR, mode);
        EXPECT_EQ(rd(REG_CCCR), mode);
    }

    // default: 4 dedicated tx buffers, 4 element fifos, no filters, so all
    // standard and extended frames end up in rx fifo 0
    void setup(u32 mode = 0) {
        config(mode);
        can.clear();
        wr(REG_RXF0C, RAM_RX_FIFO0 | RXFC_FS::set(4));
        wr(REG_RXF1C, RAM_RX_FIFO1 | RXFC_FS::set(4));
        wr(REG_RXBC, RAM_RX_BUFFERS);
        wr(REG_RXESC, 0x777);
        wr(REG_TXEFC, RAM_TX_EVENTS | TXEFC_EFS::set(4));
        wr(REG_TXBC, RAM_TX_BUFFERS | TXBC_NDTB::set(4));
        wr(REG_TXESC, 7);
        wr(REG_TXBTIE, ~0u);
        wr(REG_TXBCIE, ~0u);
        wr(REG_IE, IR_ALL);
        wr(REG_ILE, 1);
    }

    void setup_and_start(u32 mode = 0) {
        setup(mode);
        start(mode);
        can.clear();
        take_ir();
    }

    void tx_write(u32 idx, const can_frame& frame, u32 t1 = 0) {
        u32 hdr[2] = {};
        if (frame.eff)
            hdr[0] = HDR0_ID_XTD::set(frame.canid) | HDR0_XTD;
        else
            hdr[0] = HDR0_ID_STD::set(frame.canid);
        if (frame.rtr)
            hdr[0] |= HDR0_RTR;
        if (frame.esi)
            hdr[0] |= HDR0_ESI;

        hdr[1] = HDR1_DLC::set(frame.dlc) | t1;
        if (frame.fdf)
            hdr[1] |= HDR1_FDF;
        if (frame.brs)
            hdr[1] |= HDR1_BRS;

        u64 addr = addr_msgram.start + RAM_TX_BUFFERS + idx * ELEM_SIZE;
        EXPECT_OK(out.writew(addr, hdr));
        if (!frame.data.empty()) {
            EXPECT_OK(
                out.write(addr + 8, frame.data.data(), frame.data.size()));
        }
    }

    void tx_send(u32 idx, const can_frame& frame, u32 t1 = 0) {
        tx_write(idx, frame, t1);
        wr(REG_TXBAR, bit(idx));
        settle();
    }

    void expect_sent(const can_frame& frame) {
        ASSERT_FALSE(can.frames.empty()) << "frame not sent: " << frame;
        EXPECT_EQ(can.frames.front(), frame);
        can.frames.pop_front();
    }

    void expect_sent_id(u32 id) {
        ASSERT_FALSE(can.frames.empty()) << "frame not sent: " << id;
        EXPECT_EQ(can.frames.front().canid, id);
        can.frames.pop_front();
    }

    void rx(const can_frame& frame) {
        can_frame copy(frame);
        can.can_out.send(copy);
        wait(1, SC_NS);
    }

    void rx_std(u32 id) { rx(make_frame(id)); }

    void rx_xtd(u32 id) { rx(make_frame(id, true)); }

    void expect_rx_elem(u32 offset, const can_frame& frame, u32 r1) {
        u32 r0 = HDR0_ID_STD::set(frame.canid);
        if (frame.eff)
            r0 = HDR0_ID_XTD::set(frame.canid) | HDR0_XTD;
        if (frame.rtr)
            r0 |= HDR0_RTR;
        if (frame.esi)
            r0 |= HDR0_ESI;

        r1 |= HDR1_DLC::set(frame.dlc);
        if (frame.fdf)
            r1 |= HDR1_FDF;
        if (frame.brs)
            r1 |= HDR1_BRS;

        EXPECT_EQ(ram_rd(offset), r0) << "wrong r0 at " << offset;
        EXPECT_EQ(ram_rd(offset + 4), r1) << "wrong r1 at " << offset;

        vector<u8> data(frame.data.size());
        if (!data.empty()) {
            EXPECT_OK(out.read(addr_msgram.start + offset + 8, data.data(),
                               data.size()));
            EXPECT_EQ(data, frame.data) << "wrong data at " << offset;
        }
    }

    void expect_tx_event(u32 idx, const can_frame& frame, u32 e1) {
        u32 e0 = HDR0_ID_STD::set(frame.canid);
        if (frame.eff)
            e0 = HDR0_ID_XTD::set(frame.canid) | HDR0_XTD;
        if (frame.rtr)
            e0 |= HDR0_RTR;
        if (frame.esi)
            e0 |= HDR0_ESI;

        e1 |= HDR1_DLC::set(frame.dlc);
        if (frame.fdf)
            e1 |= HDR1_FDF;
        if (frame.brs)
            e1 |= HDR1_BRS;

        EXPECT_EQ(ram_rd(RAM_TX_EVENTS + idx * 8), e0);
        EXPECT_EQ(ram_rd(RAM_TX_EVENTS + idx * 8 + 4), e1);
    }

    bool inject(const vector<string>& args) {
        stringstream ss;
        return m_can.execute("inject_error", args, ss);
    }

    void test_strings() {
        EXPECT_STREQ(m_can.kind(), "vcml::can::m_can");
        EXPECT_STREQ(m_can.version(), VCML_VERSION_STRING);
    }

    void test_reset_values() {
        EXPECT_EQ(rd(REG_CREL), 0x33020401u);
        EXPECT_EQ(rd(REG_ENDN), 0x87654321u);
        EXPECT_EQ(rd(REG_DBTP), 0x00000a33u);
        EXPECT_EQ(rd(REG_TEST), TEST_RX);
        EXPECT_EQ(rd(REG_RWD), 0u);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);
        EXPECT_EQ(rd(REG_NBTP), 0x06000a03u);
        EXPECT_EQ(rd(REG_TSCC), 0u);
        EXPECT_EQ(rd(REG_TSCV), 0u);
        EXPECT_EQ(rd(REG_TOCC), 0xffff0000u);
        EXPECT_EQ(rd(REG_TOCV), 0x0000ffffu);
        EXPECT_EQ(rd(REG_ECR), 0u);
        EXPECT_EQ(rd(REG_PSR), 0x00000707u);
        EXPECT_EQ(rd(REG_TDCR), 0u);
        EXPECT_EQ(rd(REG_XIDAM), 0x1fffffffu);

        const u64 zero[] = {
            REG_IR,    REG_IE,    REG_ILS,    REG_ILE,    REG_GFC,   REG_SIDFC,
            REG_XIDFC, REG_HPMS,  REG_NDAT1,  REG_NDAT2,  REG_RXF0C, REG_RXF0S,
            REG_RXF0A, REG_RXBC,  REG_RXF1C,  REG_RXF1S,  REG_RXF1A, REG_RXESC,
            REG_TXBC,  REG_TXFQS, REG_TXESC,  REG_TXBRP,  REG_TXBAR, REG_TXBCR,
            REG_TXBTO, REG_TXBCF, REG_TXBTIE, REG_TXBCIE, REG_TXEFC, REG_TXEFS,
            REG_TXEFA,
        };

        for (u64 addr : zero)
            EXPECT_EQ(rd(addr), 0u) << "wrong reset value at " << addr;

        EXPECT_FALSE(irq0.read());
        EXPECT_FALSE(irq1.read());
        EXPECT_FALSE(m_can.dma_req.read());
    }

    void test_protection() {
        struct protected_reg {
            u64 addr;
            u32 mask;
        };

        const protected_reg regs[] = {
            { REG_DBTP, 0x009f1fff },  { REG_RWD, 0x000000ff },
            { REG_NBTP, 0xffffff7f },  { REG_TSCC, 0x000f0003 },
            { REG_TOCC, 0xffff0007 },  { REG_TDCR, 0x00007f7f },
            { REG_GFC, 0x0000003f },   { REG_SIDFC, 0x00fffffc },
            { REG_XIDFC, 0x007ffffc }, { REG_XIDAM, 0x1fffffff },
            { REG_RXF0C, 0xff7ffffc }, { REG_RXBC, 0x0000fffc },
            { REG_RXF1C, 0xff7ffffc }, { REG_RXESC, 0x00000777 },
            { REG_TXBC, 0x7f3ffffc },  { REG_TXESC, 0x00000007 },
            { REG_TXEFC, 0x3f3ffffc },
        };

        // configuration registers are write protected outside config mode
        for (const auto& reg : regs) {
            u32 val = rd(reg.addr);
            wr(reg.addr, ~(u64)val);
            EXPECT_EQ(rd(reg.addr), val) << "unprotected: " << reg.addr;
        }

        // CCE can only be set while INIT is set, mode bits need both
        wr(REG_CCCR, CCCR_INIT | CCCR_FDOE | CCCR_MON);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);
        wr(REG_CCCR, 0);
        EXPECT_EQ(rd(REG_CCCR), 0u);
        wr(REG_CCCR, CCCR_INIT | CCCR_CCE);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);
        wr(REG_CCCR, CCCR_INIT | CCCR_CCE);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT | CCCR_CCE);

        for (const auto& reg : regs) {
            wr(reg.addr, ~0u);
            u32 val = rd(reg.addr);
            if (reg.addr == REG_RWD)
                val &= 0xff; // watchdog value mirrors its configuration
            EXPECT_EQ(val, reg.mask) << "wrong write mask: " << reg.addr;
        }

        EXPECT_EQ(rd(REG_RWD), 0xffffu);

        // there is no timestamping unit, so UTSU and CSA cannot be set
        wr(REG_CCCR, 0xffff & ~CCCR_CSR);
        EXPECT_EQ(rd(REG_CCCR), 0xffff & ~(CCCR_CSR | CCCR_CSA | CCCR_UTSU));

        // the test register needs CCCR.TEST and resets when it is cleared
        wr(REG_TEST, ~0u);
        EXPECT_EQ(rd(REG_TEST), 0x70u | TEST_RX);
        wr(REG_TEST, 0x40); // dominant tx pin shows up at the rx pin
        EXPECT_EQ(rd(REG_TEST), 0x40u);
        wr(REG_TEST, TEST_LBCK);
        wr(REG_CCCR, CCCR_INIT | CCCR_CCE);
        EXPECT_EQ(rd(REG_TEST), TEST_RX);
        wr(REG_TEST, TEST_LBCK);
        EXPECT_EQ(rd(REG_TEST), TEST_RX);

        // ASM, MON and TEST can be cleared anytime, the rest stays
        u32 mode = CCCR_ASM | CCCR_MON | CCCR_TEST | CCCR_DAR | CCCR_FDOE;
        wr(REG_CCCR, CCCR_INIT | CCCR_CCE | mode);
        wr(REG_CCCR, mode);
        EXPECT_EQ(rd(REG_CCCR), mode);
        wr(REG_CCCR, CCCR_MON);
        EXPECT_EQ(rd(REG_CCCR), CCCR_MON | CCCR_DAR | CCCR_FDOE);
        wr(REG_CCCR, CCCR_ASM | CCCR_TEST | CCCR_BRSE);
        EXPECT_EQ(rd(REG_CCCR), CCCR_DAR | CCCR_FDOE);

        // interrupt registers only implement defined bits
        wr(REG_IE, ~0u);
        wr(REG_ILS, ~0u);
        wr(REG_ILE, ~0u);
        EXPECT_EQ(rd(REG_IE), IR_ALL);
        EXPECT_EQ(rd(REG_ILS), IR_ALL);
        EXPECT_EQ(rd(REG_ILE), 3u);

        // read-only registers reject writes
        u32 data = ~0u;
        EXPECT_CE(out.writew(REG_ECR, data));
        EXPECT_CE(out.writew(REG_PSR, data));
        EXPECT_CE(out.writew(REG_TXBRP, data));
    }

    void test_reserved() {
        setup_and_start();

        u32 data = 0x12345678;
        EXPECT_OK(out.readw(REG_CUST, data));
        EXPECT_EQ(data, 0u);
        EXPECT_EQ(take_ir(), IR_ARA);
        EXPECT_EQ(rd(0x30), 0u);
        EXPECT_EQ(rd(0x1fc), 0u);
        EXPECT_EQ(take_ir(), IR_ARA);

        wr(0x60, 0xffffffff);
        EXPECT_EQ(take_ir(), IR_ARA);
        EXPECT_EQ(rd(0x60), 0u);
        EXPECT_EQ(take_ir(), IR_ARA);

        // debug accesses have no side effects
        EXPECT_OK(out.readw(REG_CUST, data, SBI_DEBUG));
        EXPECT_OK(out.writew(REG_CUST, data, SBI_DEBUG));
        EXPECT_EQ(take_ir(), 0u);

        // nothing beyond the 512 byte register window
        EXPECT_AE(out.readw(0x200, data));
        EXPECT_AE(out.writew(0x200, data));
        EXPECT_EQ(take_ir(), 0u);
    }

    void test_irq_lines() {
        wr(REG_IE, 0);
        rd(REG_CUST);
        EXPECT_EQ(rd(REG_IR), IR_ARA) << "flags must not depend on IE";
        EXPECT_FALSE(irq0.read());
        EXPECT_FALSE(irq1.read());

        wr(REG_IE, IR_ARA);
        EXPECT_FALSE(irq0.read()) << "line 0 is disabled";
        wr(REG_ILE, 1);
        EXPECT_TRUE(irq0.read());
        EXPECT_FALSE(irq1.read());

        wr(REG_ILS, IR_ARA);
        EXPECT_FALSE(irq0.read());
        EXPECT_FALSE(irq1.read()) << "line 1 is disabled";
        wr(REG_ILE, 3);
        EXPECT_FALSE(irq0.read());
        EXPECT_TRUE(irq1.read());

        wr(REG_IE, IR_TC);
        EXPECT_FALSE(irq1.read());
        wr(REG_IE, IR_ARA | IR_TC);
        EXPECT_TRUE(irq1.read());

        wr(REG_IR, IR_TC);
        EXPECT_TRUE(irq1.read());
        wr(REG_IR, IR_ARA);
        EXPECT_FALSE(irq1.read());
        EXPECT_EQ(rd(REG_IR), 0u);
    }

    void test_tx() {
        setup_and_start();

        // standard data frame, with a look at the ongoing transmission
        can_frame frame = make_frame(0x5a1);
        tx_write(2, frame, HDR1_EFC | HDR1_MM::set(0xab));
        wr(REG_TXBAR, bit(2));
        EXPECT_EQ(rd(REG_TXBAR), 0u);
        wait(1, SC_US);
        EXPECT_EQ(rd(REG_TXBRP), bit(2));
        EXPECT_EQ(get_field<PSR_ACT>(rd(REG_PSR)), 3u);
        EXPECT_EQ(rd(REG_TEST),
                  TEST_SVAL | 2u << 16 | TEST_PVAL | 2u << 8 | TEST_RX);
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_IR), 0u);

        // 47 bits plus 32 data bits
        wait(bits(79) - sc_time(1, SC_US) - sc_time(1, SC_NS));
        EXPECT_TRUE(can.frames.empty());
        wait(2, SC_NS);
        expect_sent(frame);

        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXBTO), bit(2));
        EXPECT_EQ(rd(REG_TXBCF), 0u);
        EXPECT_EQ(rd(REG_PSR), 0x708u) << "expected idle, no error";
        EXPECT_EQ(rd(REG_PSR), 0x70fu) << "expected idle, no change";
        EXPECT_TRUE(irq0.read());
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFN);
        EXPECT_FALSE(irq0.read());

        EXPECT_EQ(rd(REG_TXEFS), TXEFS_EFPI::set(1) | TXEFS_EFFL::set(1));
        expect_tx_event(0, frame, HDR1_MM::set(0xab) | HDR1_ET::set(1));
        wr(REG_TXEFA, 0);
        EXPECT_EQ(rd(REG_TXEFS), TXEFS_EFPI::set(1) | TXEFS_EFGI::set(1));

        // extended data frame, no event, no interrupt
        wr(REG_TXBTIE, 0);
        frame = make_frame(0x1f334455, true, 8);
        tx_send(0, frame);
        expect_sent(frame);
        EXPECT_EQ(rd(REG_TXBTO), bit(0) | bit(2));
        EXPECT_EQ(take_ir(), 0u);
        wr(REG_TXBTIE, ~0u);

        // remote frames have no data
        frame = make_frame(0x123, false, 0);
        frame.rtr = true;
        frame.dlc = 5;
        tx_send(0, frame);
        expect_sent(frame);
        EXPECT_EQ(take_ir(), IR_TC);

        // classic frames with a dlc above eight carry eight bytes
        frame = make_frame(0x124, false, 8);
        frame.dlc = 12;
        tx_send(1, frame);
        expect_sent(frame);

        // fd operation is disabled: fd frames are sent as classic frames
        frame = make_frame(0x125, false, 4, true);
        frame.brs = true;
        frame.esi = true;
        tx_send(1, frame);
        frame.fdf = frame.brs = frame.esi = false;
        expect_sent(frame);

        // add requests for unconfigured buffers are ignored
        wr(REG_TXBAR, bit(4) | bit(31));
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXFQS), 0u);
        EXPECT_TRUE(can.frames.empty());

        // add requests are ignored in configuration mode
        config();
        wr(REG_TXBAR, bit(0));
        wr(REG_TXBCR, bit(0));
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXBCF), 0u);
        EXPECT_EQ(rd(REG_TXBTO), 0u) << "CCE must reset TXBTO";
    }

    void test_tx_fd() {
        setup(CCCR_FDOE);
        wr(REG_DBTP, 0x00800a33); // TDC enabled
        wr(REG_TDCR, 0x1100);
        start(CCCR_FDOE);
        take_ir();

        // bit rate switching is not enabled yet
        can_frame frame = make_frame(0x321, false, 16, true);
        frame.brs = true;
        tx_send(0, frame, HDR1_EFC);
        frame.brs = false;
        expect_sent(frame);
        expect_tx_event(0, frame, HDR1_ET::set(1));
        EXPECT_EQ(get_field<PSR_TDCV>(rd(REG_PSR)), 0x11u);

        // classic and remote frames are still possible
        frame = make_frame(0x322);
        tx_send(0, frame);
        expect_sent(frame);
        frame = make_frame(0x323, false, 0, true);
        frame.rtr = true;
        tx_send(0, frame);
        frame.fdf = false;
        expect_sent(frame);

        config(CCCR_FDOE | CCCR_BRSE);
        wr(REG_TXESC, 0); // 8 byte data field, the rest is padding
        start(CCCR_FDOE | CCCR_BRSE);
        EXPECT_EQ(get_field<PSR_TDCV>(rd(REG_PSR)), 0u) << "INIT clears it";

        frame = make_frame(0x1abcdef, true, 12, true);
        frame.brs = true;
        frame.esi = true;
        u64 addr = addr_msgram.start + RAM_TX_BUFFERS + 16;
        u32 hdr[2] = { HDR0_ID_XTD::set(frame.canid) | HDR0_XTD | HDR0_ESI,
                       HDR1_DLC::set(9) | HDR1_FDF | HDR1_BRS };
        EXPECT_OK(out.writew(addr, hdr));
        EXPECT_OK(out.write(addr + 8, frame.data.data(), 8));
        for (size_t i = 8; i < 12; i++)
            frame.data[i] = 0xcc;

        wr(REG_TXBAR, bit(1));
        wait(1, SC_US);
        EXPECT_EQ(rd(REG_PSR), 0x71fu) << "LEC must not change";
        settle();
        expect_sent(frame);
        EXPECT_EQ(rd(REG_PSR), 0x11000fu) << "DLEC must be cleared";

        // 64 byte frame using the full element
        config(CCCR_FDOE | CCCR_BRSE);
        wr(REG_TXESC, 7);
        start(CCCR_FDOE | CCCR_BRSE);
        frame = make_frame(0x7ff, false, 64, true);
        tx_send(3, frame);
        expect_sent(frame);
    }

    void test_tx_fifo() {
        setup();
        wr(REG_TXBC, RAM_TX_BUFFERS | TXBC_NDTB::set(2) | TXBC_TFQS::set(3));
        start();
        take_ir();

        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(2) | TXFQS_TFGI::set(2) |
                                     TXFQS_TFFL::set(3));

        // the fifo keeps its order, no matter what the message ids are
        tx_write(0, make_frame(0x250));
        tx_write(2, make_frame(0x300));
        tx_write(3, make_frame(0x200));
        tx_write(4, make_frame(0x100));

        wr(REG_TXBAR, bit(0) | bit(2) | bit(3));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(4) | TXFQS_TFGI::set(2) |
                                     TXFQS_TFFL::set(1));
        wait(1, SC_US);
        wr(REG_TXBAR, bit(4));
        EXPECT_EQ(rd(REG_TXFQS),
                  TXFQS_TFQF | TXFQS_TFQPI::set(2) | TXFQS_TFGI::set(2));
        EXPECT_EQ(rd(REG_TXBRP), 0x1du);

        wait(bits(79 * 2));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(2) | TXFQS_TFGI::set(3) |
                                     TXFQS_TFFL::set(1));
        EXPECT_EQ(take_ir(), IR_TC);

        settle();
        expect_sent_id(0x250); // dedicated buffer wins against fifo head
        expect_sent_id(0x300);
        expect_sent_id(0x200);
        expect_sent_id(0x100);
        EXPECT_EQ(rd(REG_TXBTO), 0x1du);
        EXPECT_EQ(take_ir(), IR_TC | IR_TFE);
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(2) | TXFQS_TFGI::set(2) |
                                     TXFQS_TFFL::set(3));

        // indices wrap around
        wr(REG_TXBAR, bit(2));
        settle();
        wr(REG_TXBAR, bit(3) | bit(4));
        wr(REG_TXBAR, bit(2));
        EXPECT_EQ(rd(REG_TXFQS),
                  TXFQS_TFQF | TXFQS_TFQPI::set(3) | TXFQS_TFGI::set(3));
        settle();
        expect_sent_id(0x300);
        expect_sent_id(0x200);
        expect_sent_id(0x100);
        expect_sent_id(0x300);
        EXPECT_TRUE(can.frames.empty());
    }

    void test_tx_queue() {
        setup();
        wr(REG_TXBC,
           RAM_TX_BUFFERS | TXBC_NDTB::set(1) | TXBC_TFQS::set(4) | TXBC_TFQM);
        start();
        take_ir();

        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(1));

        tx_write(0, make_frame(0x300));
        tx_write(1, make_frame(0x200));
        tx_write(2, make_frame(0x100 << 18 | 5, true));
        tx_write(3, make_frame(0x100));
        tx_write(4, make_frame(0x050));

        // the put index refers to the lowest free queue buffer
        wr(REG_CCCR, CCCR_INIT); // keeps requests pending
        wr(REG_TXBAR, bit(1) | bit(3));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(2));
        wr(REG_TXBAR, bit(0) | bit(2) | bit(4));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQF | TXFQS_TFQPI::set(1));
        EXPECT_EQ(rd(REG_TXBRP), 0x1fu);

        // lowest id first, standard before extended with same base id
        start();
        settle();
        expect_sent_id(0x050);
        expect_sent_id(0x100);
        expect_sent_id(0x100 << 18 | 5);
        expect_sent_id(0x200);
        expect_sent_id(0x300);
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQPI::set(1));
        EXPECT_EQ(take_ir(), IR_TC) << "no fifo, no IR.TFE";
    }

    void test_tx_cancel() {
        setup_and_start();

        tx_write(0, make_frame(0x100), HDR1_EFC);
        tx_write(1, make_frame(0x101), HDR1_EFC);
        tx_write(2, make_frame(0x102), HDR1_EFC);

        wr(REG_TXBAR, bit(0));
        wait(1, SC_US);
        wr(REG_TXBAR, bit(1) | bit(2));

        // pending request, cancelled right away
        wr(REG_TXBCR, bit(2));
        EXPECT_EQ(rd(REG_TXBCR), 0u);
        EXPECT_EQ(rd(REG_TXBRP), 0x3u);
        EXPECT_EQ(rd(REG_TXBCF), bit(2));
        EXPECT_EQ(take_ir(), IR_TCF);

        // ongoing transmission, cancelled once it is over
        wr(REG_TXBCIE, 0);
        wr(REG_TXBCR, bit(0));
        EXPECT_EQ(rd(REG_TXBCR), bit(0));
        EXPECT_EQ(rd(REG_TXBRP), 0x3u);
        EXPECT_EQ(rd(REG_TXBCF), bit(2));

        settle();
        expect_sent_id(0x100);
        expect_sent_id(0x101);
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_TXBCR), 0u);
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXBTO), 0x3u);
        EXPECT_EQ(rd(REG_TXBCF), 0x5u);
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFN) << "TCF is disabled";

        // event type shows the transmission in spite of cancellation
        expect_tx_event(0, make_frame(0x100), HDR1_ET::set(2));
        expect_tx_event(1, make_frame(0x101), HDR1_ET::set(1));

        // cancelling without request finishes immediately
        wr(REG_TXBCIE, ~0u);
        wr(REG_TXBCR, bit(3) | bit(8));
        EXPECT_EQ(rd(REG_TXBCF), 0xdu);
        EXPECT_EQ(take_ir(), IR_TCF);

        // new requests clear the status bits
        wr(REG_TXBAR, bit(0));
        EXPECT_EQ(rd(REG_TXBTO), 0x2u);
        EXPECT_EQ(rd(REG_TXBCF), 0xcu);
        settle();
        expect_sent_id(0x100);
    }

    void test_tx_fifo_cancel() {
        setup(CCCR_ASM); // restricted operation keeps requests pending
        wr(REG_TXBC, RAM_TX_BUFFERS | TXBC_TFQS::set(3));
        start(CCCR_ASM);
        take_ir();

        wr(REG_TXBAR, 0x7);
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQF);

        // cancelling in the middle does not change anything
        wr(REG_TXBCR, bit(1));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFQF);

        // cancelling the head moves on to the next pending buffer
        wr(REG_TXBCR, bit(0));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFGI::set(2) | TXFQS_TFFL::set(2));
        EXPECT_EQ(take_ir(), IR_TCF);

        wr(REG_TXBCR, bit(2));
        EXPECT_EQ(rd(REG_TXFQS), TXFQS_TFFL::set(3));
        EXPECT_EQ(take_ir(), IR_TCF | IR_TFE);
        EXPECT_EQ(rd(REG_TXBCF), 0x7u);
        EXPECT_EQ(rd(REG_TXBRP), 0u);

        settle();
        EXPECT_TRUE(can.frames.empty());
    }

    void test_tx_dar() {
        setup_and_start(CCCR_DAR);

        can_frame frame = make_frame(0x111);
        tx_send(0, frame, HDR1_EFC);
        expect_sent(frame);
        EXPECT_EQ(rd(REG_TXBTO), bit(0));
        EXPECT_EQ(rd(REG_TXBCF), 0u);
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFN);
        expect_tx_event(0, frame, HDR1_ET::set(2));

        // failed transmissions are not repeated
        EXPECT_TRUE(inject({ "tx", "1" }));
        tx_send(1, frame);
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXBTO), bit(0));
        EXPECT_EQ(rd(REG_TXBCF), bit(1));
        EXPECT_EQ(take_ir(), IR_TCF | IR_PEA);
        EXPECT_EQ(rd(REG_PSR), 0x70bu) << "expected ack error";
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(1) | ECR_TEC::set(8));
    }

    void test_tx_events() {
        setup();
        wr(REG_TXEFC, RAM_TX_EVENTS | TXEFC_EFS::set(2) | TXEFC_EFWM::set(1));
        start();
        take_ir();

        can_frame frame = make_frame(0x77);
        u32 t1 = HDR1_EFC | HDR1_MM::set(0x12) | HDR1_MM_HI::set(0x34);

        tx_send(0, frame, t1);
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFN | IR_TEFW);
        tx_send(0, frame, t1);
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFN | IR_TEFF);
        EXPECT_EQ(rd(REG_TXEFS), TXEFS_EFF | TXEFS_EFFL::set(2));

        tx_send(0, frame, t1);
        EXPECT_EQ(rd(REG_IR), IR_TC | IR_TEFL);
        EXPECT_EQ(rd(REG_TXEFS), TXEFS_TEFL | TXEFS_EFF | TXEFS_EFFL::set(2));
        wr(REG_IR, IR_TC | IR_TEFL);
        EXPECT_EQ(rd(REG_TXEFS), TXEFS_EFF | TXEFS_EFFL::set(2));

        // 8 bit message marker only, without wide message markers
        expect_tx_event(0, frame, HDR1_MM::set(0x12) | HDR1_ET::set(1));
        expect_tx_event(1, frame, HDR1_MM::set(0x12) | HDR1_ET::set(1));

        // invalid acknowledges are ignored
        wr(REG_TXEFA, 2);
        EXPECT_EQ(rd(REG_TXEFA), 2u);
        EXPECT_EQ(rd(REG_TXEFS), TXEFS_EFF | TXEFS_EFFL::set(2));

        // acknowledge both elements at once
        wr(REG_TXEFA, 1);
        EXPECT_EQ(rd(REG_TXEFS), 0u);
        wr(REG_TXEFA, 0);
        EXPECT_EQ(rd(REG_TXEFS), 0u) << "fifo is empty";

        // wide message markers replace the timestamp
        config(CCCR_WMM);
        wr(REG_TSCC, 1);
        start(CCCR_WMM);
        tx_send(0, frame, t1);
        expect_tx_event(0, frame, (t1 & ~HDR1_EFC) | HDR1_ET::set(1));
        expect_sent(frame);

        // without tx event fifo all events are lost
        config();
        wr(REG_TXEFC, RAM_TX_EVENTS);
        start();
        take_ir();
        tx_send(0, frame, t1);
        EXPECT_EQ(take_ir(), IR_TC | IR_TEFL);
        EXPECT_EQ(rd(REG_TXEFS), 0u);
        wr(REG_TXEFA, 0);
        EXPECT_EQ(rd(REG_TXEFS), 0u);
    }

    void test_tx_pause() {
        setup_and_start(CCCR_TXP);

        tx_write(0, make_frame(0x10));
        tx_write(1, make_frame(0x11));
        sc_time begin = sc_time_stamp();
        wr(REG_TXBAR, 0x3);
        wait(bits(200));

        // second frame waits for two additional bit times
        ASSERT_EQ(can.times.size(), 2u);
        EXPECT_EQ(can.times[0], begin + bits(79));
        EXPECT_EQ(can.times[1], begin + bits(79 + 2 + 79));
    }

    void test_tx_abort() {
        setup_and_start();

        // setting INIT stops the transmission, the request stays
        can_frame frame = make_frame(0x42);
        tx_write(0, frame);
        wr(REG_TXBAR, bit(0));
        wait(1, SC_US);
        wr(REG_CCCR, CCCR_INIT);
        EXPECT_EQ(get_field<PSR_ACT>(rd(REG_PSR)), 0u);
        settle();
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_TXBRP), bit(0));
        EXPECT_EQ(rd(REG_TXBTO), 0u);

        start();
        settle();
        expect_sent(frame);
        EXPECT_EQ(rd(REG_TXBTO), bit(0));

        // entering configuration mode drops all requests
        wr(REG_TXBAR, bit(0));
        wait(1, SC_US);
        config();
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        start();
        settle();
        EXPECT_TRUE(can.frames.empty());

        // reset during transmission
        wr(REG_TXBAR, bit(0));
        wait(1, SC_US);
        m_can.reset();
        settle();
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);
    }

    void test_rx() {
        setup_and_start();

        can_frame frame = make_frame(0x5a1);
        rx(frame);
        EXPECT_TRUE(irq0.read());
        EXPECT_EQ(take_ir(), IR_RF0N);
        EXPECT_FALSE(irq0.read());
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FPI::set(1) | RXFS_FFL::set(1));
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_ANMF);
        EXPECT_EQ(rd(REG_PSR), 0x708u);
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_RXF0A), 0u);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FPI::set(1) | RXFS_FGI::set(1));

        frame = make_frame(0x1f334455, true, 8);
        rx(frame);
        expect_rx_elem(RAM_RX_FIFO0 + ELEM_SIZE, frame, HDR1_ANMF);

        frame = make_frame(0x7ff, false, 0);
        frame.rtr = true;
        frame.dlc = 3;
        rx(frame);
        expect_rx_elem(RAM_RX_FIFO0 + 2 * ELEM_SIZE, frame, HDR1_ANMF);
        EXPECT_EQ(take_ir(), IR_RF0N);

        // fd frames are form errors while fd operation is disabled
        frame = make_frame(0x100, false, 16, true);
        rx(frame);
        EXPECT_EQ(take_ir(), IR_PEA);
        EXPECT_EQ(rd(REG_PSR), 0x70au);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(1) | ECR_REC::set(1));
        EXPECT_EQ(get_field<RXFS_FFL>(rd(REG_RXF0S)), 2u);

        // can xl is not supported at all
        can_frame xl = make_frame(0x100, false, 100);
        xl.xlf = true;
        rx(xl);
        EXPECT_EQ(take_ir(), 0u);

        // nothing is received during initialization
        wr(REG_CCCR, CCCR_INIT);
        rx_std(0x1);
        EXPECT_EQ(take_ir(), 0u);
        EXPECT_EQ(get_field<RXFS_FFL>(rd(REG_RXF0S)), 2u);

        // fd operation
        config(CCCR_FDOE);
        EXPECT_EQ(rd(REG_RXF0S), 0u) << "CCE must reset RXF0S";
        start(CCCR_FDOE);
        frame = make_frame(0x100, false, 64, true);
        frame.esi = true;
        rx(frame);
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_ANMF);
        EXPECT_EQ(rd(REG_PSR), 0x708u | PSR_RFDF | PSR_RESI);
        EXPECT_EQ(rd(REG_PSR), 0x70fu);
        EXPECT_EQ(rd(REG_ECR), 0u) << "REC must count down again";

        frame = make_frame(0x101, true, 12, true);
        frame.brs = true;
        rx(frame);
        expect_rx_elem(RAM_RX_FIFO0 + ELEM_SIZE, frame, HDR1_ANMF);
        EXPECT_EQ(rd(REG_PSR), 0x00fu | PSR_RFDF | PSR_RBRS);

        // elements can be smaller than the frames
        config(CCCR_FDOE);
        wr(REG_RXESC, 0x771);
        start(CCCR_FDOE);
        ram_wr(RAM_RX_FIFO0 + 8 + 12, 0x11223344);
        frame = make_frame(0x102, false, 16, true);
        rx(frame);
        frame.data.resize(12);
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_DLC::set(10) | HDR1_ANMF);
        EXPECT_EQ(ram_rd(RAM_RX_FIFO0 + 8 + 12), 0x11223344u);
        rx(make_frame(0x103, false, 3));
        EXPECT_EQ(ram_rd(RAM_RX_FIFO0 + 20), HDR0_ID_STD::set(0x103));
        EXPECT_EQ(ram_rd(RAM_RX_FIFO0 + 28) >> 24, 0u) << "missing padding";
    }

    void test_rx_fifo() {
        setup();
        wr(REG_GFC, 1u << 2); // extended frames go to fifo 1
        wr(REG_RXF0C, RAM_RX_FIFO0 | RXFC_FS::set(2) | RXFC_FWM::set(1));
        wr(REG_RXF1C,
           RAM_RX_FIFO1 | RXFC_FS::set(2) | RXFC_FWM::set(2) | RXFC_FOM);
        start();
        take_ir();

        // blocking mode
        rx_std(0x1);
        EXPECT_EQ(take_ir(), IR_RF0N | IR_RF0W);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FPI::set(1) | RXFS_FFL::set(1));
        rx_std(0x2);
        EXPECT_EQ(take_ir(), IR_RF0N | IR_RF0F);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FF | RXFS_FFL::set(2));
        rx_std(0x3);
        EXPECT_EQ(rd(REG_IR), IR_RF0L);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_RFL | RXFS_FF | RXFS_FFL::set(2));
        wr(REG_IR, IR_RF0L);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FF | RXFS_FFL::set(2));
        expect_rx_elem(RAM_RX_FIFO0, make_frame(0x1), HDR1_ANMF);
        expect_rx_elem(RAM_RX_FIFO0 + ELEM_SIZE, make_frame(0x2), HDR1_ANMF);

        // invalid acknowledge
        wr(REG_RXF0A, 2);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FF | RXFS_FFL::set(2));

        // acknowledge the first, then one more than is available
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FGI::set(1) | RXFS_FFL::set(1));
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FGI::set(1) | RXFS_FFL::set(1));
        rx_std(0x4);
        EXPECT_EQ(take_ir(), IR_RF0N | IR_RF0F);

        // acknowledge two elements at once
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_RXF0S), RXFS_FPI::set(1) | RXFS_FGI::set(1));

        // overwrite mode
        rx_xtd(0x11);
        EXPECT_EQ(take_ir(), IR_RF1N);
        rx_xtd(0x12);
        EXPECT_EQ(take_ir(), IR_RF1N | IR_RF1W | IR_RF1F);
        rx_xtd(0x13);
        EXPECT_EQ(take_ir(), IR_RF1N);
        EXPECT_EQ(rd(REG_RXF1S), RXFS_FF | RXFS_FPI::set(1) |
                                     RXFS_FGI::set(1) | RXFS_FFL::set(2));
        expect_rx_elem(RAM_RX_FIFO1, make_frame(0x13, true), HDR1_ANMF);
        wr(REG_RXF1A, 0);
        EXPECT_EQ(rd(REG_RXF1A), 0u);
        EXPECT_EQ(rd(REG_RXF1S), RXFS_FPI::set(1) | RXFS_FGI::set(1));

        // fifos without elements lose everything
        config();
        wr(REG_RXF0C, RAM_RX_FIFO0);
        wr(REG_RXF1C, RAM_RX_FIFO1 | RXFC_FOM);
        start();
        rx_std(0x1);
        rx_xtd(0x1);
        EXPECT_EQ(take_ir(), IR_RF0L | IR_RF1L);
        EXPECT_EQ(rd(REG_RXF0S), 0u) << "IR write must clear RXF0S.RF0L";
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_RXF0S), 0u);
    }

    void test_rx_filter_std() {
        const u32 filters[] = {
            std_filter(0, 7, 0x123, 3),     // 0: rx buffer 3
            std_filter(2, 2, 0x200, 0x700), // 1: classic, fifo 1
            std_filter(1, 3, 0x300, 0x301), // 2: dual, reject
            std_filter(0, 5, 0x400, 0x40f), // 3: range, priority + fifo 0
            std_filter(3, 1, 0x500, 0x500), // 4: disabled by type
            std_filter(0, 0, 0x000, 0x7ff), // 5: disabled by config
            std_filter(0, 4, 0x600, 0x600), // 6: range, priority only
            std_filter(1, 6, 0x610, 0x611), // 7: dual, priority + fifo 1
            std_filter(1, 1, 0x500, 0x123), // 8: dual, fifo 0
        };

        setup();
        for (u32 i = 0; i < 9; i++)
            ram_wr(RAM_STD_FILTERS + 4 * i, filters[i]);
        wr(REG_SIDFC, 9u << 16 | RAM_STD_FILTERS);
        wr(REG_GFC, 2u << 4 | 2u); // reject non-matching and remote frames
        wr(REG_RXF0C, RAM_RX_FIFO0 | RXFC_FS::set(2));
        start();
        take_ir();

        // dedicated rx buffer
        rx_std(0x123);
        EXPECT_EQ(take_ir(), IR_DRX);
        EXPECT_EQ(rd(REG_NDAT1), bit(3));
        expect_rx_elem(RAM_RX_BUFFERS + 3 * ELEM_SIZE, make_frame(0x123), 0);

        // buffer is locked, filtering continues with element 8
        rx_std(0x123);
        EXPECT_EQ(take_ir(), IR_RF0N);
        expect_rx_elem(RAM_RX_FIFO0, make_frame(0x123), HDR1_FIDX::set(8));
        wr(REG_RXF0A, 0);
        wr(REG_NDAT1, bit(3));
        EXPECT_EQ(rd(REG_NDAT1), 0u);
        rx_std(0x123);
        EXPECT_EQ(take_ir(), IR_DRX);
        wr(REG_NDAT1, bit(3));

        // classic filter
        rx_std(0x2a5);
        EXPECT_EQ(take_ir(), IR_RF1N);
        expect_rx_elem(RAM_RX_FIFO1, make_frame(0x2a5), HDR1_FIDX::set(1));

        // rejected by filter, disabled filter types, non-matching frames
        rx_std(0x300);
        rx_std(0x301);
        rx_std(0x555);
        EXPECT_EQ(take_ir(), 0u);

        // filter 4 is disabled, but filter 8 matches as well
        rx_std(0x500);
        EXPECT_EQ(take_ir(), IR_RF0N);
        wr(REG_RXF0A, 1);

        // remote frames are rejected before filtering
        can_frame remote = make_frame(0x2a5, false, 0);
        remote.rtr = true;
        rx(remote);
        EXPECT_EQ(take_ir(), 0u);

        // priority message without storage
        rx_std(0x600);
        EXPECT_EQ(take_ir(), IR_HPM);
        EXPECT_EQ(rd(REG_HPMS), 0x0600u);

        // priority messages stored to fifo 0, until it is full
        rx_std(0x400);
        EXPECT_EQ(take_ir(), IR_HPM | IR_RF0N);
        EXPECT_EQ(rd(REG_HPMS), 0x0380u);
        rx_std(0x40f);
        EXPECT_EQ(take_ir(), IR_HPM | IR_RF0N | IR_RF0F);
        EXPECT_EQ(rd(REG_HPMS), 0x0381u);
        rx_std(0x401);
        EXPECT_EQ(take_ir(), IR_HPM | IR_RF0L);
        EXPECT_EQ(rd(REG_HPMS), 0x0340u);

        rx_std(0x611);
        EXPECT_EQ(take_ir(), IR_HPM | IR_RF1N);
        EXPECT_EQ(rd(REG_HPMS), 0x07c1u);

        // non-matching frames to fifo 1, remote frames get filtered
        config();
        EXPECT_EQ(rd(REG_HPMS), 0u) << "CCE must reset HPMS";
        wr(REG_GFC, 1u << 4);
        wr(REG_SIDFC, 0xffu << 16 | RAM_STD_FILTERS); // limited to 128
        start();
        rx_std(0x555);
        EXPECT_EQ(take_ir(), IR_RF1N);
        expect_rx_elem(RAM_RX_FIFO1, make_frame(0x555), HDR1_ANMF);
        remote.canid = 0x2a5;
        rx(remote);
        EXPECT_EQ(take_ir(), IR_RF1N);
        expect_rx_elem(RAM_RX_FIFO1 + ELEM_SIZE, remote, HDR1_FIDX::set(1));
    }

    void test_rx_filter_xtd() {
        const u32 filters[][2] = {
            { 6u << 29 | 0x00001000, 0u << 30 | 0x00001fff }, // 0: range
            { 1u << 29 | 0x1f000000, 3u << 30 | 0x1f0000ff }, // 1: no xidam
            { 1u << 29 | 0x00002000, 1u << 30 | 0x00002001 }, // 2: dual
            { 2u << 29 | 0x00030000, 2u << 30 | 0x000f0000 }, // 3: classic
            { 7u << 29 | 0x00040000, 2u << 30 | 0x00000021 }, // 4: buffer 33
            { 3u << 29 | 0x00050000, 1u << 30 | 0x00050000 }, // 5: reject
            { 0u << 29 | 0x00000000, 0u << 30 | 0x1fffffff }, // 6: disabled
        };

        setup();
        for (u32 i = 0; i < 7; i++) {
            ram_wr(RAM_XTD_FILTERS + 8 * i, filters[i][0]);
            ram_wr(RAM_XTD_FILTERS + 8 * i + 4, filters[i][1]);
        }

        wr(REG_XIDFC, 7u << 16 | RAM_XTD_FILTERS);
        wr(REG_XIDAM, 0x00ffffff);
        wr(REG_GFC, 1u << 2 | 1u); // non-matching to fifo 1, reject remote
        wr(REG_RXF1C, RAM_RX_FIFO1 | RXFC_FS::set(8));
        start();
        take_ir();

        // range filter on the masked id, priority + fifo 1
        rx_xtd(0x1f001234);
        EXPECT_EQ(take_ir(), IR_HPM | IR_RF1N);
        EXPECT_EQ(rd(REG_HPMS), 0x80c0u);
        expect_rx_elem(RAM_RX_FIFO1, make_frame(0x1f001234, true), 0);

        // range filter on the unmasked id
        rx_xtd(0x1f000010);
        EXPECT_EQ(take_ir(), IR_RF0N);
        expect_rx_elem(RAM_RX_FIFO0, make_frame(0x1f000010, true),
                       HDR1_FIDX::set(1));

        // dual filter
        rx_xtd(0x05002001);
        EXPECT_EQ(take_ir(), IR_RF0N);
        expect_rx_elem(RAM_RX_FIFO0 + ELEM_SIZE, make_frame(0x05002001, true),
                       HDR1_FIDX::set(2));

        // classic filter
        rx_xtd(0x00034567);
        EXPECT_EQ(take_ir(), IR_RF1N);
        expect_rx_elem(RAM_RX_FIFO1 + ELEM_SIZE, make_frame(0x00034567, true),
                       HDR1_FIDX::set(3));

        // dedicated rx buffer
        rx_xtd(0x01040000);
        EXPECT_EQ(take_ir(), IR_DRX);
        EXPECT_EQ(rd(REG_NDAT1), 0u);
        EXPECT_EQ(rd(REG_NDAT2), bit(1));
        expect_rx_elem(RAM_RX_BUFFERS + 33 * ELEM_SIZE,
                       make_frame(0x01040000, true), HDR1_FIDX::set(4));
        rx_xtd(0x01040000);
        EXPECT_EQ(take_ir(), IR_RF1N) << "buffer must be locked";
        wr(REG_NDAT2, bit(1));
        EXPECT_EQ(rd(REG_NDAT2), 0u);

        // reject
        rx_xtd(0x00050000);
        EXPECT_EQ(take_ir(), 0u);

        // non-matching
        rx_xtd(0x00060000);
        EXPECT_EQ(take_ir(), IR_RF1N);
        expect_rx_elem(RAM_RX_FIFO1 + 3 * ELEM_SIZE,
                       make_frame(0x00060000, true), HDR1_ANMF);

        // remote frames
        can_frame remote = make_frame(0x00002000, true, 0);
        remote.rtr = true;
        rx(remote);
        EXPECT_EQ(take_ir(), 0u);

        config();
        wr(REG_GFC, 3u << 2);
        wr(REG_XIDFC, 0x7fu << 16 | RAM_XTD_FILTERS); // limited to 64
        start();
        rx(remote);
        EXPECT_EQ(take_ir(), IR_RF0N);
        rx_xtd(0x00060000);
        EXPECT_EQ(take_ir(), 0u);
    }

    void test_rx_debug() {
        const u32 buf_a = RAM_RX_BUFFERS + 61 * ELEM_SIZE;
        const u32 buf_b = RAM_RX_BUFFERS + 62 * ELEM_SIZE;
        const u32 buf_c = RAM_RX_BUFFERS + 63 * ELEM_SIZE;

        setup();
        ram_wr(RAM_STD_FILTERS + 0, std_filter(0, 7, 0x700, 1u << 9 | 61));
        ram_wr(RAM_STD_FILTERS + 4, std_filter(0, 7, 0x701, 2u << 9 | 62));
        ram_wr(RAM_XTD_FILTERS + 0, 7u << 29 | 0x702);
        ram_wr(RAM_XTD_FILTERS + 4, 3u << 9 | 63);
        wr(REG_SIDFC, 2u << 16 | RAM_STD_FILTERS);
        wr(REG_XIDFC, 1u << 16 | RAM_XTD_FILTERS);
        start();
        take_ir();

        auto dms = [&] { return get_field<RXF1S_DMS>(rd(REG_RXF1S)); };

        // messages B and C are ignored without message A
        rx_std(0x701);
        rx_xtd(0x702);
        EXPECT_EQ(dms(), 0u);
        EXPECT_EQ(ram_rd(buf_b), 0u);
        EXPECT_EQ(ram_rd(buf_c), 0u);

        // message A can be repeated
        rx_std(0x700);
        EXPECT_EQ(dms(), 1u);
        expect_rx_elem(buf_a, make_frame(0x700), 0);
        rx_std(0x700);
        EXPECT_EQ(dms(), 1u);

        // sequence restarts when messages are missing
        rx_xtd(0x702);
        EXPECT_EQ(dms(), 0u);
        rx_std(0x700);
        rx_std(0x701);
        EXPECT_EQ(dms(), 2u);
        expect_rx_elem(buf_b, make_frame(0x701), HDR1_FIDX::set(1));
        rx_std(0x700);
        EXPECT_EQ(dms(), 0u);
        EXPECT_FALSE(m_can.dma_req.read());

        // complete sequence
        rx_std(0x700);
        rx_std(0x701);
        rx_xtd(0x702);
        EXPECT_EQ(dms(), 3u);
        EXPECT_TRUE(m_can.dma_req.read());
        expect_rx_elem(buf_c, make_frame(0x702, true), 0);

        // neither new data flags nor interrupts for debug messages
        EXPECT_EQ(rd(REG_NDAT2), 0u);
        EXPECT_EQ(take_ir(), 0u);

        // debug messages are locked until the dma transfer has completed
        rx_std(0x700);
        EXPECT_EQ(take_ir(), IR_RF0N);
        EXPECT_EQ(dms(), 3u);

        dma_ack = false;
        dma_ack = true;
        dma_ack = false;
        EXPECT_EQ(dms(), 0u);
        EXPECT_FALSE(m_can.dma_req.read());
        dma_ack.pulse();
        EXPECT_EQ(dms(), 0u);

        // configuration mode resets the state machine
        rx_std(0x700);
        rx_std(0x701);
        rx_xtd(0x702);
        EXPECT_TRUE(m_can.dma_req.read());
        config();
        EXPECT_EQ(dms(), 0u);
        EXPECT_FALSE(m_can.dma_req.read());
    }

    void test_timestamp() {
        setup();
        wr(REG_TSCC, 1);
        EXPECT_EQ(rd(REG_TSCV), 0u);
        wait(bits(10));
        EXPECT_EQ(rd(REG_TSCV), 0u) << "counter must not run during init";
        start();
        take_ir();

        wait(bits(100));
        EXPECT_EQ(rd(REG_TSCV), 100u);
        wait(bits(1) - sc_time(1, SC_NS));
        EXPECT_EQ(rd(REG_TSCV), 100u);
        wait(1, SC_NS);
        EXPECT_EQ(rd(REG_TSCV), 101u);

        // any write clears the counter
        wr(REG_TSCV, 0xffff);
        EXPECT_EQ(rd(REG_TSCV), 0u);
        wait(bits(20));
        EXPECT_EQ(rd(REG_TSCV), 20u);

        // timestamps of received frames
        can_frame frame = make_frame(0x1);
        rx(frame);
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_ANMF | HDR1_TS::set(20));

        // timestamps of sent frames are taken at the start of the frame
        wait(bits(10) - sc_time(1, SC_NS));
        tx_write(0, frame, HDR1_EFC);
        wr(REG_TXBAR, 1);
        wait(bits(100));
        EXPECT_EQ(rd(REG_TSCV), 130u);
        expect_tx_event(0, frame, HDR1_ET::set(1) | HDR1_TS::set(30));

        // counter holds its value during initialization
        wr(REG_CCCR, CCCR_INIT);
        wait(bits(100));
        EXPECT_EQ(rd(REG_TSCV), 130u);
        start();
        wait(bits(5));
        EXPECT_EQ(rd(REG_TSCV), 135u);

        // wrap around
        EXPECT_EQ(take_ir(), IR_RF0N | IR_TC | IR_TEFN);
        wait(bits(0x10000 - 135) - sc_time(1, SC_NS));
        EXPECT_EQ(rd(REG_TSCV), 0xffffu);
        EXPECT_EQ(take_ir(), 0u);
        wait(2, SC_NS);
        EXPECT_EQ(rd(REG_TSCV), 0u);
        EXPECT_EQ(take_ir(), IR_TSW);
        wait(bits(0x10000 + 7));
        EXPECT_EQ(rd(REG_TSCV), 7u);
        EXPECT_EQ(take_ir(), IR_TSW);

        // prescaler
        config();
        wr(REG_TSCC, 3u << 16 | 1);
        start();
        wr(REG_TSCV, 0);
        wait(bits(42));
        EXPECT_EQ(rd(REG_TSCV), 10u);

        // changing the clock restarts the current counter period
        wait(bits(1));
        can_clk = 50 * MHz;
        wait(bits(8));
        EXPECT_EQ(rd(REG_TSCV), 11u);
        wait(bits(1));
        can_clk = 100 * MHz;

        // external timestamps are not available
        config();
        wr(REG_TSCC, 2);
        start();
        wait(bits(10));
        EXPECT_EQ(rd(REG_TSCV), 0u);
        EXPECT_EQ(take_ir(), 0u);
    }

    void test_timeout() {
        setup();
        wr(REG_TOCC, 100u << 16 | 1);
        EXPECT_EQ(rd(REG_TOCV), 0xffffu);
        wr(REG_TOCV, 0);
        EXPECT_EQ(rd(REG_TOCV), 100u);
        wait(bits(10));
        EXPECT_EQ(rd(REG_TOCV), 100u) << "counter must not run during init";
        start();
        take_ir();

        wait(bits(40));
        EXPECT_EQ(rd(REG_TOCV), 60u);
        wr(REG_TOCV, 0);
        EXPECT_EQ(rd(REG_TOCV), 100u);

        // counter stops during initialization
        wait(bits(30));
        wr(REG_CCCR, CCCR_INIT);
        wait(bits(100));
        EXPECT_EQ(rd(REG_TOCV), 70u);
        start();

        // restarts on timeout
        wait(bits(70) - sc_time(1, SC_NS));
        EXPECT_EQ(rd(REG_TOCV), 1u);
        EXPECT_EQ(take_ir(), 0u);
        wait(2, SC_NS);
        EXPECT_EQ(take_ir(), IR_TOO);
        EXPECT_EQ(rd(REG_TOCV), 100u);
        wait(bits(110));
        EXPECT_EQ(take_ir(), IR_TOO);
        EXPECT_EQ(rd(REG_TOCV), 90u);

        // CCE presets the counter
        config();
        EXPECT_EQ(rd(REG_TOCV), 100u);

        // disabled or without period
        wr(REG_TOCC, 100u << 16);
        start();
        wait(bits(200));
        EXPECT_EQ(rd(REG_TOCV), 100u);
        config();
        wr(REG_TOCC, 1);
        wr(REG_TOCV, 0);
        start();
        wait(bits(200));
        EXPECT_EQ(rd(REG_TOCV), 0u);
        EXPECT_EQ(take_ir(), 0u);
    }

    void test_timeout_fifo() {
        // controlled by rx fifo 0
        setup();
        wr(REG_GFC, 1u << 2); // extended frames go to fifo 1
        wr(REG_TOCC, 50u << 16 | 2u << 1 | 1);
        EXPECT_EQ(rd(REG_TOCV), 50u);
        start();
        take_ir();

        wait(bits(20));
        EXPECT_EQ(rd(REG_TOCV), 50u) << "must not count with empty fifo";
        wr(REG_TOCV, 0);
        rx_xtd(0x1);
        wait(bits(20));
        EXPECT_EQ(rd(REG_TOCV), 50u) << "must not count for fifo 1";

        rx_std(0x1);
        wait(bits(20));
        EXPECT_EQ(rd(REG_TOCV), 30u);
        wr(REG_TOCV, 0);
        EXPECT_EQ(rd(REG_TOCV), 30u) << "preset is for continuous mode";
        rx_std(0x2);
        wait(bits(10));
        EXPECT_EQ(rd(REG_TOCV), 20u);
        wr(REG_RXF0A, 0);
        EXPECT_EQ(rd(REG_TOCV), 20u);
        wr(REG_RXF0A, 1);
        EXPECT_EQ(rd(REG_TOCV), 50u);
        take_ir();

        // counter stops at zero
        rx_std(0x3);
        wait(bits(60));
        EXPECT_EQ(take_ir(), IR_RF0N | IR_TOO);
        EXPECT_EQ(rd(REG_TOCV), 0u);
        wait(bits(60));
        EXPECT_EQ(take_ir(), 0u);
        wr(REG_RXF0A, 2);
        EXPECT_EQ(rd(REG_TOCV), 50u);

        // controlled by rx fifo 1
        config();
        wr(REG_TOCC, 50u << 16 | 3u << 1 | 1);
        start();
        rx_std(0x1);
        wait(bits(10));
        EXPECT_EQ(rd(REG_TOCV), 50u);
        rx_xtd(0x1);
        wait(bits(10));
        EXPECT_EQ(rd(REG_TOCV), 40u);
        wr(REG_RXF1A, 0);
        EXPECT_EQ(rd(REG_TOCV), 50u);

        // controlled by tx event fifo
        config();
        wr(REG_TOCC, 50u << 16 | 1u << 1 | 1);
        start();
        can_frame frame = make_frame(0x1);
        tx_write(0, frame, HDR1_EFC);
        wr(REG_TXBAR, 1);
        wait(bits(79 + 10));
        EXPECT_EQ(rd(REG_TOCV), 40u);
        wr(REG_TXEFA, 0);
        EXPECT_EQ(rd(REG_TOCV), 50u);
    }

    void test_loopback() {
        // external loopback
        setup(CCCR_TEST);
        wr(REG_TEST, TEST_LBCK);
        start(CCCR_TEST);
        take_ir();

        can_frame frame = make_frame(0x7a);
        tx_send(0, frame);
        expect_sent(frame);
        EXPECT_EQ(take_ir(), IR_TC | IR_RF0N);
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_ANMF);

        // rx pin is disconnected
        rx_std(0x1);
        EXPECT_EQ(take_ir(), 0u);
        EXPECT_EQ(get_field<RXFS_FFL>(rd(REG_RXF0S)), 1u);

        // internal loopback
        config(CCCR_TEST | CCCR_MON);
        wr(REG_TEST, TEST_LBCK);
        start(CCCR_TEST | CCCR_MON);
        frame = make_frame(0x7b);
        tx_send(0, frame);
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(take_ir(), IR_TC | IR_RF0N);
        expect_rx_elem(RAM_RX_FIFO0, frame, HDR1_ANMF);
        rx_std(0x1);
        EXPECT_EQ(take_ir(), 0u);
    }

    void test_monitor() {
        setup_and_start(CCCR_MON);

        // tx requests are held in reset
        can_frame frame = make_frame(0x55);
        tx_send(0, frame);
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_TRUE(can.frames.empty());

        // reception still works
        rx_std(0x1);
        EXPECT_EQ(take_ir(), IR_RF0N);

        // monitoring mode can be left at any time
        start();
        tx_send(0, frame);
        expect_sent(frame);

        // pending requests are dropped when entering monitoring mode
        wr(REG_CCCR, CCCR_INIT);
        wr(REG_TXBAR, 1);
        EXPECT_EQ(rd(REG_TXBRP), 1u);
        config(CCCR_MON);
        start(CCCR_MON);
        EXPECT_EQ(rd(REG_TXBRP), 0u);
    }

    void test_restricted() {
        setup_and_start(CCCR_ASM);

        can_frame frame = make_frame(0x56);
        tx_send(0, frame);
        EXPECT_EQ(rd(REG_TXBRP), 1u);
        EXPECT_TRUE(can.frames.empty());

        rx_std(0x1);
        EXPECT_EQ(take_ir(), IR_RF0N);

        // transmission starts once restricted operation is left
        start();
        settle();
        expect_sent(frame);
        EXPECT_EQ(rd(REG_TXBRP), 0u);
    }

    void test_clock_stop() {
        // immediate acknowledge during initialization
        wr(REG_CCCR, CCCR_INIT | CCCR_CSR);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT | CCCR_CSR | CCCR_CSA);
        wr(REG_CCCR, CCCR_INIT);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);

        setup_and_start();

        // pending transmissions are completed first
        can_frame frame = make_frame(0x57);
        tx_write(0, frame);
        tx_write(1, frame);
        wr(REG_TXBAR, 0x3);
        wait(1, SC_US);
        wr(REG_CCCR, CCCR_CSR);
        EXPECT_EQ(rd(REG_CCCR), CCCR_CSR);
        wr(REG_CCCR, CCCR_CSR);
        wait(bits(80));
        EXPECT_EQ(rd(REG_CCCR), CCCR_CSR);
        settle();
        expect_sent(frame);
        expect_sent(frame);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT | CCCR_CSR | CCCR_CSA);

        // INIT is held as long as the clock stop is acknowledged
        wr(REG_CCCR, CCCR_CSR);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT | CCCR_CSR | CCCR_CSA);
        wr(REG_CCCR, 0);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT);
        wr(REG_CCCR, 0);
        EXPECT_EQ(rd(REG_CCCR), 0u);

        // no transmission pending
        wr(REG_CCCR, CCCR_CSR);
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT | CCCR_CSR | CCCR_CSA);
    }

    void test_rx_errors() {
        setup_and_start();

        EXPECT_TRUE(inject({ "rx", "95" }));
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(95) | ECR_REC::set(95));
        EXPECT_EQ(rd(REG_ECR), ECR_REC::set(95)) << "CEL is reset on read";
        EXPECT_EQ(rd(REG_PSR), 0x70eu) << "expected crc error";
        EXPECT_EQ(rd(REG_PSR), 0x70fu);
        EXPECT_EQ(take_ir(), IR_PEA);

        // error frames count as form errors
        can_frame err = make_frame(0x4);
        err.err = true;
        rx(err);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(1) | ECR_REC::set(96));
        EXPECT_EQ(rd(REG_PSR), 0x70au | PSR_EW);
        EXPECT_EQ(take_ir(), IR_PEA | IR_EW);
        EXPECT_EQ(get_field<RXFS_FFL>(rd(REG_RXF0S)), 0u);

        // error passive, counter does not go any further
        EXPECT_TRUE(inject({ "rx", "40", "1" }));
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(40) | ECR_RP);
        EXPECT_EQ(rd(REG_PSR), 0x709u | PSR_EW | PSR_EP);
        EXPECT_EQ(take_ir(), IR_PEA | IR_EP);

        // error logging saturates
        EXPECT_TRUE(inject({ "rx", "255" }));
        EXPECT_EQ(take_ir(), IR_PEA);
        EXPECT_TRUE(inject({ "rx", "1" }));
        EXPECT_EQ(take_ir(), IR_PEA | IR_ELO);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(255) | ECR_RP);

        // good frames count down again
        rx_std(0x1);
        EXPECT_EQ(rd(REG_ECR), ECR_REC::set(127));
        EXPECT_EQ(rd(REG_PSR), 0x708u | PSR_EW);
        EXPECT_EQ(take_ir(), IR_RF0N | IR_EP);

        // counters are frozen in restricted operation, except for CEL
        config(CCCR_ASM);
        start(CCCR_ASM);
        EXPECT_TRUE(inject({ "rx", "2" }));
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(2) | ECR_REC::set(127));

        // no errors off the bus
        wr(REG_CCCR, CCCR_INIT);
        EXPECT_FALSE(inject({ "rx", "1" }));
        EXPECT_EQ(rd(REG_ECR), ECR_REC::set(127));
    }

    void test_tx_errors() {
        setup(CCCR_FDOE | CCCR_BRSE);
        wr(REG_IE, IR_ALL & ~IR_PEA); // must not hide the flags
        start(CCCR_FDOE | CCCR_BRSE);
        take_ir();

        // failed transmissions are repeated
        can_frame frame = make_frame(0x66);
        EXPECT_TRUE(inject({ "tx", "2" }));
        tx_write(0, frame);
        wr(REG_TXBAR, 1);
        wait(bits(79 * 2 + 1));
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_TXBRP), 1u);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(2) | ECR_TEC::set(16));
        EXPECT_EQ(rd(REG_PSR), 0x71bu) << "expected ack error";
        EXPECT_FALSE(irq0.read());
        EXPECT_EQ(take_ir(), IR_PEA);

        settle();
        expect_sent(frame);
        EXPECT_EQ(rd(REG_ECR), ECR_TEC::set(15));
        EXPECT_EQ(rd(REG_PSR), 0x708u);
        EXPECT_EQ(take_ir(), IR_TC);

        // cancellation stops the retransmission
        EXPECT_TRUE(inject({ "tx", "5", "4" }));
        wr(REG_TXBAR, 1);
        wait(1, SC_US);
        wr(REG_TXBCR, 1);
        settle();
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_TXBRP), 0u);
        EXPECT_EQ(rd(REG_TXBCF), 1u);
        EXPECT_EQ(rd(REG_TXBTO), 0u);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(1) | ECR_TEC::set(23));
        EXPECT_EQ(rd(REG_PSR), 0x70cu) << "expected bit1 error";
        EXPECT_EQ(take_ir(), IR_PEA | IR_TCF);

        // errors in the data phase of frames with bit rate switching;
        // four of the bit1 errors from above are still left
        frame = make_frame(0x67, false, 16, true);
        frame.brs = true;
        tx_send(0, frame);
        expect_sent(frame);
        EXPECT_EQ(rd(REG_PSR) & 0x77f, 0x00fu) << "DLEC must be cleared";
        EXPECT_EQ(take_ir(), IR_PED | IR_TC);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(4) | ECR_TEC::set(54));

        // warning and error passive limits
        EXPECT_TRUE(inject({ "tx", "6" }));
        tx_send(0, frame);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(6) | ECR_TEC::set(101));
        EXPECT_EQ(rd(REG_PSR) & 0xff, 0x0fu | PSR_EW);
        EXPECT_EQ(take_ir(), IR_PED | IR_TC | IR_EW);

        EXPECT_TRUE(inject({ "tx", "4" }));
        tx_send(0, frame);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(4) | ECR_TEC::set(132));
        EXPECT_EQ(rd(REG_PSR) & 0xff, 0x0fu | PSR_EW | PSR_EP);
        EXPECT_EQ(take_ir(), IR_PED | IR_TC | IR_EP);

        // error passive nodes always send ESI
        can.clear();
        tx_send(0, frame);
        frame.esi = true;
        expect_sent(frame);
        EXPECT_EQ(rd(REG_ECR), ECR_TEC::set(131));
    }

    void test_bus_off() {
        setup_and_start();

        can_frame frame = make_frame(0x68);
        EXPECT_TRUE(inject({ "tx", "32" }));
        tx_write(0, frame);
        wr(REG_TXBAR, 1);
        wait(bits(79 * 32 + 1));

        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(rd(REG_CCCR), CCCR_INIT) << "bus_off must set INIT";
        EXPECT_EQ(rd(REG_PSR), 0x703u | PSR_BO | PSR_EP | PSR_EW);
        EXPECT_EQ(rd(REG_ECR), ECR_CEL::set(33) | ECR_TEC::set(255));
        EXPECT_EQ(take_ir(), IR_PEA | IR_BO | IR_EP | IR_EW);
        EXPECT_EQ(rd(REG_TXBRP), 1u);

        // recovery takes 129 * 11 bit times once INIT is cleared
        wait(bits(2000));
        EXPECT_EQ(rd(REG_PSR) & PSR_BO, PSR_BO);
        start();
        wait(bits(129 * 11) - sc_time(1, SC_NS));
        EXPECT_EQ(rd(REG_PSR), 0x707u | PSR_BO | PSR_EP | PSR_EW);
        EXPECT_TRUE(can.frames.empty());

        // recovery starts over when it gets interrupted
        wr(REG_CCCR, CCCR_INIT);
        wait(bits(10));
        EXPECT_EQ(rd(REG_PSR) & PSR_BO, PSR_BO);
        start();
        wait(bits(129 * 11) + sc_time(1, SC_NS));
        EXPECT_EQ(rd(REG_PSR), 0x71du) << "expected bit0 error, transmitter";
        EXPECT_EQ(rd(REG_ECR), 0u);
        EXPECT_EQ(take_ir(), IR_BO | IR_EP | IR_EW);

        // pending transmission continues
        settle();
        expect_sent(frame);
        EXPECT_EQ(rd(REG_TXBRP), 0u);
    }

    void test_ram_failures() {
        can_frame frame = make_frame(0x1);

        // rx fifo
        setup();
        wr(REG_RXF0C, RAM_UNMAPPED | RXFC_FS::set(4));
        start();
        take_ir();
        rx(frame);
        EXPECT_EQ(take_ir(), IR_MRAF);
        EXPECT_EQ(rd(REG_RXF0S), 0u);

        // rx buffer
        config();
        ram_wr(RAM_STD_FILTERS, std_filter(0, 7, 0x1, 0));
        wr(REG_SIDFC, 1u << 16 | RAM_STD_FILTERS);
        wr(REG_RXBC, RAM_UNMAPPED);
        start();
        rx(frame);
        EXPECT_EQ(take_ir(), IR_MRAF);
        EXPECT_EQ(rd(REG_NDAT1), 0u);

        // debug message
        ram_wr(RAM_STD_FILTERS, std_filter(0, 7, 0x1, 1u << 9));
        rx(frame);
        EXPECT_EQ(take_ir(), IR_MRAF);
        EXPECT_EQ(rd(REG_RXF1S), 0u);

        // filter lists
        config();
        wr(REG_SIDFC, 1u << 16 | RAM_UNMAPPED);
        wr(REG_XIDFC, 1u << 16 | RAM_UNMAPPED);
        start();
        rx(frame);
        EXPECT_EQ(take_ir(), IR_MRAF);
        rx_xtd(0x1);
        EXPECT_EQ(take_ir(), IR_MRAF);

        // tx event fifo
        config();
        wr(REG_TXEFC, RAM_UNMAPPED | TXEFC_EFS::set(4));
        start();
        tx_send(0, frame, HDR1_EFC);
        expect_sent(frame);
        EXPECT_EQ(take_ir(), IR_TC | IR_MRAF);
        EXPECT_EQ(rd(REG_TXEFS), 0u);

        // tx buffer: failures lead to restricted operation
        config();
        wr(REG_TXBC, RAM_UNMAPPED | TXBC_NDTB::set(4));
        start();
        wr(REG_TXBAR, 1);
        settle();
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(take_ir(), IR_MRAF);
        EXPECT_EQ(rd(REG_CCCR), CCCR_ASM);
        EXPECT_EQ(rd(REG_TXBRP), 1u);

        // tx buffer: header of the last buffer is fine, its data is not
        u32 last = (u32)addr_msgram.length() - 8;
        config();
        wr(REG_TXBC, (last - ELEM_SIZE) | TXBC_NDTB::set(2));
        start();
        ram_wr(last, HDR0_ID_STD::set(0x2));
        ram_wr(last + 4, HDR1_DLC::set(8));
        wr(REG_TXBAR, 2);
        settle();
        EXPECT_TRUE(can.frames.empty());
        EXPECT_EQ(take_ir(), IR_MRAF);
        EXPECT_EQ(rd(REG_CCCR), CCCR_ASM);
    }

    void test_commands() {
        stringstream ss;
        EXPECT_FALSE(m_can.execute("inject_error", { "up", "1" }, ss));
        EXPECT_FALSE(m_can.execute("inject_error", { "tx", "1", "0" }, ss));
        EXPECT_FALSE(m_can.execute("inject_error", { "tx", "1", "7" }, ss));
        EXPECT_FALSE(m_can.execute("inject_error", { "rx", "1" }, ss));
        EXPECT_TRUE(m_can.execute("inject_error", { "tx", "1" }, ss));
        EXPECT_FALSE(ss.str().empty());
        EXPECT_EQ(rd(REG_ECR), 0u);
    }
};

TEST(can, m_can) {
    m_can_bench test("m_can_bench");
    sc_core::sc_start();
}
