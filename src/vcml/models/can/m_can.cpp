/******************************************************************************
 *                                                                            *
 * Copyright (C) 2024 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/models/can/m_can.h"

namespace vcml {
namespace can {

typedef field<0, 8, u32> CREL_DAY;    // time stamp day
typedef field<8, 8, u32> CREL_MONTH;  // time stamp month
typedef field<16, 4, u32> CREL_YEAR;  // time stamp year
typedef field<24, 4, u32> CREL_MINOR; // step of core release
typedef field<28, 4, u32> CREL_MAJOR; // core release

constexpr u32 crel_reset(u32 major, u32 minor, u32 year, u32 month, u32 day) {
    return CREL_MAJOR::set(major) | CREL_MINOR::set(minor) |
           CREL_YEAR::set(year) | CREL_MONTH::set(month) | CREL_DAY::set(day);
}

enum crel_bits : u32 {
    CREL_RESET_3_3_0 = crel_reset(3, 3, 2, 4, 1),
};

enum endn_bits : u32 { ENDN_RESET = 0x87654321 };

typedef field<0, 4, u32> DBTP_DSJW;   // data (re)sync jump width
typedef field<4, 4, u32> DBTP_DTSEG2; // data time segment after sample pt
typedef field<8, 5, u32> DBTP_DTSEG1; // data time segment before sample pt
typedef field<16, 5, u32> DBTP_DBRP;  // data bit rate prescaler

enum dbtp_bits : u32 {
    DBTP_TDC = bit(23), // transmitter delay compensation
    DBTP_RESET = 0xa << 8 | 0x3 << 4 | 0x3 << 0,
    DBTP_MASK = DBTP_DSJW::MASK | DBTP_DTSEG2::MASK | DBTP_DTSEG1::MASK |
                DBTP_DBRP::MASK | DBTP_TDC,
};

typedef field<5, 2, u32> TEST_TX;     // control of transmit pin
typedef field<8, 5, u32> TEST_TXBNP;  // tx buffer number prepared
typedef field<16, 5, u32> TEST_TXBNS; // tx buffer number started

enum test_bits : u32 {
    TEST_LBCK = bit(4),  // loop back mode
    TEST_RX = bit(7),    // receive pin
    TEST_PVAL = bit(13), // prepared valid
    TEST_SVAL = bit(21), // started valid
    TEST_MASK = TEST_LBCK | TEST_TX::MASK,
};

typedef field<0, 8, u32> RWD_WDC; // watchdog configuration
typedef field<8, 8, u32> RWD_WDV; // watchdog value

enum cccr_bits : u32 {
    CCCR_INIT = bit(0),  // initialization
    CCCR_CCE = bit(1),   // configuration change enable
    CCCR_ASM = bit(2),   // restricted operation mode
    CCCR_CSA = bit(3),   // clock stop acknowledge
    CCCR_CSR = bit(4),   // clock stop request
    CCCR_MON = bit(5),   // bus monitoring mode
    CCCR_DAR = bit(6),   // disable automatic retransmission
    CCCR_TEST = bit(7),  // test mode enable
    CCCR_FDOE = bit(8),  // fd operation enable
    CCCR_BRSE = bit(9),  // bit rate switch enable
    CCCR_UTSU = bit(10), // use timestamping unit (no tsu: fixed to zero)
    CCCR_WMM = bit(11),  // wide message marker
    CCCR_PXHD = bit(12), // protocol exception handling disable
    CCCR_EFBI = bit(13), // edge filtering during bus integration
    CCCR_TXP = bit(14),  // transmit pause
    CCCR_NISO = bit(15), // non iso operation

    CCCR_RESET = CCCR_INIT,

    // bits that can only be set in configuration mode, but cleared anytime
    CCCR_PROTECTED_SET = CCCR_ASM | CCCR_MON | CCCR_TEST,

    // bits that can only be changed in configuration mode
    CCCR_PROTECTED = CCCR_PROTECTED_SET | CCCR_DAR | CCCR_FDOE | CCCR_BRSE |
                     CCCR_WMM | CCCR_PXHD | CCCR_EFBI | CCCR_TXP | CCCR_NISO,
};

typedef field<0, 7, u32> NBTP_NTSEG2; // nominal time segment after sample pt
typedef field<8, 8, u32> NBTP_NTSEG1; // nominal time segment before sample pt
typedef field<16, 9, u32> NBTP_NBRP;  // nominal bit rate prescaler
typedef field<25, 7, u32> NBTP_NSJW;  // nominal (re)sync jump width

enum nbtp_bits : u32 {
    NBTP_RESET = 0x3 << 25 | 0xa << 8 | 0x3 << 0,
    NBTP_MASK = NBTP_NTSEG2::MASK | NBTP_NTSEG1::MASK | NBTP_NBRP::MASK |
                NBTP_NSJW::MASK,
};

typedef field<0, 2, u32> TSCC_TSS;  // timestamp select
typedef field<16, 4, u32> TSCC_TCP; // timestamp counter prescaler

enum tscc_bits : u32 {
    TSCC_TSS_INTERNAL = 1,
    TSCC_MASK = TSCC_TSS::MASK | TSCC_TCP::MASK,
};

typedef field<1, 2, u32> TOCC_TOS;   // timeout select
typedef field<16, 16, u32> TOCC_TOP; // timeout period

enum tocc_bits : u32 {
    TOCC_ETOC = bit(0), // timeout counter enabled
    TOCC_TOS_CONTINUOUS = 0,
    TOCC_TOS_TXEFIFO = 1,
    TOCC_TOS_RXFIFO0 = 2,
    TOCC_TOS_RXFIFO1 = 3,
    TOCC_RESET = 0xffffu << 16,
    TOCC_MASK = TOCC_ETOC | TOCC_TOS::MASK | TOCC_TOP::MASK,
};

enum tocv_bits : u32 { TOCV_RESET = 0xffff };

typedef field<0, 8, u32> ECR_TEC;  // transmit error counter
typedef field<8, 8, u32> ECR_REC;  // receive error counter (including RP)
typedef field<16, 8, u32> ECR_CEL; // can error logging

enum error_limits : u32 {
    LIMIT_ERROR_WARNING = 96,
    LIMIT_ERROR_PASSIVE = 128,
    LIMIT_BUS_OFF = 256,
};

typedef field<0, 3, u32> PSR_LEC;   // last error code
typedef field<3, 2, u32> PSR_ACT;   // activity
typedef field<8, 3, u32> PSR_DLEC;  // data phase last error code
typedef field<16, 7, u32> PSR_TDCV; // transmitter delay compensation value

enum psr_bits : u32 {
    PSR_EP = bit(5),    // error passive
    PSR_EW = bit(6),    // warning status
    PSR_BO = bit(7),    // bus_off status
    PSR_RESI = bit(11), // esi flag of last received can fd msg
    PSR_RBRS = bit(12), // brs flag of last received can fd msg
    PSR_RFDF = bit(13), // received a can fd message
    PSR_PXE = bit(14),  // protocol exception event

    PSR_RESET = 0x7 << 0 | 0x7 << 8,
    PSR_RESET_ON_READ = PSR_RESI | PSR_RBRS | PSR_RFDF | PSR_PXE,
};

enum psr_act : u32 {
    ACT_SYNC = 0,
    ACT_IDLE = 1,
    ACT_RX = 2,
    ACT_TX = 3,
};

enum psr_lec : u32 {
    LEC_NONE = 0,
    LEC_STUFF = 1,
    LEC_FORM = 2,
    LEC_ACK = 3,
    LEC_BIT1 = 4,
    LEC_BIT0 = 5,
    LEC_CRC = 6,
    LEC_NO_CHANGE = 7,
};

typedef field<0, 7, u32> TDCR_TDCF; // tx delay compensation filter window
typedef field<8, 7, u32> TDCR_TDCO; // tx delay compensation ssp offset

enum tdcr_bits : u32 {
    TDCR_MASK = TDCR_TDCF::MASK | TDCR_TDCO::MASK,
};

enum ir_bits : u32 {
    IR_RF0N = bit(0),  // rx fifo 0 new message
    IR_RF0W = bit(1),  // rx fifo 0 watermark reached
    IR_RF0F = bit(2),  // rx fifo 0 full
    IR_RF0L = bit(3),  // rx fifo 0 message lost
    IR_RF1N = bit(4),  // rx fifo 1 new message
    IR_RF1W = bit(5),  // rx fifo 1 watermark reached
    IR_RF1F = bit(6),  // rx fifo 1 full
    IR_RF1L = bit(7),  // rx fifo 1 message lost
    IR_HPM = bit(8),   // high priority message
    IR_TC = bit(9),    // transmission completed
    IR_TCF = bit(10),  // transmission cancellation finished
    IR_TFE = bit(11),  // tx fifo empty
    IR_TEFN = bit(12), // tx event fifo new entry
    IR_TEFW = bit(13), // tx event fifo watermark reached
    IR_TEFF = bit(14), // tx event fifo full
    IR_TEFL = bit(15), // tx event fifo element lost
    IR_TSW = bit(16),  // timestamp wraparound
    IR_MRAF = bit(17), // message ram access failure
    IR_TOO = bit(18),  // timeout occurred
    IR_DRX = bit(19),  // message stored to dedicated rx buffer
    IR_BEC = bit(20),  // bit error corrected
    IR_BEU = bit(21),  // bit error uncorrected
    IR_ELO = bit(22),  // error logging overflow
    IR_EP = bit(23),   // error passive
    IR_EW = bit(24),   // warning status
    IR_BO = bit(25),   // bus_off status
    IR_WDI = bit(26),  // watchdog interrupt
    IR_PEA = bit(27),  // protocol error in arbitration phase
    IR_PED = bit(28),  // protocol error in data phase
    IR_ARA = bit(29),  // access to reserved address
    IR_MASK = bitmask(30),
};

enum ile_bits : u32 {
    ILE_EINT0 = bit(0), // enable interrupt line 0
    ILE_EINT1 = bit(1), // enable interrupt line 1
    ILE_MASK = ILE_EINT0 | ILE_EINT1,
};

typedef field<2, 2, u32> GFC_ANFE; // accept non-matching frames extended
typedef field<4, 2, u32> GFC_ANFS; // accept non-matching frames standard

enum gfc_bits : u32 {
    GFC_RRFE = bit(0), // reject remote frames extended
    GFC_RRFS = bit(1), // reject remote frames standard
    GFC_MASK = GFC_RRFE | GFC_RRFS | GFC_ANFE::MASK | GFC_ANFS::MASK,
};

typedef field<0, 16, u32> SIDFC_FLSSA; // filter list standard start address
typedef field<16, 8, u32> SIDFC_LSS;   // list size standard

enum sidfc_bits : u32 {
    SIDFC_MASK = (SIDFC_FLSSA::MASK & ~3u) | SIDFC_LSS::MASK,
};

typedef field<0, 16, u32> XIDFC_FLESA; // filter list extended start address
typedef field<16, 7, u32> XIDFC_LSE;   // list size extended

enum xidfc_bits : u32 {
    XIDFC_MASK = (XIDFC_FLESA::MASK & ~3u) | XIDFC_LSE::MASK,
};

enum xidam_bits : u32 {
    XIDAM_EIDM = bitmask(29), // extended id mask
    XIDAM_RESET = 0x1fffffff,
    XIDAM_MASK = XIDAM_EIDM,
};

typedef field<0, 6, u32> HPMS_BIDX; // buffer idx
typedef field<6, 2, u32> HPMS_MSI;  // message storage indicator
typedef field<8, 7, u32> HPMS_FIDX; // filter idx

enum hpms_bits : u32 {
    HPMS_FLST = bit(15), // filter list
    HPMS_MSI_NONE = 0,
    HPMS_MSI_LOST = 1,
    HPMS_MSI_FIFO0 = 2,
    HPMS_MSI_FIFO1 = 3,
};

typedef field<0, 16, u32> RXFC_FSA; // rx fifo start address
typedef field<16, 7, u32> RXFC_FS;  // rx fifo max elems
typedef field<24, 7, u32> RXFC_FWM; // rx fifo watermark

enum rxfc_bits : u32 {  // rxf0c/rxf1c
    RXFC_FOM = bit(31), // rx fifo operation mode (0: block, 1: overwrite)
    RXFC_MASK = (RXFC_FSA::MASK & ~3u) | RXFC_FS::MASK | RXFC_FWM::MASK |
                RXFC_FOM,
};

typedef field<0, 7, u32> RXFS_FFL;   // rx fifo fill lvl
typedef field<8, 6, u32> RXFS_FGI;   // rx fifo get idx
typedef field<16, 6, u32> RXFS_FPI;  // rx fifo put idx
typedef field<30, 2, u32> RXF1S_DMS; // debug message status

enum rxfs_bits : u32 {  // rxf0s/rxf1s
    RXFS_FF = bit(24),  // rx fifo full
    RXFS_RFL = bit(25), // rx fifo message lost
};

enum rxf1s_dms : u32 {
    DMS_IDLE = 0,
    DMS_A = 1,
    DMS_AB = 2,
    DMS_ABC = 3,
};

enum rxfa_bits : u32 {     // rxf0a/rxf1a
    RXFA_FAI = bitmask(6), // rx fifo acknowledge idx
};

enum rxbc_bits : u32 {
    RXBC_RBSA = bitmask(16), // rx buffer start address
    RXBC_MASK = RXBC_RBSA & ~3u,
};

typedef field<0, 3, u32> RXESC_F0DS; // rx fifo 0 data field size
typedef field<4, 3, u32> RXESC_F1DS; // rx fifo 1 data field size
typedef field<8, 3, u32> RXESC_RBDS; // rx buffer data field size

enum rxesc_bits : u32 {
    RXESC_MASK = RXESC_F0DS::MASK | RXESC_F1DS::MASK | RXESC_RBDS::MASK,
};

typedef field<0, 16, u32> TXBC_TBSA; // tx buffers start address
typedef field<16, 6, u32> TXBC_NDTB; // number of dedicated tx buffers
typedef field<24, 6, u32> TXBC_TFQS; // transmit fifo/queue size

enum txbc_bits : u32 {
    TXBC_TFQM = bit(30), // tx fifo/queue mode
    TXBC_MASK = (TXBC_TBSA::MASK & ~3u) | TXBC_NDTB::MASK | TXBC_TFQS::MASK |
                TXBC_TFQM,
};

typedef field<0, 6, u32> TXFQS_TFFL;   // tx fifo free lvl
typedef field<8, 5, u32> TXFQS_TFGI;   // tx fifo get idx
typedef field<16, 5, u32> TXFQS_TFQPI; // tx fifo/queue put idx

enum txfqs_bits : u32 {
    TXFQS_TFQF = bit(21), // tx fifo/queue full
};

typedef field<0, 3, u32> TXESC_TBDS; // tx buffer data field size

enum txesc_bits : u32 {
    TXESC_MASK = TXESC_TBDS::MASK,
};

typedef field<0, 16, u32> TXEFC_EFSA; // tx event fifo start address
typedef field<16, 6, u32> TXEFC_EFS;  // tx event fifo size
typedef field<24, 6, u32> TXEFC_EFWM; // tx event fifo watermark

enum txefc_bits : u32 {
    TXEFC_MASK = (TXEFC_EFSA::MASK & ~3u) | TXEFC_EFS::MASK | TXEFC_EFWM::MASK,
};

typedef field<0, 6, u32> TXEFS_EFFL;  // tx event fifo fill lvl
typedef field<8, 5, u32> TXEFS_EFGI;  // tx event fifo get idx
typedef field<16, 5, u32> TXEFS_EFPI; // tx event fifo put idx

enum txefs_bits : u32 {
    TXEFS_EFF = bit(24),  // tx event fifo full
    TXEFS_TEFL = bit(25), // tx event fifo element lost
};

enum txefa_bits : u32 {
    TXEFA_EFAI = bitmask(5), // tx event fifo acknowledge idx
};

// message ram: common header fields of rx, tx and tx event elements
typedef field<0, 29, u32> BUF_HDR0_ID_XTD;  // frame id extended
typedef field<18, 11, u32> BUF_HDR0_ID_STD; // frame id standard

enum buf_hdr0_bits : u32 {
    BUF_HDR0_RTR = bit(29), // remote transmission request
    BUF_HDR0_XTD = bit(30), // extended identifier
    BUF_HDR0_ESI = bit(31), // error state indicator
};

typedef field<0, 16, u32> BUF_HDR1_TS;   // timestamp (rx and tx event)
typedef field<8, 8, u32> BUF_HDR1_MM_HI; // message marker high (tx, tx event)
typedef field<16, 4, u32> BUF_HDR1_DLC;  // data length code
typedef field<24, 8, u32> BUF_HDR1_MM;   // message marker (tx, tx event)

enum buf_hdr1_bits : u32 {
    BUF_HDR1_BRS = bit(20), // bit rate switch
    BUF_HDR1_FDF = bit(21), // fd format
};

enum tx_buf_t1_bits : u32 {
    TXBUF_T1_TSCE = bit(22), // timestamp capture enable for tsu
    TXBUF_T1_EFC = bit(23),  // tx event fifo control
};

typedef field<22, 2, u32> TXEFF_E1_ET; // event type

enum tx_event_type : u32 {
    TXEFF_ET_TX = 1,        // tx event
    TXEFF_ET_CANCELLED = 2, // transmission in spite of cancellation
};

typedef field<24, 7, u32> RXBUF_R1_FIDX; // filter idx

enum rx_buf_r1_bits : u32 {
    RXBUF_R1_ANMF = bit(31), // accepted non-matching frame
};

// message ram: filter elements
typedef field<0, 11, u32> SFE_SFID2;  // standard filter id 2
typedef field<16, 11, u32> SFE_SFID1; // standard filter id 1
typedef field<27, 3, u32> SFE_SFEC;   // standard filter element config
typedef field<30, 2, u32> SFE_SFT;    // standard filter type

typedef field<0, 29, u32> EFE_EFID; // extended filter id 1/2
typedef field<29, 3, u32> EFE_EFEC; // extended filter element config
typedef field<30, 2, u32> EFE_EFT;  // extended filter type

typedef field<0, 6, u32> FID2_BUFIDX; // rx buffer index
typedef field<9, 2, u32> FID2_DEBUG;  // debug message selector

enum filter_type : u32 {
    FILTER_RANGE = 0,
    FILTER_DUAL = 1,
    FILTER_CLASSIC = 2,
    FILTER_RANGE_NO_XIDAM = 3, // extended filters only, disabled for standard
};

enum filter_config : u32 {
    FEC_DISABLED = 0,
    FEC_FIFO0 = 1,
    FEC_FIFO1 = 2,
    FEC_REJECT = 3,
    FEC_PRIO = 4,
    FEC_PRIO_FIFO0 = 5,
    FEC_PRIO_FIFO1 = 6,
    FEC_BUFFER = 7,
};

constexpr u32 MAX_TX_BUFS = 32;
constexpr u32 MAX_TX_EVENTS = 32;
constexpr u32 MAX_RX_FIFO_ELEMS = 64;
constexpr u32 MAX_STD_FILTERS = 128;
constexpr u32 MAX_XTD_FILTERS = 64;

constexpr size_t TX_BUF_ELEM_HDR_SZ = 8;
constexpr size_t TX_EFIFO_ELEM_SZ = 8;
constexpr size_t RX_BUF_ELEM_HDR_SZ = 8;

constexpr u64 REGISTER_SPACE_SIZE = 0x200;

constexpr u8 TX_PADDING_BYTE = 0xcc;

constexpr u64 BUS_OFF_RECOVERY_BITS = 129 * 11;
constexpr u64 TRANSMIT_PAUSE_BITS = 2;

static size_t elem_data_size(u32 code) {
    return dlc2len(code + 8); // 8, 12, 16, 20, 24, 32, 48, 64
}

static sc_time times(const sc_time& t, u64 n) {
    return time_from_value(t.value() * n);
}

static u32 frame_hdr0(const can_frame& frame) {
    u32 hdr = 0;
    if (frame.eff) {
        set_field<BUF_HDR0_ID_XTD>(hdr, frame.id());
        hdr |= BUF_HDR0_XTD;
    } else {
        set_field<BUF_HDR0_ID_STD>(hdr, frame.id());
    }

    if (frame.rtr)
        hdr |= BUF_HDR0_RTR;
    if (frame.esi)
        hdr |= BUF_HDR0_ESI;
    return hdr;
}

static u32 frame_hdr1(const can_frame& frame) {
    u32 hdr = BUF_HDR1_DLC::set(frame.dlc);
    if (frame.fdf)
        hdr |= BUF_HDR1_FDF;
    if (frame.brs)
        hdr |= BUF_HDR1_BRS;
    return hdr;
}

bool m_can::is_init() const {
    return cccr & CCCR_INIT;
}

bool m_can::is_cfg_allowed() const {
    return (cccr & CCCR_CCE) && (cccr & CCCR_INIT);
}

sc_time m_can::nominal_bit_time() const {
    u64 tq = nbtp.get_field<NBTP_NBRP>() + 1;
    u64 n = nbtp.get_field<NBTP_NTSEG1>() + nbtp.get_field<NBTP_NTSEG2>() + 3;
    return times(clock_cycle(), tq * n);
}

sc_time m_can::data_bit_time() const {
    u64 tq = dbtp.get_field<DBTP_DBRP>() + 1;
    u64 n = dbtp.get_field<DBTP_DTSEG1>() + dbtp.get_field<DBTP_DTSEG2>() + 3;
    return times(clock_cycle(), tq * n);
}

sc_time m_can::counter_period() const {
    return times(nominal_bit_time(), tscc.get_field<TSCC_TCP>() + 1);
}

sc_time m_can::frame_time(const can_frame& frame) const {
    // approximation: stuff bits are not taken into account
    u64 nbytes = frame.length();
    sc_time nbt = nominal_bit_time();
    if (!frame.fdf)
        return times(nbt, (frame.eff ? 67 : 47) + 8 * nbytes);

    u64 crc = nbytes > 16 ? 27 : 22;
    sc_time dbt = frame.brs ? data_bit_time() : nbt;
    return times(nbt, frame.eff ? 48 : 29) + times(dbt, 5 + 8 * nbytes + crc);
}

void m_can::tsc_sync() {
    if (!m_tsc_running)
        return;

    u64 n = (sc_time_stamp() - m_tsc_start).value() / m_tsc_period.value();
    m_tsc_val = (u16)(m_tsc_val + n);
    m_tsc_start += times(m_tsc_period, n);
}

void m_can::tsc_update() {
    tsc_sync();
    m_tswev.cancel();

    bool was_running = m_tsc_running;
    sc_time period = counter_period();
    bool internal = tscc.get_field<TSCC_TSS>() == TSCC_TSS_INTERNAL;
    if (!internal)
        m_tsc_val = 0;

    m_tsc_running = internal && !is_init() && period != SC_ZERO_TIME;
    if (!m_tsc_running)
        return;

    if (!was_running || period != m_tsc_period)
        m_tsc_start = sc_time_stamp();

    m_tsc_period = period;
    sc_time elapsed = sc_time_stamp() - m_tsc_start;
    m_tswev.notify(times(m_tsc_period, 0x10000 - m_tsc_val) - elapsed);
}

void m_can::tsc_wrap() {
    tsc_sync();
    if (m_tsc_running && m_tsc_val == 0)
        raise_irq(IR_TSW);
    tsc_update();
}

u16 m_can::timestamp() {
    tsc_sync();
    return m_tsc_val;
}

u32 m_can::toc_fifo_fill() const {
    switch (tocc.get_field<TOCC_TOS>()) {
    case TOCC_TOS_TXEFIFO:
        return txefs.get_field<TXEFS_EFFL>();
    case TOCC_TOS_RXFIFO0:
        return rxf0s.get_field<RXFS_FFL>();
    case TOCC_TOS_RXFIFO1:
        return rxf1s.get_field<RXFS_FFL>();
    default:
        return 0;
    }
}

void m_can::toc_sync() {
    if (!m_toc_running)
        return;

    u64 n = (sc_time_stamp() - m_toc_start).value() / m_toc_period.value();
    m_toc_val = n >= m_toc_val ? 0 : (u16)(m_toc_val - n);
    m_toc_start += times(m_toc_period, n);
}

void m_can::toc_update() {
    toc_sync();
    m_tocev.cancel();

    bool was_running = m_toc_running;
    sc_time period = counter_period();
    bool continuous = tocc.get_field<TOCC_TOS>() == TOCC_TOS_CONTINUOUS;
    bool empty = !continuous && toc_fifo_fill() == 0;
    if (empty)
        m_toc_val = tocc.get_field<TOCC_TOP>();

    m_toc_running = (tocc & TOCC_ETOC) && !is_init() && !empty &&
                    m_toc_val > 0 && period != SC_ZERO_TIME;
    if (!m_toc_running)
        return;

    if (!was_running || period != m_toc_period)
        m_toc_start = sc_time_stamp();

    m_toc_period = period;
    sc_time elapsed = sc_time_stamp() - m_toc_start;
    m_tocev.notify(times(m_toc_period, m_toc_val) - elapsed);
}

void m_can::toc_expire() {
    toc_sync();
    if (!m_toc_running || m_toc_val > 0)
        return;

    raise_irq(IR_TOO);

    // continuous mode restarts immediately, fifo modes wait for the next
    // preset, which happens once the controlling fifo is empty again
    if (tocc.get_field<TOCC_TOS>() == TOCC_TOS_CONTINUOUS)
        m_toc_val = tocc.get_field<TOCC_TOP>();

    toc_update();
}

void m_can::cel_increment() {
    u32 cel = ecr.get_field<ECR_CEL>();
    if (cel == 0xff)
        raise_irq(IR_ELO);
    else
        ecr.set_field<ECR_CEL>(cel + 1);
}

void m_can::update_error_state() {
    u32 tec = ecr.get_field<ECR_TEC>();
    u32 rec = ecr.get_field<ECR_REC>();
    bool ew = tec >= LIMIT_ERROR_WARNING || rec >= LIMIT_ERROR_WARNING;
    bool ep = tec >= LIMIT_ERROR_PASSIVE || rec >= LIMIT_ERROR_PASSIVE;

    if (ew != !!(psr & PSR_EW)) {
        psr.set_bit<PSR_EW>(ew);
        raise_irq(IR_EW);
    }

    if (ep != !!(psr & PSR_EP)) {
        psr.set_bit<PSR_EP>(ep);
        raise_irq(IR_EP);
    }
}

void m_can::count_error(bool tx, u32 lec, bool data_phase) {
    if (data_phase) {
        psr.set_field<PSR_DLEC>(lec);
        raise_irq(IR_PED);
    } else {
        psr.set_field<PSR_LEC>(lec);
        raise_irq(IR_PEA);
    }

    bool bus_off = false;
    if (!(cccr & CCCR_ASM)) { // counters are frozen in restricted operation
        if (tx) {
            u32 tec = ecr.get_field<ECR_TEC>() + 8;
            bus_off = tec >= LIMIT_BUS_OFF;
            ecr.set_field<ECR_TEC>(min<u32>(tec, LIMIT_BUS_OFF - 1));
        } else {
            u32 rec = ecr.get_field<ECR_REC>() + 1;
            ecr.set_field<ECR_REC>(min<u32>(rec, LIMIT_ERROR_PASSIVE));
        }
    }

    cel_increment();
    update_error_state();

    if (bus_off && !(psr & PSR_BO)) {
        log_warn("entering bus_off state");
        cel_increment();
        psr |= PSR_BO;
        raise_irq(IR_BO);
        cccr |= CCCR_INIT;
        init_changed();
    }
}

void m_can::bus_off_recover() {
    if (!(psr & PSR_BO) || is_init())
        return;

    log_debug("bus_off recovery sequence completed");
    ecr.set_field<ECR_TEC>(0);
    ecr.set_field<ECR_REC>(0);
    psr &= ~PSR_BO;
    psr.set_field<PSR_LEC>(LEC_BIT0);
    psr.set_field<PSR_ACT>(ACT_IDLE);
    raise_irq(IR_BO);
    update_error_state();
    m_txev.notify(SC_ZERO_TIME);
}

void m_can::cfg_enter() {
    hpms = 0;
    rxf0s = 0;
    rxf1s = 0;
    txbrp = 0;
    txbcr = 0;
    txbto = 0;
    txbcf = 0;
    txefs = 0;
    dma_req = false;
    tx_fifo_reset();
    m_toc_running = false;
    m_toc_val = tocc.get_field<TOCC_TOP>();
}

void m_can::init_changed() {
    m_boffev.cancel();

    if (is_init()) {
        tx_abort();
        psr.set_field<PSR_ACT>(ACT_SYNC);
        psr.set_field<PSR_TDCV>(0);
    } else if (psr & PSR_BO) {
        // bus_off recovery: wait for 129 occurrences of bus idle
        m_boffev.notify(times(nominal_bit_time(), BUS_OFF_RECOVERY_BITS));
    } else {
        psr.set_field<PSR_ACT>(ACT_IDLE);
        m_txev.notify(SC_ZERO_TIME);
    }

    tsc_update();
    toc_update();
}

void m_can::update_clock_stop() {
    if (!(cccr & CCCR_CSR)) {
        cccr &= ~CCCR_CSA;
        return;
    }

    if (cccr & CCCR_CSA)
        return;

    if (!is_init()) {
        if (m_tx_busy || (txbrp != 0u && tx_allowed()))
            return; // wait for pending transmissions to complete

        cccr |= CCCR_INIT;
        init_changed();
    }

    cccr |= CCCR_CSA;
}

u32 m_can::tx_dc_elems() const {
    return min<u32>(txbc.get_field<TXBC_NDTB>(), MAX_TX_BUFS);
}

u32 m_can::tx_fq_elems() const {
    u32 n = min<u32>(txbc.get_field<TXBC_TFQS>(), MAX_TX_BUFS);
    return min(n, MAX_TX_BUFS - tx_dc_elems());
}

u32 m_can::tx_buf_mask() const {
    return (u32)bitmask(tx_dc_elems() + tx_fq_elems());
}

u32 m_can::tx_fq_mask() const {
    return (u32)bitmask(tx_fq_elems(), tx_dc_elems());
}

bool m_can::tx_queue_mode() const {
    return txbc & TXBC_TFQM;
}

bool m_can::tx_held_in_reset() const {
    // bus monitoring mode cannot transmit, unless used for internal loopback
    return (cccr & CCCR_MON) && !(test & TEST_LBCK);
}

bool m_can::tx_allowed() const {
    return !is_init() && !(psr & PSR_BO) && !(cccr & CCCR_ASM) &&
           !tx_held_in_reset();
}

u64 m_can::tx_buf_addr(u32 idx) const {
    return msg_ram_addr.get().start + txbc.get_field<TXBC_TBSA>() +
           idx * (TX_BUF_ELEM_HDR_SZ + tx_buf_data_size());
}

size_t m_can::tx_buf_data_size() const {
    return elem_data_size(txesc.get_field<TXESC_TBDS>());
}

void m_can::tx_abort() {
    m_tx_gen++;
    if (sim_running())
        m_abortev.notify(SC_ZERO_TIME);
}

void m_can::tx_ram_failure(u32 idx) {
    log_warn("failed to read tx buffer %u, entering restricted operation",
             idx);
    cccr |= CCCR_ASM;
    raise_irq(IR_MRAF);
}

void m_can::tx_fifo_reset() {
    u32 first = tx_fq_elems() > 0 ? tx_dc_elems() : 0;
    txfqs.set_field<TXFQS_TFGI>(first);
    txfqs.set_field<TXFQS_TFQPI>(first);
    update_txfqs();
}

void m_can::tx_fifo_advance() {
    u32 size = tx_fq_elems();
    if (size == 0 || tx_queue_mode())
        return;

    u32 first = tx_dc_elems();
    u32 get = txfqs.get_field<TXFQS_TFGI>();
    if (txbrp & tx_fq_mask()) {
        while (!(txbrp & bit(get)))
            get = first + (get - first + 1) % size;
    } else {
        get = txfqs.get_field<TXFQS_TFQPI>();
    }

    txfqs.set_field<TXFQS_TFGI>(get);
}

void m_can::update_txfqs() {
    u32 size = tx_fq_elems();
    u32 first = tx_dc_elems();
    u32 pending = txbrp & tx_fq_mask();

    if (size == 0) {
        txfqs = 0;
        return;
    }

    if (tx_queue_mode()) {
        u32 avail = ~pending & tx_fq_mask();
        txfqs = TXFQS_TFQPI::set(avail ? (u32)ctz(avail) : first);
        txfqs.set_bit<TXFQS_TFQF>(!avail);
        return;
    }

    u32 get = txfqs.get_field<TXFQS_TFGI>();
    u32 put = txfqs.get_field<TXFQS_TFQPI>();
    u32 fill = 0;
    if (pending)
        fill = get == put ? size : (put + size - get) % size;

    txfqs.set_field<TXFQS_TFFL>(size - fill);
    txfqs.set_bit<TXFQS_TFQF>(fill == size);
}

bool m_can::tx_scan(u32& idx) {
    u32 candidates = txbrp & tx_buf_mask();
    if (!tx_queue_mode()) { // only the oldest tx fifo element takes part
        candidates &= ~tx_fq_mask();
        if (tx_fq_elems() > 0)
            candidates |= txbrp & bit(txfqs.get_field<TXFQS_TFGI>());
    }

    bool found = false;
    u64 best = 0;
    for (u32 i = 0; i < MAX_TX_BUFS; i++) {
        if (!(candidates & bit(i)))
            continue;

        u32 t0 = 0;
        if (failed(dma.readw(tx_buf_addr(i), t0))) {
            tx_ram_failure(i);
            return false;
        }

        // priority according to arbitration on the bus: lowest id first,
        // standard frames win against extended frames with the same base id
        u64 id = get_field<BUF_HDR0_ID_XTD>(t0);
        u64 prio = (id >> 18) << 19;
        if (t0 & BUF_HDR0_XTD)
            prio |= bit(18) | (id & bitmask(18));

        if (!found || prio < best) {
            found = true;
            best = prio;
            idx = i;
        }
    }

    return found;
}

bool m_can::tx_next() {
    u32 idx = 0;
    if (!tx_scan(idx))
        return false;

    u32 hdr[2] = {};
    u64 addr = tx_buf_addr(idx);
    if (failed(dma.readw(addr, hdr))) {
        tx_ram_failure(idx);
        return false;
    }

    can_frame tx{};
    tx.eff = !!(hdr[0] & BUF_HDR0_XTD);
    tx.canid = tx.eff ? get_field<BUF_HDR0_ID_XTD>(hdr[0])
                      : get_field<BUF_HDR0_ID_STD>(hdr[0]);
    tx.rtr = !!(hdr[0] & BUF_HDR0_RTR);
    tx.dlc = get_field<BUF_HDR1_DLC>(hdr[1]);

    // remote frames are always sent in classic format
    if ((cccr & CCCR_FDOE) && (hdr[1] & BUF_HDR1_FDF) && !tx.rtr) {
        tx.fdf = true;
        tx.brs = (cccr & CCCR_BRSE) && (hdr[1] & BUF_HDR1_BRS);
        tx.esi = (hdr[0] & BUF_HDR0_ESI) || (psr & PSR_EP);
    }

    if (!tx.rtr) {
        size_t len = tx.fdf ? dlc2len(tx.dlc) : min<size_t>(tx.dlc, 8);
        size_t avail = min(len, tx_buf_data_size());
        tx.data.assign(len, TX_PADDING_BYTE);
        if (avail > 0 && failed(dma.read(addr + TX_BUF_ELEM_HDR_SZ,
                                         tx.data.data(), avail))) {
            tx_ram_failure(idx);
            return false;
        }
    }

    test.set_field<TEST_TXBNP>(idx);
    test.set_field<TEST_TXBNS>(idx);
    test |= TEST_PVAL | TEST_SVAL;

    const u16 ts = timestamp(); // captured on start of frame
    const u64 gen = m_tx_gen;
    const sc_time duration = frame_time(tx);

    m_tx_busy = true;
    m_tx_idx = idx;
    psr.set_field<PSR_ACT>(ACT_TX);

    if (duration != SC_ZERO_TIME)
        wait(duration, m_abortev);

    m_tx_busy = false;
    if (gen != m_tx_gen)
        return false; // aborted, request remains pending

    psr.set_field<PSR_ACT>(ACT_IDLE);

    // all transmissions are cancelled automatically in DAR mode
    const bool cancelled = (txbcr & bit(idx)) || (cccr & CCCR_DAR);

    if (m_tx_errors > 0) {
        m_tx_errors--;
        log_debug("transmission of tx buffer %u failed", idx);
        count_error(true, m_tx_error_lec, tx.brs);
        if (cancelled)
            tx_finish(idx, false);
        return true;
    }

    if (test & TEST_LBCK)
        do_receive(tx);
    if (!(test & TEST_LBCK) || !(cccr & CCCR_MON))
        can_tx.send(tx);

    if (tx.brs)
        psr.set_field<PSR_DLEC>(LEC_NONE);
    else
        psr.set_field<PSR_LEC>(LEC_NONE);

    if (tx.fdf && (dbtp & DBTP_TDC))
        psr.set_field<PSR_TDCV>(tdcr.get_field<TDCR_TDCO>());

    u32 tec = ecr.get_field<ECR_TEC>();
    if (tec > 0) {
        ecr.set_field<ECR_TEC>(tec - 1);
        update_error_state();
    }

    if (hdr[1] & TXBUF_T1_EFC)
        tx_event(tx, hdr[1], ts, cancelled);

    txbto |= bit(idx);
    tx_finish(idx, true);
    if (txbtie & bit(idx))
        raise_irq(IR_TC);

    if (cccr & CCCR_TXP) {
        sc_time pause = times(nominal_bit_time(), TRANSMIT_PAUSE_BITS);
        if (pause != SC_ZERO_TIME)
            wait(pause, m_abortev);
    }

    return true;
}

void m_can::tx_finish(u32 idx, bool sent) {
    bool was_pending = txbrp & tx_fq_mask();
    bool cancelled = (txbcr & bit(idx)) || !sent;

    txbrp &= ~bit(idx);
    txbcr &= ~bit(idx);

    if (cancelled) {
        txbcf |= bit(idx);
        if (txbcie & bit(idx))
            raise_irq(IR_TCF);
    }

    tx_fifo_advance();
    update_txfqs();

    if (was_pending && !tx_queue_mode() && !(txbrp & tx_fq_mask()))
        raise_irq(IR_TFE);
}

void m_can::tx_event(const can_frame& tx, u32 t1, u16 ts, bool cancelled) {
    u32 nelem = tx_evfifo_elems();
    if (nelem == 0 || (txefs & TXEFS_EFF)) {
        txefs |= TXEFS_TEFL;
        raise_irq(IR_TEFL);
        return;
    }

    u32 elem[2] = { frame_hdr0(tx), frame_hdr1(tx) };
    set_field<BUF_HDR1_MM>(elem[1], get_field<BUF_HDR1_MM>(t1));
    set_field<TXEFF_E1_ET>(elem[1],
                           cancelled ? TXEFF_ET_CANCELLED : TXEFF_ET_TX);
    if (cccr & CCCR_WMM) // E1B: wide message marker replaces the timestamp
        set_field<BUF_HDR1_MM_HI>(elem[1], get_field<BUF_HDR1_MM_HI>(t1));
    else // E1A
        set_field<BUF_HDR1_TS>(elem[1], ts);

    u32 put_idx = txefs.get_field<TXEFS_EFPI>();
    u64 addr = msg_ram_addr.get().start + txefc.get_field<TXEFC_EFSA>() +
               put_idx * TX_EFIFO_ELEM_SZ;
    if (failed(dma.writew(addr, elem))) {
        log_warn("failed to write tx event to 0x%llx", addr);
        raise_irq(IR_MRAF);
        return;
    }

    u32 fill_lvl = txefs.get_field<TXEFS_EFFL>() + 1;
    txefs.set_field<TXEFS_EFPI>((put_idx + 1) % nelem);
    txefs.set_field<TXEFS_EFFL>(fill_lvl);

    u32 irqs = IR_TEFN;
    u32 watermark = txefc.get_field<TXEFC_EFWM>();
    if (watermark > 0 && watermark <= MAX_TX_EVENTS && fill_lvl == watermark)
        irqs |= IR_TEFW;

    if (fill_lvl >= nelem) {
        txefs |= TXEFS_EFF;
        irqs |= IR_TEFF;
    }

    raise_irq(irqs);
    toc_update();
}

u32 m_can::tx_evfifo_elems() const {
    return min<u32>(txefc.get_field<TXEFC_EFS>(), MAX_TX_EVENTS);
}

u32 m_can::rx_fifo_elems(size_t n) const {
    u32 nelem = (n ? rxf1c : rxf0c).get_field<RXFC_FS>();
    return min(nelem, MAX_RX_FIFO_ELEMS);
}

size_t m_can::rx_fifo_data_size(size_t n) const {
    return elem_data_size(n ? rxesc.get_field<RXESC_F1DS>()
                            : rxesc.get_field<RXESC_F0DS>());
}

size_t m_can::rx_buf_data_size() const {
    return elem_data_size(rxesc.get_field<RXESC_RBDS>());
}

void m_can::rx_fifo_ack(size_t n, u32 val) {
    reg<u32>& rxfs = n ? rxf1s : rxf0s;
    u32 nelem = rx_fifo_elems(n);
    u32 idx = val & RXFA_FAI;
    if (nelem == 0 || idx >= nelem)
        return;

    u32 get_idx = rxfs.get_field<RXFS_FGI>();
    u32 fill_lvl = rxfs.get_field<RXFS_FFL>();
    u32 count = (idx + nelem - get_idx) % nelem + 1;
    if (count > fill_lvl)
        return;

    rxfs.set_field<RXFS_FFL>(fill_lvl - count);
    rxfs.set_field<RXFS_FGI>((idx + 1) % nelem);
    rxfs &= ~RXFS_FF;
    toc_update();
}

void m_can::write_dbtp(u32 val) {
    if (is_cfg_allowed())
        dbtp = val & DBTP_MASK;
}

void m_can::write_test(u32 val) {
    if ((cccr & CCCR_TEST) && is_cfg_allowed())
        test = (test & ~TEST_MASK) | (val & TEST_MASK);
}

void m_can::write_rwd(u32 val) {
    if (is_cfg_allowed()) {
        // the message ram never stalls, so the counter rests at its start
        u32 wdc = get_field<RWD_WDC>(val);
        rwd = RWD_WDC::set(wdc) | RWD_WDV::set(wdc);
    }
}

void m_can::write_cccr(u32 val) {
    const u32 prev = cccr;
    u32 next = prev;

    if (is_cfg_allowed())
        next = (next & ~CCCR_PROTECTED) | (val & CCCR_PROTECTED);
    else
        next &= ~(~val & CCCR_PROTECTED_SET);

    next = (next & ~CCCR_CSR) | (val & CCCR_CSR);

    // CCE can only be changed while INIT is already set
    if (prev & CCCR_INIT)
        next = (next & ~CCCR_CCE) | (val & CCCR_CCE);

    // INIT is held at one while the clock stop is acknowledged
    if ((val & CCCR_INIT) || (prev & CCCR_CSA))
        next |= CCCR_INIT;
    else
        next &= ~(CCCR_INIT | CCCR_CCE);

    cccr = next;

    if (!(next & CCCR_TEST))
        test = 0;

    if ((next & CCCR_CCE) && !(prev & CCCR_CCE))
        cfg_enter();

    if (tx_held_in_reset()) {
        txbrp = 0;
        txbcr = 0;
        tx_fifo_reset();
    }

    if ((next ^ prev) & CCCR_INIT)
        init_changed();

    update_clock_stop();

    if (prev & ~next & (CCCR_MON | CCCR_ASM))
        m_txev.notify(SC_ZERO_TIME);
}

void m_can::write_nbtp(u32 val) {
    if (is_cfg_allowed())
        nbtp = val & NBTP_MASK;
}

void m_can::write_tscc(u32 val) {
    if (is_cfg_allowed()) {
        tscc = val & TSCC_MASK;
        tsc_update();
    }
}

void m_can::write_tscv(u32 val) {
    // any write clears the internal counter, wrap interrupt is not raised
    tsc_sync();
    m_tsc_val = 0;
    tsc_update();
}

void m_can::write_tocc(u32 val) {
    if (is_cfg_allowed()) {
        tocc = val & TOCC_MASK;
        toc_update();
    }
}

void m_can::write_tocv(u32 val) {
    // any write presets the counter, but only in continuous mode
    if (tocc.get_field<TOCC_TOS>() != TOCC_TOS_CONTINUOUS)
        return;

    toc_sync();
    m_toc_val = tocc.get_field<TOCC_TOP>();
    toc_update();
}

void m_can::write_tdcr(u32 val) {
    if (is_cfg_allowed())
        tdcr = val & TDCR_MASK;
}

void m_can::write_ir(u32 val) {
    ir &= ~val;

    if (val & IR_TEFL)
        txefs &= ~TXEFS_TEFL;
    if (val & IR_RF0L)
        rxf0s &= ~RXFS_RFL;
    if (val & IR_RF1L)
        rxf1s &= ~RXFS_RFL;

    update_irq();
}

void m_can::write_ie(u32 val) {
    ie = val & IR_MASK;
    update_irq();
}

void m_can::write_ils(u32 val) {
    ils = val & IR_MASK;
    update_irq();
}

void m_can::write_ile(u32 val) {
    ile = val & ILE_MASK;
    update_irq();
}

void m_can::write_gfc(u32 val) {
    if (is_cfg_allowed())
        gfc = val & GFC_MASK;
}

void m_can::write_sidfc(u32 val) {
    if (is_cfg_allowed())
        sidfc = val & SIDFC_MASK;
}

void m_can::write_xidfc(u32 val) {
    if (is_cfg_allowed())
        xidfc = val & XIDFC_MASK;
}

void m_can::write_xidam(u32 val) {
    if (is_cfg_allowed())
        xidam = val & XIDAM_MASK;
}

void m_can::write_rxf0c(u32 val) {
    if (is_cfg_allowed())
        rxf0c = val & RXFC_MASK;
}

void m_can::write_rxf0a(u32 val) {
    rxf0a = val & RXFA_FAI;
    rx_fifo_ack(0, val);
}

void m_can::write_rxf1a(u32 val) {
    rxf1a = val & RXFA_FAI;
    rx_fifo_ack(1, val);
}

void m_can::write_ndat1(u32 val) {
    ndat1 &= ~val;
}

void m_can::write_ndat2(u32 val) {
    ndat2 &= ~val;
}

void m_can::write_rxbc(u32 val) {
    if (is_cfg_allowed())
        rxbc = val & RXBC_MASK;
}

void m_can::write_rxf1c(u32 val) {
    if (is_cfg_allowed())
        rxf1c = val & RXFC_MASK;
}

void m_can::write_rxesc(u32 val) {
    if (is_cfg_allowed())
        rxesc = val & RXESC_MASK;
}

void m_can::write_txbc(u32 val) {
    if (is_cfg_allowed()) {
        txbc = val & TXBC_MASK;
        tx_fifo_reset();
    }
}

void m_can::write_txesc(u32 val) {
    if (is_cfg_allowed())
        txesc = val & TXESC_MASK;
}

void m_can::write_txbar(u32 val) {
    if ((cccr & CCCR_CCE) || tx_held_in_reset())
        return;

    // requests for buffers with pending requests are ignored
    u32 add = val & tx_buf_mask() & ~txbrp;
    if (!add)
        return;

    txbto &= ~add;
    txbcf &= ~add;
    txbrp |= add;

    u32 size = tx_fq_elems();
    if (size > 0 && !tx_queue_mode()) {
        u32 first = tx_dc_elems();
        u32 put = txfqs.get_field<TXFQS_TFQPI>();
        u32 num = (u32)popcnt(add & tx_fq_mask());
        put = first + (put - first + num) % size;
        txfqs.set_field<TXFQS_TFQPI>(put);
    }

    update_txfqs();
    m_txev.notify(SC_ZERO_TIME);
}

void m_can::write_txbcr(u32 val) {
    if (cccr & CCCR_CCE)
        return;

    u32 cancel = val & tx_buf_mask();
    if (m_tx_busy && (cancel & bit(m_tx_idx))) {
        // cancellation is deferred until the ongoing transmission ended
        txbcr |= bit(m_tx_idx);
        cancel &= ~bit(m_tx_idx);
    }

    if (!cancel)
        return;

    bool was_pending = txbrp & tx_fq_mask();
    txbrp &= ~cancel;
    txbcf |= cancel;

    tx_fifo_advance();
    update_txfqs();

    u32 irqs = 0;
    if (txbcie & cancel)
        irqs |= IR_TCF;
    if (was_pending && !tx_queue_mode() && !(txbrp & tx_fq_mask()))
        irqs |= IR_TFE;
    if (irqs)
        raise_irq(irqs);

    m_txev.notify(SC_ZERO_TIME);
}

void m_can::write_txefc(u32 val) {
    if (is_cfg_allowed())
        txefc = val & TXEFC_MASK;
}

void m_can::write_txefa(u32 val) {
    u32 nelem = tx_evfifo_elems();
    u32 idx = val & TXEFA_EFAI;
    txefa = idx;
    if (nelem == 0 || idx >= nelem)
        return;

    u32 get_idx = txefs.get_field<TXEFS_EFGI>();
    u32 fill_lvl = txefs.get_field<TXEFS_EFFL>();
    u32 count = (idx + nelem - get_idx) % nelem + 1;
    if (count > fill_lvl)
        return;

    txefs.set_field<TXEFS_EFFL>(fill_lvl - count);
    txefs.set_field<TXEFS_EFGI>((idx + 1) % nelem);
    txefs &= ~TXEFS_EFF;
    toc_update();
}

u32 m_can::read_test() {
    // the bus is recessive, unless the tx pin is forced to dominant
    bool dominant = test.get_field<TEST_TX>() == 2;
    return dominant ? test & ~TEST_RX : test | TEST_RX;
}

u32 m_can::read_tscv() {
    return timestamp();
}

u32 m_can::read_tocv() {
    toc_sync();
    return m_toc_val;
}

u32 m_can::read_ecr(bool debug) {
    u32 val = ecr;
    if (!debug)
        ecr.set_field<ECR_CEL>(0);
    return val;
}

u32 m_can::read_psr(bool debug) {
    u32 val = psr;
    if (!debug) {
        psr &= ~PSR_RESET_ON_READ;
        psr.set_field<PSR_LEC>(LEC_NO_CHANGE);
        psr.set_field<PSR_DLEC>(LEC_NO_CHANGE);
    }

    return val;
}

void m_can::raise_irq(u32 val) {
    ir |= val & IR_MASK;

    if (val & IR_TEFL)
        txefs |= TXEFS_TEFL;
    if (val & IR_RF0L)
        rxf0s |= RXFS_RFL;
    if (val & IR_RF1L)
        rxf1s |= RXFS_RFL;

    update_irq();
}

void m_can::update_irq() {
    u32 pending = ir & ie;
    irq0 = (ile & ILE_EINT0) && (pending & ~ils);
    irq1 = (ile & ILE_EINT1) && (pending & ils);
}

void m_can::tx_thread() {
    while (true) {
        wait(m_txev);

        while (tx_allowed() && txbrp != 0u) {
            if (!tx_next())
                break;
        }

        update_clock_stop();
    }
}

static bool rx_filter_match(u32 type, u32 id, u32 id1, u32 id2) {
    switch (type) {
    case FILTER_RANGE:
        return id >= id1 && id <= id2;
    case FILTER_DUAL:
        return id == id1 || id == id2;
    case FILTER_CLASSIC:
        return (id & id2) == (id1 & id2);
    default:
        return false;
    }
}

bool m_can::rx_buffer_busy(u32 idx) const {
    const reg<u32>& ndat = idx < 32 ? ndat1 : ndat2;
    return ndat & bit(idx % 32);
}

bool m_can::rx_apply_fec(u32 fec, u32 id2, rx_match& m) const {
    switch (fec) {
    case FEC_FIFO0:
    case FEC_PRIO_FIFO0:
        m.target = RX_FIFO0;
        break;

    case FEC_FIFO1:
    case FEC_PRIO_FIFO1:
        m.target = RX_FIFO1;
        break;

    case FEC_BUFFER:
        m.bufidx = get_field<FID2_BUFIDX>(id2);
        m.dbg = get_field<FID2_DEBUG>(id2);
        if (m.dbg) {
            // debug messages are locked while the dma request is active
            if (rxf1s.get_field<RXF1S_DMS>() == DMS_ABC)
                return false;
            m.target = RX_DEBUG;
        } else {
            if (rx_buffer_busy(m.bufidx))
                return false;
            m.target = RX_BUFFER;
        }
        break;

    case FEC_REJECT:
    case FEC_PRIO:
    default:
        m.target = RX_REJECT;
        break;
    }

    m.hpm = fec >= FEC_PRIO && fec <= FEC_PRIO_FIFO1;
    return true;
}

bool m_can::rx_filter(const can_frame& rx, rx_match& m) {
    m = {};
    m.flst = rx.eff;

    u64 base = msg_ram_addr.get().start;
    u32 id = rx.id();

    if (!rx.eff) {
        if (rx.rtr && (gfc & GFC_RRFS))
            return true;

        u32 lss = min<u32>(sidfc.get_field<SIDFC_LSS>(), MAX_STD_FILTERS);
        u64 addr = base + sidfc.get_field<SIDFC_FLSSA>();
        for (u32 i = 0; i < lss; i++, addr += 4) {
            u32 f = 0;
            if (failed(dma.readw(addr, f)))
                return false;

            u32 sft = get_field<SFE_SFT>(f);
            u32 sfec = get_field<SFE_SFEC>(f);
            u32 id1 = get_field<SFE_SFID1>(f);
            u32 id2 = get_field<SFE_SFID2>(f);

            if (sfec == FEC_DISABLED)
                continue;

            if (sfec == FEC_BUFFER) { // filter type is ignored
                if (id != id1)
                    continue;
            } else if (!rx_filter_match(sft, id, id1, id2)) {
                continue;
            }

            if (rx_apply_fec(sfec, id2, m)) {
                m.fidx = i;
                return true;
            }
        }

        m = {};
        m.anmf = true;
        switch (gfc.get_field<GFC_ANFS>()) {
        case 0:
            m.target = RX_FIFO0;
            break;
        case 1:
            m.target = RX_FIFO1;
            break;
        default:
            m.target = RX_REJECT;
            break;
        }

        return true;
    }

    if (rx.rtr && (gfc & GFC_RRFE))
        return true;

    u32 lse = min<u32>(xidfc.get_field<XIDFC_LSE>(), MAX_XTD_FILTERS);
    u64 addr = base + xidfc.get_field<XIDFC_FLESA>();
    for (u32 i = 0; i < lse; i++, addr += 8) {
        u32 f[2] = {};
        if (failed(dma.readw(addr, f)))
            return false;

        u32 efec = get_field<EFE_EFEC>(f[0]);
        u32 eft = get_field<EFE_EFT>(f[1]);
        u32 id1 = get_field<EFE_EFID>(f[0]);
        u32 id2 = get_field<EFE_EFID>(f[1]);

        if (efec == FEC_DISABLED)
            continue;

        if (efec == FEC_BUFFER) { // filter type is ignored
            if ((id & xidam) != id1)
                continue;
        } else if (eft == FILTER_RANGE_NO_XIDAM) {
            if (!rx_filter_match(FILTER_RANGE, id, id1, id2))
                continue;
        } else if (!rx_filter_match(eft, id & xidam, id1, id2)) {
            continue;
        }

        if (rx_apply_fec(efec, id2, m)) {
            m.fidx = i;
            return true;
        }
    }

    m = {};
    m.flst = true;
    m.anmf = true;
    switch (gfc.get_field<GFC_ANFE>()) {
    case 0:
        m.target = RX_FIFO0;
        break;
    case 1:
        m.target = RX_FIFO1;
        break;
    default:
        m.target = RX_REJECT;
        break;
    }

    return true;
}

bool m_can::rx_store(u64 addr, size_t datasz, const can_frame& rx,
                     const rx_match& m, u16 ts) {
    u32 hdr[2] = { frame_hdr0(rx), frame_hdr1(rx) };
    set_field<BUF_HDR1_TS>(hdr[1], ts);
    if (m.anmf)
        hdr[1] |= RXBUF_R1_ANMF;
    else
        set_field<RXBUF_R1_FIDX>(hdr[1], m.fidx);

    // data is stored in words, excess data bytes are ignored
    size_t nbytes = min(datasz, rx.data.size());
    vector<u8> data((nbytes + 3) & ~3ull, 0);
    if (nbytes > 0)
        memcpy(data.data(), rx.data.data(), nbytes);

    if (failed(dma.writew(addr, hdr)) ||
        (!data.empty() && failed(dma.write(addr + RX_BUF_ELEM_HDR_SZ,
                                           data.data(), data.size())))) {
        log_warn("failed to store received message at 0x%llx", addr);
        raise_irq(IR_MRAF);
        return false;
    }

    return true;
}

bool m_can::rx_store_fifo(size_t n, const can_frame& rx, const rx_match& m,
                          u16 ts) {
    reg<u32>& rxfc = n ? rxf1c : rxf0c;
    reg<u32>& rxfs = n ? rxf1s : rxf0s;
    size_t datasz = rx_fifo_data_size(n);
    u32 irq_new = n ? IR_RF1N : IR_RF0N;
    u32 irq_wm = n ? IR_RF1W : IR_RF0W;
    u32 irq_full = n ? IR_RF1F : IR_RF0F;
    u32 irq_lost = n ? IR_RF1L : IR_RF0L;

    u32 nelem = rx_fifo_elems(n);
    u32 fill_lvl = rxfs.get_field<RXFS_FFL>();
    u32 get_idx = rxfs.get_field<RXFS_FGI>();
    bool overwrite = false;

    if (fill_lvl >= nelem) {
        if (nelem == 0 || !(rxfc & RXFC_FOM)) {
            raise_irq(irq_lost);
            return false;
        }

        overwrite = true;
    }

    u32 put_idx = rxfs.get_field<RXFS_FPI>();
    u64 addr = msg_ram_addr.get().start + rxfc.get_field<RXFC_FSA>() +
               put_idx * (RX_BUF_ELEM_HDR_SZ + datasz);
    if (!rx_store(addr, datasz, rx, m, ts))
        return false;

    if (overwrite) { // oldest message gets dropped
        rxfs.set_field<RXFS_FGI>((get_idx + 1) % nelem);
        fill_lvl--;
    }

    rxfs.set_field<RXFS_FPI>((put_idx + 1) % nelem);
    rxfs.set_field<RXFS_FFL>(++fill_lvl);

    u32 irqs = irq_new;
    u32 watermark = rxfc.get_field<RXFC_FWM>();
    if (watermark > 0 && watermark <= MAX_RX_FIFO_ELEMS &&
        fill_lvl == watermark && !overwrite) {
        irqs |= irq_wm;
    }

    if (fill_lvl >= nelem) {
        if (!(rxfs & RXFS_FF))
            irqs |= irq_full;
        rxfs |= RXFS_FF;
    }

    raise_irq(irqs);
    toc_update();
    return true;
}

bool m_can::rx_store_buffer(const can_frame& rx, const rx_match& m, u16 ts) {
    size_t datasz = rx_buf_data_size();
    u64 addr = msg_ram_addr.get().start + (rxbc & RXBC_RBSA) +
               m.bufidx * (RX_BUF_ELEM_HDR_SZ + datasz);
    if (!rx_store(addr, datasz, rx, m, ts))
        return false;

    reg<u32>& ndat = m.bufidx < 32 ? ndat1 : ndat2;
    ndat |= bit(m.bufidx % 32);
    raise_irq(IR_DRX);
    return true;
}

void m_can::rx_store_debug(const can_frame& rx, const rx_match& m, u16 ts) {
    // debug messages A, B and C must arrive in order, m.dbg holds 1, 2 or 3
    u32 dms = rxf1s.get_field<RXF1S_DMS>();
    bool repeat_a = dms == DMS_A && m.dbg == DMS_A;
    if (m.dbg != dms + 1 && !repeat_a) {
        log_debug("unexpected debug message, restarting sequence");
        rxf1s.set_field<RXF1S_DMS>(DMS_IDLE);
        return;
    }

    // new data flags and IR.DRX are not set for debug messages
    size_t datasz = rx_buf_data_size();
    u64 addr = msg_ram_addr.get().start + (rxbc & RXBC_RBSA) +
               m.bufidx * (RX_BUF_ELEM_HDR_SZ + datasz);
    if (!rx_store(addr, datasz, rx, m, ts))
        return;

    rxf1s.set_field<RXF1S_DMS>(m.dbg);
    if (m.dbg == DMS_ABC)
        dma_req = true;
}

void m_can::rx_process(const can_frame& rx) {
    if (is_init()) {
        log_debug("rx disabled, frame dropped");
        return;
    }

    if (rx.is_canxl()) {
        log_debug("can xl is not supported, frame dropped");
        return;
    }

    // fd frames are seen as form errors when fd operation is disabled
    if (rx.err || (rx.fdf && !(cccr & CCCR_FDOE))) {
        count_error(false, LEC_FORM, false);
        return;
    }

    const u16 ts = timestamp();

    if (rx.fdf) {
        psr |= PSR_RFDF;
        psr.set_bit<PSR_RBRS>(rx.brs);
        psr.set_bit<PSR_RESI>(rx.esi);
    }

    if (rx.fdf && rx.brs)
        psr.set_field<PSR_DLEC>(LEC_NONE);
    else
        psr.set_field<PSR_LEC>(LEC_NONE);

    u32 rec = ecr.get_field<ECR_REC>();
    if (rec > 0) {
        ecr.set_field<ECR_REC>(rec - 1);
        update_error_state();
    }

    rx_match m;
    if (!rx_filter(rx, m)) {
        log_warn("failed to read rx filter elements");
        raise_irq(IR_MRAF);
        return;
    }

    bool stored = false;
    switch (m.target) {
    case RX_FIFO0:
        stored = rx_store_fifo(0, rx, m, ts);
        break;
    case RX_FIFO1:
        stored = rx_store_fifo(1, rx, m, ts);
        break;
    case RX_BUFFER:
        stored = rx_store_buffer(rx, m, ts);
        break;
    case RX_DEBUG:
        rx_store_debug(rx, m, ts);
        break;
    case RX_REJECT:
    default:
        break;
    }

    if (!m.hpm)
        return;

    u32 msi = HPMS_MSI_NONE;
    u32 bidx = 0;
    if (m.target == RX_FIFO0 || m.target == RX_FIFO1) {
        size_t n = m.target == RX_FIFO1 ? 1 : 0;
        u32 nelem = rx_fifo_elems(n);
        msi = HPMS_MSI_LOST;
        if (stored) {
            u32 put_idx = (n ? rxf1s : rxf0s).get_field<RXFS_FPI>();
            msi = n ? HPMS_MSI_FIFO1 : HPMS_MSI_FIFO0;
            bidx = (put_idx + nelem - 1) % nelem;
        }
    }

    hpms = HPMS_BIDX::set(bidx) | HPMS_MSI::set(msi) | HPMS_FIDX::set(m.fidx);
    if (m.flst)
        hpms |= HPMS_FLST;
    raise_irq(IR_HPM);
}

void m_can::rx_thread() {
    while (true) {
        wait(m_rxev);

        can_frame rx{};
        while (can_rx_pop(rx))
            rx_process(rx);
    }
}

void m_can::do_receive(can_frame& rx) {
    can_host::can_receive(rx); // queues a copy
    m_rxev.notify(SC_ZERO_TIME);
}

bool m_can::cmd_inject_error(const vector<string>& args, ostream& os) {
    bool tx = args[0] == "tx";
    if (!tx && args[0] != "rx") {
        os << "invalid direction '" << args[0] << "', use 'tx' or 'rx'";
        return false;
    }

    u32 count = from_string<u32>(args[1]);
    u32 lec = tx ? LEC_ACK : LEC_CRC;
    if (args.size() > 2)
        lec = from_string<u32>(args[2]);

    if (lec < LEC_STUFF || lec > LEC_CRC) {
        os << "invalid error code " << lec << ", use 1..6";
        return false;
    }

    if (tx) {
        m_tx_errors += count;
        m_tx_error_lec = lec;
        os << "next " << m_tx_errors << " transmissions will fail";
        return true;
    }

    if (is_init()) {
        os << "controller is not on the bus";
        return false;
    }

    for (u32 i = 0; i < count && !is_init(); i++)
        count_error(false, lec, false);

    os << "injected " << count << " receive errors";
    return true;
}

m_can::m_can(const sc_module_name& nm, const range& msg_ram):
    peripheral(nm),
    m_tx_busy(false),
    m_tx_idx(0),
    m_tx_gen(0),
    m_tx_errors(0),
    m_tx_error_lec(LEC_ACK),
    m_tsc_val(0),
    m_tsc_running(false),
    m_tsc_start(),
    m_tsc_period(),
    m_toc_val(TOCV_RESET),
    m_toc_running(false),
    m_toc_start(),
    m_toc_period(),
    m_txev("txev"),
    m_rxev("rxev"),
    m_abortev("abortev"),
    m_boffev("boffev"),
    m_tswev("tswev"),
    m_tocev("tocev"),
    crel("crel", 0x00, CREL_RESET_3_3_0),
    endn("endn", 0x04, ENDN_RESET),
    dbtp("dbtp", 0x0c, DBTP_RESET),
    test("test", 0x10, 0x00000000),
    rwd("rwd", 0x14, 0x00000000),
    cccr("cccr", 0x18, CCCR_RESET),
    nbtp("nbtp", 0x1c, NBTP_RESET),
    tscc("tscc", 0x20, 0x00000000),
    tscv("tscv", 0x24, 0x00000000),
    tocc("tocc", 0x28, TOCC_RESET),
    tocv("tocv", 0x2c, TOCV_RESET),
    ecr("ecr", 0x40, 0x00000000),
    psr("psr", 0x44, PSR_RESET),
    tdcr("tdcr", 0x48, 0x00000000),
    ir("ir", 0x50, 0x00000000),
    ie("ie", 0x54, 0x00000000),
    ils("ils", 0x58, 0x00000000),
    ile("ile", 0x5c, 0x00000000),
    gfc("gfc", 0x80, 0x00000000),
    sidfc("sidfc", 0x84, 0x00000000),
    xidfc("xidfc", 0x88, 0x00000000),
    xidam("xidam", 0x90, XIDAM_RESET),
    hpms("hpms", 0x94, 0x00000000),
    ndat1("ndat1", 0x98, 0x00000000),
    ndat2("ndat2", 0x9c, 0x00000000),
    rxf0c("rxf0c", 0xa0, 0x00000000),
    rxf0s("rxf0s", 0xa4, 0x00000000),
    rxf0a("rxf0a", 0xa8, 0x00000000),
    rxbc("rxbc", 0xac, 0x00000000),
    rxf1c("rxf1c", 0xb0, 0x00000000),
    rxf1s("rxf1s", 0xb4, 0x00000000),
    rxf1a("rxf1a", 0xb8, 0x00000000),
    rxesc("rxesc", 0xbc, 0x00000000),
    txbc("txbc", 0xc0, 0x00000000),
    txfqs("txfqs", 0xc4, 0x00000000),
    txesc("txesc", 0xc8, 0x00000000),
    txbrp("txbrp", 0xcc, 0x00000000),
    txbar("txbar", 0xd0, 0x00000000),
    txbcr("txbcr", 0xd4, 0x00000000),
    txbto("txbto", 0xd8, 0x00000000),
    txbcf("txbcf", 0xdc, 0x00000000),
    txbtie("txbtie", 0xe0, 0x00000000),
    txbcie("txbcie", 0xe4, 0x00000000),
    txefc("txefc", 0xf0, 0x00000000),
    txefs("txefs", 0xf4, 0x00000000),
    txefa("txefa", 0xf8, 0x00000000),
    msg_ram_addr("msg_ram_addr", msg_ram),
    irq0("irq0"),
    irq1("irq1"),
    in("in"),
    dma("dma"),
    dma_req("dma_req"),
    dma_ack("dma_ack"),
    can_tx("can_tx"),
    can_rx("can_rx") {
    crel.sync_never();
    crel.allow_read_only();

    endn.sync_never();
    endn.allow_read_only();

    dbtp.sync_always();
    dbtp.allow_read_write();
    dbtp.on_write(&m_can::write_dbtp);

    test.sync_always();
    test.allow_read_write();
    test.on_read(&m_can::read_test);
    test.no_writeback();
    test.on_write(&m_can::write_test);

    rwd.sync_always();
    rwd.allow_read_write();
    rwd.on_write(&m_can::write_rwd);

    cccr.sync_always();
    cccr.allow_read_write();
    cccr.on_write(&m_can::write_cccr);

    nbtp.sync_always();
    nbtp.allow_read_write();
    nbtp.on_write(&m_can::write_nbtp);

    tscc.sync_always();
    tscc.allow_read_write();
    tscc.on_write(&m_can::write_tscc);

    tscv.sync_always();
    tscv.allow_read_write();
    tscv.on_read(&m_can::read_tscv);
    tscv.on_write(&m_can::write_tscv);

    tocc.sync_always();
    tocc.allow_read_write();
    tocc.on_write(&m_can::write_tocc);

    tocv.sync_always();
    tocv.allow_read_write();
    tocv.on_read(&m_can::read_tocv);
    tocv.on_write(&m_can::write_tocv);

    ecr.sync_always();
    ecr.allow_read_only();
    ecr.on_read(&m_can::read_ecr);
    ecr.no_writeback();

    psr.sync_always();
    psr.allow_read_only();
    psr.on_read(&m_can::read_psr);
    psr.no_writeback();

    tdcr.sync_always();
    tdcr.allow_read_write();
    tdcr.on_write(&m_can::write_tdcr);

    ir.sync_always();
    ir.allow_read_write();
    ir.on_write(&m_can::write_ir);

    ie.sync_always();
    ie.allow_read_write();
    ie.on_write(&m_can::write_ie);

    ils.sync_always();
    ils.allow_read_write();
    ils.on_write(&m_can::write_ils);

    ile.sync_always();
    ile.allow_read_write();
    ile.on_write(&m_can::write_ile);

    gfc.sync_always();
    gfc.allow_read_write();
    gfc.on_write(&m_can::write_gfc);

    sidfc.sync_always();
    sidfc.allow_read_write();
    sidfc.on_write(&m_can::write_sidfc);

    xidfc.sync_always();
    xidfc.allow_read_write();
    xidfc.on_write(&m_can::write_xidfc);

    xidam.sync_always();
    xidam.allow_read_write();
    xidam.on_write(&m_can::write_xidam);

    hpms.sync_on_read();
    hpms.allow_read_only();

    ndat1.sync_always();
    ndat1.allow_read_write();
    ndat1.on_write(&m_can::write_ndat1);

    ndat2.sync_always();
    ndat2.allow_read_write();
    ndat2.on_write(&m_can::write_ndat2);

    rxf0c.sync_always();
    rxf0c.allow_read_write();
    rxf0c.on_write(&m_can::write_rxf0c);

    rxf0s.sync_always();
    rxf0s.allow_read_only();

    rxf0a.sync_always();
    rxf0a.allow_read_write();
    rxf0a.on_write(&m_can::write_rxf0a);

    rxbc.sync_always();
    rxbc.allow_read_write();
    rxbc.on_write(&m_can::write_rxbc);

    rxf1c.sync_always();
    rxf1c.allow_read_write();
    rxf1c.on_write(&m_can::write_rxf1c);

    rxf1s.sync_always();
    rxf1s.allow_read_only();

    rxf1a.sync_always();
    rxf1a.allow_read_write();
    rxf1a.on_write(&m_can::write_rxf1a);

    rxesc.sync_always();
    rxesc.allow_read_write();
    rxesc.on_write(&m_can::write_rxesc);

    txbc.sync_always();
    txbc.allow_read_write();
    txbc.on_write(&m_can::write_txbc);

    txfqs.sync_on_read();
    txfqs.allow_read_only();

    txesc.sync_always();
    txesc.allow_read_write();
    txesc.on_write(&m_can::write_txesc);

    txbrp.sync_on_read();
    txbrp.allow_read_only();

    txbar.sync_always();
    txbar.allow_read_write();
    txbar.on_write(&m_can::write_txbar);

    txbcr.sync_always();
    txbcr.allow_read_write();
    txbcr.on_write(&m_can::write_txbcr);

    txbto.sync_on_read();
    txbto.allow_read_only();

    txbcf.sync_on_read();
    txbcf.allow_read_only();

    txbtie.sync_always();
    txbtie.allow_read_write();

    txbcie.sync_always();
    txbcie.allow_read_write();

    txefc.sync_always();
    txefc.allow_read_write();
    txefc.on_write(&m_can::write_txefc);

    txefs.sync_on_read();
    txefs.allow_read_only();

    txefa.sync_always();
    txefa.allow_read_write();
    txefa.on_write(&m_can::write_txefa);

    register_command("inject_error", 2, &m_can::cmd_inject_error,
                     "inject_error <tx|rx> <count> [lec]: let the next "
                     "<count> transmissions fail or report <count> receive "
                     "errors using last error code <lec> (1..6)");

    SC_HAS_PROCESS(m_can);
    SC_THREAD(tx_thread);
    SC_THREAD(rx_thread);

    SC_METHOD(bus_off_recover);
    sensitive << m_boffev;
    dont_initialize();

    SC_METHOD(tsc_wrap);
    sensitive << m_tswev;
    dont_initialize();

    SC_METHOD(toc_expire);
    sensitive << m_tocev;
    dont_initialize();
}

m_can::~m_can() {
    // nothing to do
}

void m_can::reset() {
    peripheral::reset();

    m_tx_busy = false;
    m_tx_idx = 0;
    m_tx_errors = 0;
    m_tx_error_lec = LEC_ACK;

    m_tsc_val = 0;
    m_tsc_running = false;
    m_toc_val = TOCV_RESET;
    m_toc_running = false;

    m_txev.cancel();
    m_rxev.cancel();
    m_boffev.cancel();
    m_tswev.cancel();
    m_tocev.cancel();
    tx_abort();

    can_frame frame{};
    while (can_rx_pop(frame))
        continue;

    dma_req = false;
    update_irq();
}

void m_can::before_end_of_elaboration() {
    peripheral::before_end_of_elaboration();

    // debug on can is optional
    if (!dma_req.is_bound())
        dma_req.stub();
    if (!dma_ack.is_bound())
        dma_ack.stub();
}

tlm_response_status m_can::read(const range& addr, void* data,
                                const tlm_sbi& info) {
    if (addr.end >= REGISTER_SPACE_SIZE)
        return TLM_ADDRESS_ERROR_RESPONSE;

    memset(data, 0, addr.length());
    if (!info.is_debug)
        raise_irq(IR_ARA);
    return TLM_OK_RESPONSE;
}

tlm_response_status m_can::write(const range& addr, const void* data,
                                 const tlm_sbi& info) {
    if (addr.end >= REGISTER_SPACE_SIZE)
        return TLM_ADDRESS_ERROR_RESPONSE;

    if (!info.is_debug)
        raise_irq(IR_ARA);
    return TLM_OK_RESPONSE;
}

void m_can::handle_clock_update(hz_t oldclk, hz_t newclk) {
    peripheral::handle_clock_update(oldclk, newclk);
    tsc_update();
    toc_update();
}

void m_can::gpio_notify(const gpio_target_socket& socket, bool state) {
    if (&socket != &dma_ack || !state)
        return;

    // dma transfer completed, ready for the next set of debug messages
    if (rxf1s.get_field<RXF1S_DMS>() == DMS_ABC) {
        rxf1s.set_field<RXF1S_DMS>(DMS_IDLE);
        dma_req = false;
    }
}

void m_can::can_receive(const can_target_socket& socket, can_frame& rx) {
    if (test & TEST_LBCK) {
        log_debug("dropped rx packet because loop back mode is enabled");
        return;
    }

    do_receive(rx);
}

VCML_EXPORT_MODEL(vcml::can::m_can, name, args) {
    range msgram{ 0, 0x3fff };
    if (!args.empty())
        msgram = from_string<range>(args[0]);
    return new m_can(name, msgram);
}

} // namespace can
} // namespace vcml
