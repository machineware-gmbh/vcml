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

enum crel_bits : u32 {
    CREL_DAY = bitmask(8),         // time stamp day
    CREL_MON = bitmask(8, 8),      // time stamp month
    CREL_YEAR = bitmask(4, 16),    // time stamp year
    CREL_SUBSTEP = bitmask(4, 20), // sub-step of core release
    CREL_STEP = bitmask(4, 24),    // step of core release
    CREL_REL = bitmask(4, 28),     // core release

    // Core release: 3.3.0, time stamp: 01/04/2 (dd/mm/y)
    CREL_RESET = 0x3 << 28 | 0x3 << 24 | 0x2 << 16 | 0x4 << 8 | 0x1 << 0
};

enum endn_bits : u32 {
    ENDN_ETV = bitmask(32), // endianess test val
    ENDN_RESET = 0x87654321
};

enum dbtp_bits : u32 {
    DBTP_DSJW = bitmask(4),      // data (re)sync jump width
    DBTP_DTSEG2 = bitmask(4, 4), // data time segment after sample point
    DBTP_DTSEG1 = bitmask(5, 8), // data time segment before sample point
    DBTP_DBRP = bitmask(5, 16),  // data bit rate prescaler
    DBTP_TDC = bit(23),          // transmitter delay compensation

    DBTP_RESET = 0xa << 8 | 0x3 << 4 | 0x3 << 0,
    DBTP_MASK = DBTP_DSJW | DBTP_DTSEG2 | DBTP_DTSEG1 | DBTP_DBRP
};

enum test_bits : u32 {
    TEST_LBCK = bit(4),          // loop back mode
    TEST_TX = bitmask(2, 5),     // control of transmit pin
    TEST_RX = bit(7),            // receive pin
    TEST_TXBNP = bitmask(5, 8),  // tx buffer number prepared
    TEST_PVAL = bit(13),         // prepared valid
    TEST_TXBNS = bitmask(5, 16), // tx buffer number started
    TEST_SVAL = bit(21),         // started value

    TEST_MASK = TEST_LBCK | TEST_TX
};

enum rwd_bits : u32 {
    RWD_WDC = bitmask(8),    // watchdog cfg
    RWD_WDV = bitmask(8, 8), // watchdog value
    RWD_MASK = RWD_WDV
};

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
    CCCR_UTSU = bit(10), // use timestamping unit
    CCCR_WMM = bit(11),  // wide message marker
    CCCR_PXHD = bit(12), // protocol exception handling disable
    CCCR_EFBI = bit(13), // edge filtering during bus integration
    CCCR_TXP = bit(14),  // transmit pause
    CCCR_NISO = bit(15), // non iso operation

    CCCR_RESET = bit(0),
    CCCR_MASK = CCCR_INIT | CCCR_CCE | CCCR_ASM | CCCR_CSR | CCCR_MON |
                CCCR_DAR | CCCR_TEST | CCCR_FDOE | CCCR_BRSE | CCCR_UTSU |
                CCCR_WMM | CCCR_PXHD | CCCR_EFBI | CCCR_TXP | CCCR_NISO
};

enum nbtp_bits : u32 {
    NBTP_NTSEG2 = bitmask(7),    // nominal time segemnt after sample point
    NBTP_NTSEG1 = bitmask(8, 8), // nominal time segment before sample pt
    NBTP_NBRP = bitmask(9, 16),  // nominal bit rate prescaler
    NBTP_NSJW = bitmask(7, 25),  // nominal (re)sync jump width

    NBTP_RESET = 0x3 << 25 | 0xa << 8 | 0x3 << 0,
    NBTP_MASK = NBTP_NTSEG2 | NBTP_NTSEG1 | NBTP_NBRP | NBTP_NSJW
};

enum tscc_bits : u32 {
    TSCC_TSS = bitmask(2),     // timestamp select
    TSCC_TCP = bitmask(4, 16), // timestamp counter prescaler

    TSCC_MASK = TSCC_TSS | TSCC_TCP
};

typedef field<0, 16, u32> TSCV_TSC; // timestamp counter

enum tscv_bits : u32 {
    TSCV_MASK = TSCV_TSC::MASK,
};

typedef field<1, 2, u32> TOCC_TOS;   // timeout select
typedef field<16, 16, u32> TOCC_TOP; // timeout period

enum tocc_bits : u32 {
    TOCC_ETOC = bit(0), // timeout counter enabled
    TOCC_RESET = 0xffff << 12,
    TOCC_MASK = TOCC_ETOC | TOCC_TOS::MASK | TOCC_TOP::MASK
};

typedef field<0, 16, u32> TOCV_TOC; // timeout counter

enum tocv_bits : u32 { TOCV_RESET = 0xffff << 0, TOCV_MASK = TOCV_TOC::MASK };

enum ecr_bits : u32 {
    ECR_TEC = bitmask(8),    // transmit error counter
    ECR_REC = bitmask(7, 8), // receive error counter
    ECR_RP = bit(15),        // receive error passive
    ECR_CEL = bitmask(8, 16) // cam error logging
};

enum psr_bits : u32 {
    PSR_LEC = bitmask(3),      // last error code
    PSR_ACT = bitmask(2, 3),   // activity
    PSR_EP = bit(5),           // error passive
    PSR_EW = bit(6),           // warning status
    PSR_BO = bit(7),           // bus_off status
    PSR_DLEC = bitmask(3, 8),  // data phase last error code
    PSR_RESI = bit(11),        // esi flag of last received can fd msg
    PSR_RBRS = bit(12),        // brs flag of last received can fd msg
    PSR_RFDF = bit(13),        // received a can fd message
    PSR_PXE = bit(14),         // protocol exception event
    PSR_TDCV = bitmask(7, 16), // transmitter delay compensation value

    PSR_RESET = 0x7 << 0 | 0x7 << 8,
    PSR_MASK = PSR_RESI | PSR_RBRS | PSR_RFDF | PSR_PXE,
};

enum tdcr_bits : u32 {
    TDCR_TDCF = bitmask(7),    // tx delay compensation filter window length
    TDCR_TDCO = bitmask(7, 8), // transmitter delay compensation ssp offset
    TDCR_MASK = TDCR_TDCF | TDCR_TDCO,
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
    IR_TEFL = bit(15), // tex event fifo element lost
    IR_TSW = bit(16),  // timestamp wraparound
    IR_MRAF = bit(17), // message ram access failure
    IR_TOO = bit(18),  // timeout occurred
    IR_DRX = bit(19),  // message stored to dedicated rx buffer
    IR_BEC = bit(20),  // bit error corrected
    IR_BEU = bit(21),  // bit error uncorrected
    IR_ELO = bit(22),  // error logging overflow
    IR_EP = bit(23),   // error passive
    IR_EW = bit(24),   // warning statue
    IR_BO = bit(25),   // bus_off status
    IR_WDI = bit(26),  // watchdog interrupt
    IR_PEA = bit(27),  // protocol error in arbitratio phase
    IR_PED = bit(28),  // protocol error in data phase
    IR_TOA = bit(29),  // access to reserved address
};

enum ile_bits : u32 {
    ILE_EINT0 = bit(0), // enable interrupt line 0
    ILE_EINT1 = bit(1), // enable interrupt line 1
    ILE_MASK = ILE_EINT0 | ILE_EINT1,
};

enum gfc_bits : u32 {
    GFC_RRFE = bit(0),        // reject remote frames extended
    GFC_RRFS = bit(1),        // reject remote frames standard
    GFC_ANFE = bitmask(2, 2), // accept non-matching frames extended
    GFC_ANFS = bitmask(2, 4), // accept non-matching frames standard

    GFC_MASK = GFC_RRFE | GFC_RRFS | GFC_ANFE | GFC_ANFS,
};

enum sidfc_bits : u32 {
    SIDFC_FLSSA = bitmask(16),  // filter list standard start address
    SIDFC_LSS = bitmask(8, 16), // list size standard

    SIDFC_MASK = (SIDFC_FLSSA & ~3u) | SIDFC_LSS,
};

enum xidfc_bits : u32 {
    XIDFC_FLESA = bitmask(16),  // filter list extended start address
    XIDFC_LSE = bitmask(7, 16), // list size extended
    XIDFC_MASK = (XIDFC_FLESA & ~3u) | XIDFC_LSE,
};

enum xidam_bits : u32 {
    XIDAM_EIDM = bitmask(29), // extended id mask
    XIDAM_RESET = 0x1fffffff,
    XIDAM_MASK = XIDAM_EIDM,
};

enum hpms_bits : u32 {
    HPMS_BIDX = bitmask(6),    // buffer idx
    HPMS_MSI = bitmask(2, 6),  // message storage indicator
    HPMS_FIDX = bitmask(7, 8), // filter idx
    HPMS_FLST = bit(15),       // filter list
};

typedef field<0, 16, u32> RXFC_FSA; // rx fifo start address
typedef field<16, 7, u32> RXFC_FS;  // rx fifo max elems
typedef field<24, 7, u32> RXFC_FWM; // rx fifo watermark

enum rxfc_bits : u32 {  // rxf0c/rxf1c
    RXFC_FOM = bit(31), // rx fifo operation mode (0: block, 1: overwrite)
    RXFC_MASK = (RXFC_FSA::MASK & ~3u) | RXFC_FS::MASK | RXFC_FWM::MASK |
                RXFC_FOM,
};

typedef field<0, 7, u32> RXFS_FFL;  // rx fifo fill lvl
typedef field<8, 6, u32> RXFS_FGI;  // rx fifo get idx
typedef field<16, 6, u32> RXFS_FPI; // rx fifo put idx

enum rxfs_bits : u32 {  // rxf0s/rxf1
    RXFS_FF = bit(24),  // rx fifo full
    RXFS_RFL = bit(25), // rx fifo message lost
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

enum txfqs_bits : u32 {
    TXFQS_TFFL = bitmask(6),      // tx fifo free lvl
    TXFQS_TFGI = bitmask(5, 8),   // tx fifo get idx
    TXFQS_TFQPI = bitmask(5, 16), // tx fifo/queue put idx
    TXFQS_TFQF = bit(21),         // tx fifo/queue full
};

typedef field<0, 3, u32> TXESC_TBDS;

enum txesc_bits : u32 {
    TXESC_TBDS_MASK = TXESC_TBDS::MASK, // tx buffer data field size
    TXESC_MASK = TXESC_TBDS_MASK,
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

// Message ram entry header fields
typedef field<0, 29, u32> BUF_HDR0_ID_XTD;  // frame id extended
typedef field<18, 11, u32> BUF_HDR0_ID_STD; // frame id standard

enum buf_hdr0_bits : u32 {
    BUF_HDR0_RTR = bit(29),
    BUF_HDR0_XTD = bit(30),
    BUF_HDR0_ESI = bit(31),
};

typedef field<8, 8, u32> BUF_HDR1_MM_HI;  // message marker high
typedef field<16, 4, u32> BUF_HDR1_DLC;   // data length code
typedef field<23, 8, u32> BUF_HDR1_MM_LO; // message marker low

enum buf_hdr1_bits : u32 {
    BUF_HDR1_BRS = bit(20),
    BUF_HDR1_FDF = bit(21),
};

enum tx_buf_t0_bits : u32 {
    TXBUF_T0_ID_XTD = BUF_HDR0_ID_XTD::MASK, // identifier extended
    TXBUF_T0_ID_STD = BUF_HDR0_ID_STD::MASK, // identifier standard
    TXBUF_T0_RTR = BUF_HDR0_RTR,             // remote transmission request
    TXBUF_T0_XTD = BUF_HDR0_XTD,             // extended identifier
    TXBUF_T0_ESI = BUF_HDR0_ESI,             // error state indicator
};

enum tx_buf_t1_bits : u32 {
    TXBUF_T1_MM_HI = BUF_HDR1_MM_HI::MASK, // message marker high
    TXBUF_T1_DLC = BUF_HDR1_DLC::MASK,     // data length code
    TXBUF_T1_BRS = BUF_HDR1_BRS,           // bit rate switch
    TXBUF_T1_FDF = BUF_HDR1_FDF,           // fd format
    TXBUF_T1_TSCE = bit(22),               // timestamp capture enable for tsu
    TXBUF_T1_EFC = bit(23),                // tx event fifo control
    TXBUF_T1_MM_LO = BUF_HDR1_MM_LO::MASK, // message marker low
};

enum tx_event_fifo_e0_bits : u32 {
    TXEFF_E0_ID_XTD = BUF_HDR0_ID_XTD::MASK, // identifier extended
    TXEFF_E0_ID_STD = BUF_HDR0_ID_STD::MASK, // identifier standard
};

enum tx_event_fifo_e1a_bits : u32 {
    TXEFF_E1A_TXTS = bitmask(15),           // tx timestamp
    TXEFF_E1A_DLC = BUF_HDR1_DLC::MASK,     // data length code
    TXEFF_E1A_BRS = BUF_HDR1_BRS,           // bit rate switch
    TXEFF_E1A_FDF = BUF_HDR1_FDF,           // fd format
    TXEFF_E1A_ET = bit(22),                 // event type
    TXEFF_E1A_MM_LO = BUF_HDR1_MM_LO::MASK, // message marker low
};

enum tx_event_fifo_e1b_bits : u32 {
    TXEFF_E1B_TXTSP = bitmask(3),           // tx timestamp pointer
    TXEFF_E1B_TSC = bit(4),                 // timestamp captured
    TXEFF_E1B_MM_HI = bitmask(8, 8),        // message marker high
    TXEFF_E1B_DLC = BUF_HDR1_DLC::MASK,     // data length code
    TXEFF_E1B_ET = bit(22),                 // event type
    TXEFF_E1B_MM_LO = BUF_HDR1_MM_LO::MASK, // message marker low
};

enum rx_buf_r0_bits : u32 {
    RXBUF_R0_ID_XTD = BUF_HDR0_ID_XTD::MASK, // identifier extended
    RXBUF_R0_ID_STD = BUF_HDR0_ID_STD::MASK, // identifier standard
};

typedef field<24, 7, u32> RXBUF_R1_FIDX; // filter idx

enum rx_buf_r1_bits : u32 {
    RXBUF_R1_ANMF = bit(31), // accepted non-matching frame
};

constexpr size_t TX_BUF_ELEM_HDR_SZ = 8;
constexpr size_t TX_EFIFO_ELEM_SZ = 8;
constexpr size_t RX_BUF_ELEM_HDR_SZ = 8;

bool m_can::is_cfg_allowed() const {
    return (cccr & CCCR_CCE) && (cccr & CCCR_INIT);
}

size_t m_can::get_tx_buf_elems() const {
    size_t tmp = get_tx_buf_dc_elems() + get_tx_buf_fq_elems();
    return tmp < 32 ? tmp : 32;
}

size_t m_can::get_tx_buf_fq_elems() const {
    size_t tmp = txbc.get_field<TXBC_TFQS>();
    return tmp < 32 ? tmp : 32;
}

size_t m_can::get_tx_buf_dc_elems() const {
    size_t tmp = txbc.get_field<TXBC_NDTB>();
    return tmp < 32 ? tmp : 32;
}

bool m_can::is_tx_mode_queue() const {
    return txbc & TXBC_TFQM;
}

size_t m_can::get_tx_evfifo_elems() const {
    size_t tmp = txefc.get_field<TXEFC_EFS>();
    return tmp < 32 ? tmp : 32;
}

void m_can::tx_evfifo_upd_fill_lvl() {
    size_t nelem = get_tx_evfifo_elems();
    if (nelem == 0)
        return;

    u8 get_idx = txefs.get_field<TXEFS_EFGI>();
    u8 put_idx = txefs.get_field<TXEFS_EFPI>();
    u8 fill_lvl = put_idx >= get_idx ? put_idx - get_idx
                                     : nelem - get_idx + put_idx;

    txefs.set_field<TXEFS_EFFL>(fill_lvl);

    const u8 watermark = txefc.get_field<TXEFC_EFWM>();
    if ((watermark > 0) && (watermark <= 32) && (fill_lvl >= watermark))
        raise_irq(IR_RF0W);

    if (fill_lvl >= nelem) {
        txefs |= TXEFS_EFF;
        raise_irq(IR_TEFF);
    } else {
        txefs &= ~TXEFS_EFF;
    }
}

size_t m_can::get_rx_fifo_elems(size_t n) const {
    size_t tmp = (n ? rxf1c : rxf0c).get_field<RXFC_FS>();
    return tmp < 64 ? tmp : 64;
}

void m_can::rx_fifo_ack(size_t n, u32 val) {
    reg<u32>& rxfs = n ? rxf1s : rxf0s;
    size_t nelem = get_rx_fifo_elems(n);
    size_t idx = val & RXFA_FAI;
    if (nelem == 0 || idx >= nelem)
        return;

    size_t get_idx = rxfs.get_field<RXFS_FGI>();
    size_t fill_lvl = rxfs.get_field<RXFS_FFL>();
    size_t count = (idx + nelem - get_idx) % nelem + 1;
    if (count > fill_lvl)
        return;

    rxfs.set_field<RXFS_FFL>(fill_lvl - count);
    rxfs.set_field<RXFS_FGI>((idx + 1) % nelem);
    rxfs &= ~RXFS_FF;
}

void m_can::write_dbtp(u32 val) {
    if (is_cfg_allowed())
        dbtp = val & DBTP_MASK;
}

void m_can::write_test(u32 val) {
    if (cccr & CCCR_TEST)
        test = val & TEST_MASK;
}

void m_can::write_rwd(u32 val) {
    if (is_cfg_allowed())
        rwd = val & RWD_MASK;
}

void m_can::write_cccr(u32 val) {
    cccr.set_bit<CCCR_INIT>(val & CCCR_INIT);
    cccr.set_bit<CCCR_CSR>(val & CCCR_CSR);
    if (val & CCCR_INIT) {
        m_tx_rx_enabled = false;
        cccr.set_bit<CCCR_CCE>(val & CCCR_CCE);
    } else {
        m_tx_rx_enabled = true;
        cccr.set_bit<CCCR_CCE>(false);
    }

    bool curr_cce = cccr & CCCR_CCE;
    bool new_cce = val & CCCR_CCE;
    if (new_cce && (new_cce != curr_cce)) {
        hpms.reset();
        rxf0s.reset();
        rxf1s.reset();
        txfqs.reset();
        txbrp.reset();
        txbto.reset();
        txbcf.reset();
        txefs.reset();
        tocv.set_field<TOCV_TOC>(tocc.get_field<TOCC_TOP>());
    }

    if (is_cfg_allowed()) {
        cccr = val & CCCR_MASK;
        if (!(val & CCCR_TEST))
            test.reset();
    }
}

void m_can::write_nbtp(u32 val) {
    if (is_cfg_allowed())
        nbtp = val & NBTP_MASK;
}

void m_can::write_tscc(u32 val) {
    if (is_cfg_allowed())
        tscc = val & TSCC_MASK;
}

void m_can::write_tscv(u32 val) {
    tscv.set_field<TSCV_TSC>();
}

void m_can::write_tocc(u32 val) {
    if (is_cfg_allowed())
        tocc = val & TOCC_MASK;
}

void m_can::write_tocv(u32 val) {
    tocv = (tocv & ~(val & TOCV_MASK)) | TOCV_RESET;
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
    if (is_cfg_allowed()) {
        rxesc = val & RXESC_MASK;

        m_rx_buf_elem_data_sz = dlc2len(rxesc.get_field<RXESC_RBDS>() + 8,
                                        false);
        m_rx_fifo0_elem_data_sz = dlc2len(rxesc.get_field<RXESC_F0DS>() + 8,
                                          false);
        m_rx_fifo1_elem_data_sz = dlc2len(rxesc.get_field<RXESC_F1DS>() + 8,
                                          false);
    }
}

void m_can::write_txbc(u32 val) {
    if (is_cfg_allowed())
        txbc = val & TXBC_MASK;
}

void m_can::write_txesc(u32 val) {
    if (is_cfg_allowed()) {
        txesc = val & TXESC_MASK;
        m_tx_buf_elem_data_sz = dlc2len(txesc.get_field<TXESC_TBDS>() + 8);
    }
}

void m_can::write_txbar(u32 val) {
    txbto &= ~val;
    txbar |= val;

    if (m_tx_rx_enabled)
        m_txev.notify(SC_ZERO_TIME);
}

void m_can::write_txbcr(u32 val) {
    if (cccr & CCCR_CCE)
        txbcr = val;
}

void m_can::write_txefc(u32 val) {
    if (is_cfg_allowed())
        txefc = val & TXEFC_MASK;
}

void m_can::write_txefa(u32 val) {
    size_t nelem = get_tx_evfifo_elems();

    if (nelem != 0) {
        txefa = (val & TXEFA_EFAI);
        txefs.set_field<TXEFS_EFGI>(((txefa & TXEFA_EFAI) + 1) % nelem);
        tx_evfifo_upd_fill_lvl();
    }
}

u32 m_can::read_ecr() {
    u32 val = ecr;
    ecr &= ~ECR_CEL;
    return val;
}

u32 m_can::read_psr() {
    u32 val = psr;
    psr &= ~PSR_MASK;
    return val;
}

void m_can::raise_irq(u32 val) {
    u32 enabled_irqs = val & ie;
    ir |= enabled_irqs;
    update_irq();
}

void m_can::update_irq() {
    irq0 = (ile & ILE_EINT0) && (~ils & ir & ie);
    irq1 = (ile & ILE_EINT1) && (ils & ir & ie);
}

void m_can::add_txevent(const u32 tx_buf_elem_hdr[2]) {
    size_t nelem = get_tx_evfifo_elems();
    if (nelem == 0)
        return;

    if (txefs & TXEFS_EFF) {
        txefs |= TXEFS_TEFL;
        raise_irq(IR_TEFL);
        return;
    }

    u8 put_idx = txefs.get_field<TXEFS_EFPI>();
    u64 addr = msg_ram_addr.get().start + txefc.get_field<TXEFC_EFSA>() +
               put_idx * TX_EFIFO_ELEM_SZ;

    u32 tx_efifo_elem[2] = {};
    tx_efifo_elem[0] = tx_buf_elem_hdr[0];
    if ((cccr & CCCR_WMM) || (cccr & CCCR_UTSU)) { // E1B
        tx_efifo_elem[1] = (tx_buf_elem_hdr[1] &
                            (TXBUF_T1_MM_HI | TXBUF_T1_DLC | TXBUF_T1_BRS |
                             TXBUF_T1_FDF | TXBUF_T1_MM_LO)) |
                           TXEFF_E1B_ET;
    } else { // E1A
        tx_efifo_elem[1] = (tx_buf_elem_hdr[1] &
                            (TXBUF_T1_DLC | TXBUF_T1_BRS | TXBUF_T1_FDF |
                             TXBUF_T1_MM_LO)) |
                           TXEFF_E1A_ET;
    }

    if (failed(dma.writew(addr, tx_efifo_elem)))
        log_warn("failed to write txevent data to 0x%llx", addr);

    txefs.set_field<TXEFS_EFPI>((put_idx + 1) % nelem);
    tx_evfifo_upd_fill_lvl();
    raise_irq(IR_TEFN);
}

void m_can::txthread() {
    while (true) {
        wait(m_txev);

        if (!m_tx_rx_enabled)
            continue;

        for (size_t idx = 0; idx < get_tx_buf_elems(); idx++) {
            if ((txbar & bit(idx)) == 0)
                continue;

            u32 tx_buf_elem_hdr[2] = {};
            u64 addr = msg_ram_addr.get().start + txbc.get_field<TXBC_TBSA>() +
                       idx * (TX_BUF_ELEM_HDR_SZ + m_tx_buf_elem_data_sz);
            if (failed(dma.readw(addr, tx_buf_elem_hdr))) {
                log_error("failed to access message %zu header", idx);
                continue;
            }

            can_frame tx{};
            if (tx_buf_elem_hdr[0] & BUF_HDR0_XTD) {
                tx.canid = get_field<BUF_HDR0_ID_XTD>(tx_buf_elem_hdr[0]);
                tx.eff = true;
            } else {
                tx.canid = get_field<BUF_HDR0_ID_STD>(tx_buf_elem_hdr[0]);
            }

            tx.dlc = get_field<BUF_HDR1_DLC>(tx_buf_elem_hdr[1]);

            if (tx_buf_elem_hdr[0] & BUF_HDR0_RTR)
                tx.rtr = true;
            else
                tx.data.resize(dlc2len(tx.dlc));

            if (tx_buf_elem_hdr[1] & BUF_HDR1_FDF) {
                tx.fdf = true;
                if (tx_buf_elem_hdr[1] & BUF_HDR1_BRS)
                    tx.brs = true;
                if (tx_buf_elem_hdr[0] & BUF_HDR0_ESI)
                    tx.esi = true;
            }

            addr += TX_BUF_ELEM_HDR_SZ;

            void* data = tx.data.data();
            if (!tx.data.empty() && failed(dma.read(addr, data, tx.length())))
                log_error("failed to read message %zu data", idx);

            if (test & TEST_LBCK) {
                do_receive(tx);

                if (!(cccr & CCCR_MON))
                    can_tx.send(tx);
            } else
                can_tx.send(tx);

            txbar &= ~bit(idx);
            txbto |= bit(idx);

            if (tx_buf_elem_hdr[1] & TXBUF_T1_EFC)
                add_txevent(tx_buf_elem_hdr);
        }

        if (txbtie & txbto)
            raise_irq(IR_TC);
    }
}

static bool rx_filter_match(u32 type, u32 id, u32 id1, u32 id2) {
    switch (type) {
    case 0:
        return id >= id1 && id <= id2;
    case 1:
        return id == id1 || id == id2;
    case 2:
        return (id & id2) == (id1 & id2);
    default:
        return false;
    }
}

bool m_can::rx_buffer_busy(size_t idx) const {
    const reg<u32>& ndat = idx < 32 ? ndat1 : ndat2;
    return ndat & bit(idx % 32);
}

bool m_can::rx_apply_fec(u32 fec, size_t bufidx, rx_match& m) const {
    switch (fec) {
    case 1:
    case 5:
        m.target = RX_FIFO0;
        break;
    case 2:
    case 6:
        m.target = RX_FIFO1;
        break;
    case 4:
        m.target = RX_REJECT;
        break;
    case 7:
        if (rx_buffer_busy(bufidx))
            return false;
        m.target = RX_BUFFER;
        m.bufidx = bufidx;
        break;
    default:
        m.target = RX_REJECT;
        break;
    }

    m.hpm = fec >= 4 && fec <= 6;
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

        size_t lss = (sidfc & SIDFC_LSS) >> 16;
        u64 addr = base + (sidfc & SIDFC_FLSSA);
        for (size_t i = 0; i < lss; i++, addr += 4) {
            u32 f;
            if (failed(dma.readw(addr, f)))
                return false;

            u32 sft = f >> 30;
            u32 sfec = (f >> 27) & 7;
            u32 id1 = (f >> 16) & 0x7ff;
            u32 id2 = f & 0x7ff;

            if (sfec == 0)
                continue;

            if (sfec == 7) {
                if (id != id1 || (id2 >> 9) != 0)
                    continue;
            } else if (!rx_filter_match(sft, id, id1, id2)) {
                continue;
            }

            if (rx_apply_fec(sfec, id2 & 0x3f, m)) {
                m.fidx = i;
                return true;
            }
        }

        m.anmf = true;
        u32 anfs = (gfc & GFC_ANFS) >> 4;
        m.target = anfs == 0 ? RX_FIFO0 : anfs == 1 ? RX_FIFO1 : RX_REJECT;
        return true;
    }

    if (rx.rtr && (gfc & GFC_RRFE))
        return true;

    size_t lse = (xidfc & XIDFC_LSE) >> 16;
    u64 addr = base + (xidfc & XIDFC_FLESA);
    for (size_t i = 0; i < lse; i++, addr += 8) {
        u32 f[2];
        if (failed(dma.readw(addr, f[0])) || failed(dma.readw(addr + 4, f[1])))
            return false;

        u32 efec = f[0] >> 29;
        u32 eft = f[1] >> 30;
        u32 id1 = f[0] & XIDAM_EIDM;
        u32 id2 = f[1] & XIDAM_EIDM;
        u32 idm = eft == 3 ? id : id & xidam;

        if (efec == 0)
            continue;

        if (efec == 7) {
            if ((id & xidam) != id1 || ((id2 >> 9) & 3) != 0)
                continue;
        } else if (!rx_filter_match(eft == 3 ? 0 : eft, idm, id1, id2)) {
            continue;
        }

        if (rx_apply_fec(efec, id2 & 0x3f, m)) {
            m.fidx = i;
            return true;
        }
    }

    m.anmf = true;
    u32 anfe = (gfc & GFC_ANFE) >> 2;
    m.target = anfe == 0 ? RX_FIFO0 : anfe == 1 ? RX_FIFO1 : RX_REJECT;
    return true;
}

bool m_can::rx_store(u64 addr, size_t datasz, const can_frame& rx,
                     const rx_match& m) {
    u32 hdr[2] = {};

    if (rx.eff) {
        set_field<BUF_HDR0_ID_XTD>(hdr[0], rx.id());
        hdr[0] |= BUF_HDR0_XTD;
    } else {
        set_field<BUF_HDR0_ID_STD>(hdr[0], rx.id());
    }

    set_bit<BUF_HDR0_RTR>(hdr[0], rx.rtr);
    set_bit<BUF_HDR0_ESI>(hdr[0], rx.esi);
    set_bit<BUF_HDR1_BRS>(hdr[1], rx.brs);
    set_bit<BUF_HDR1_FDF>(hdr[1], rx.fdf);
    set_field<BUF_HDR1_DLC>(hdr[1], rx.dlc);
    if (m.anmf)
        hdr[1] |= RXBUF_R1_ANMF;
    else
        set_field<RXBUF_R1_FIDX>(hdr[1], m.fidx);

    vector<u8> data(datasz, 0);
    memcpy(data.data(), rx.data.data(), min(datasz, rx.data.size()));

    if (failed(dma.writew(addr, hdr[0])) ||
        failed(dma.writew(addr + 4, hdr[1])) ||
        (!data.empty() &&
         failed(dma.write(addr + RX_BUF_ELEM_HDR_SZ, data.data(), datasz)))) {
        log_warn("DMA access failed at 0x%llx", addr);
        raise_irq(IR_MRAF);
        return false;
    }

    return true;
}

bool m_can::rx_store_fifo(size_t n, const can_frame& rx, const rx_match& m) {
    reg<u32>& rxfc = n ? rxf1c : rxf0c;
    reg<u32>& rxfs = n ? rxf1s : rxf0s;
    size_t datasz = n ? m_rx_fifo1_elem_data_sz : m_rx_fifo0_elem_data_sz;
    u32 irqs = n ? IR_RF1N : IR_RF0N;

    size_t nelem = get_rx_fifo_elems(n);
    if (nelem == 0)
        return false;

    size_t fill_lvl = rxfs.get_field<RXFS_FFL>();
    if (fill_lvl >= nelem) {
        if (!(rxfc & RXFC_FOM)) {
            rxfs |= RXFS_RFL;
            raise_irq(irqs << 3);
            return false;
        }

        size_t get_idx = rxfs.get_field<RXFS_FGI>();
        rxfs.set_field<RXFS_FGI>((get_idx + 1) % nelem);
        fill_lvl--;
    }

    size_t put_idx = rxfs.get_field<RXFS_FPI>();
    u64 addr = msg_ram_addr.get().start + rxfc.get_field<RXFC_FSA>();
    addr += put_idx * (RX_BUF_ELEM_HDR_SZ + datasz);
    if (!rx_store(addr, datasz, rx, m))
        return false;

    rxfs.set_field<RXFS_FPI>((put_idx + 1) % nelem);
    rxfs.set_field<RXFS_FFL>(++fill_lvl);

    size_t watermark = rxfc.get_field<RXFC_FWM>();
    if (watermark > 0 && watermark <= 64 && fill_lvl == watermark)
        raise_irq(irqs << 1);

    if (fill_lvl >= nelem) {
        rxfs |= RXFS_FF;
        raise_irq(irqs << 2);
    }

    raise_irq(irqs);
    return true;
}

bool m_can::rx_store_buffer(const can_frame& rx, const rx_match& m) {
    u64 addr = msg_ram_addr.get().start + (rxbc & RXBC_RBSA);
    addr += m.bufidx * (RX_BUF_ELEM_HDR_SZ + m_rx_buf_elem_data_sz);
    if (!rx_store(addr, m_rx_buf_elem_data_sz, rx, m))
        return false;

    reg<u32>& ndat = m.bufidx < 32 ? ndat1 : ndat2;
    ndat |= bit(m.bufidx % 32);
    raise_irq(IR_DRX);
    return true;
}

void m_can::rxthread() {
    while (true) {
        wait(m_rxev);

        can_frame rx{};
        while (can_rx_pop(rx)) {
            if (!m_tx_rx_enabled) {
                log_debug("rx disabled, frame dropped");
                continue;
            }

            rx_match m;
            if (!rx_filter(rx, m)) {
                raise_irq(IR_MRAF);
                continue;
            }

            bool stored = false;
            switch (m.target) {
            case RX_FIFO0:
                stored = rx_store_fifo(0, rx, m);
                break;
            case RX_FIFO1:
                stored = rx_store_fifo(1, rx, m);
                break;
            case RX_BUFFER:
                stored = rx_store_buffer(rx, m);
                break;
            default:
                break;
            }

            if (m.hpm) {
                u32 msi = 0;
                size_t bidx = 0;
                if (m.target == RX_FIFO0 || m.target == RX_FIFO1) {
                    size_t n = m.target == RX_FIFO1 ? 1 : 0;
                    reg<u32>& rxfs = n ? rxf1s : rxf0s;
                    size_t nelem = get_rx_fifo_elems(n);
                    msi = stored ? 2 + n : 1;
                    if (stored && nelem > 0) {
                        size_t put_idx = rxfs.get_field<RXFS_FPI>();
                        bidx = (put_idx + nelem - 1) % nelem;
                    }
                }

                u32 val = (bidx & HPMS_BIDX) | (msi << 6) |
                          ((m.fidx << 8) & HPMS_FIDX);
                if (m.flst)
                    val |= HPMS_FLST;
                hpms = val;
                raise_irq(IR_HPM);
            }
        }
    }
}

m_can::m_can(const sc_module_name& nm, const range& msg_ram):
    peripheral(nm),
    m_tx_rx_enabled(false),
    m_tx_buf_elem_data_sz(0),
    m_rx_buf_elem_data_sz(0),
    m_rx_fifo0_elem_data_sz(0),
    m_rx_fifo1_elem_data_sz(0),
    m_txev("txev"),
    m_rxev("rxev"),
    crel("crel", 0x00, CREL_RESET),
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
    tscv.on_write(&m_can::write_tscv);

    tocc.sync_always();
    tocc.allow_read_write();
    tocc.on_write(&m_can::write_tocc);

    tocv.sync_always();
    tocv.allow_read_write();
    tocv.on_write(&m_can::write_tocv);

    ecr.sync_always();
    ecr.allow_read_write();
    ecr.on_read(&m_can::read_ecr);

    psr.sync_always();
    psr.allow_read_only();
    psr.on_read(&m_can::read_psr);

    tdcr.sync_always();
    tdcr.allow_read_write();
    tdcr.on_write(&m_can::write_tdcr);

    ir.sync_always();
    ir.allow_read_write();
    ir.on_write(&m_can::write_ir);

    ie.sync_always();
    ie.allow_read_write();

    ils.sync_always();
    ils.allow_read_write();

    ile.sync_always();
    ile.allow_read_write();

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

    SC_HAS_PROCESS(m_can);
    SC_THREAD(txthread);
    SC_THREAD(rxthread);
}

m_can::~m_can() {
    // nothing to do
}

void m_can::reset() {
    peripheral::reset();
}

void m_can::can_receive(const can_target_socket& socket, can_frame& rx) {
    if (test & TEST_LBCK) {
        log_debug("dropped rx packet because loop back mode is enabled");
        return;
    }

    do_receive(rx);
}

void m_can::do_receive(can_frame& rx) {
    can_host::can_receive(rx);
    m_rxev.notify(SC_ZERO_TIME);
}

VCML_EXPORT_MODEL(vcml::can::m_can, name, args) {
    range msgram{ 0, 0x3fff };
    if (!args.empty())
        msgram = from_string<range>(args[0]);
    return new m_can(name, msgram);
}

} // namespace can
} // namespace vcml
