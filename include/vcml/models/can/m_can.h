/******************************************************************************
 *                                                                            *
 * Copyright (C) 2024 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef VCML_CAN_M_CAN_H
#define VCML_CAN_M_CAN_H

#include "vcml/core/types.h"
#include "vcml/core/systemc.h"
#include "vcml/core/module.h"
#include "vcml/core/model.h"
#include "vcml/core/peripheral.h"

#include "vcml/protocols/tlm.h"
#include "vcml/protocols/gpio.h"
#include "vcml/protocols/can.h"

namespace vcml {
namespace can {

class m_can : public peripheral, public can_host
{
private:
    enum rx_target {
        RX_REJECT,
        RX_FIFO0,
        RX_FIFO1,
        RX_BUFFER,
        RX_DEBUG,
    };

    struct rx_match {
        rx_target target;
        u32 bufidx;
        u32 fidx;
        u32 dbg;
        bool anmf;
        bool hpm;
        bool flst;
    };

    bool m_tx_busy;
    u32 m_tx_idx;
    u64 m_tx_gen;
    u32 m_tx_errors;
    u32 m_tx_error_lec;

    u16 m_tsc_val;
    bool m_tsc_running;
    sc_time m_tsc_start;
    sc_time m_tsc_period;

    u16 m_toc_val;
    bool m_toc_running;
    sc_time m_toc_start;
    sc_time m_toc_period;

    sc_event m_txev;
    sc_event m_rxev;
    sc_event m_abortev;
    sc_event m_boffev;
    sc_event m_tswev;
    sc_event m_tocev;

    bool is_init() const;
    bool is_cfg_allowed() const;

    sc_time nominal_bit_time() const;
    sc_time data_bit_time() const;
    sc_time counter_period() const;
    sc_time frame_time(const can_frame& frame) const;

    void tsc_sync();
    void tsc_update();
    void tsc_wrap();
    u16 timestamp();

    u32 toc_fifo_fill() const;
    void toc_sync();
    void toc_update();
    void toc_expire();

    void cel_increment();
    void update_error_state();
    void count_error(bool tx, u32 lec, bool data_phase);
    void bus_off_recover();

    void cfg_enter();
    void init_changed();
    void update_clock_stop();

    u32 tx_dc_elems() const;
    u32 tx_fq_elems() const;
    u32 tx_buf_mask() const;
    u32 tx_fq_mask() const;
    bool tx_queue_mode() const;
    bool tx_held_in_reset() const;
    bool tx_allowed() const;
    u64 tx_buf_addr(u32 idx) const;
    size_t tx_buf_data_size() const;

    void tx_abort();
    void tx_ram_failure(u32 idx);
    void tx_fifo_reset();
    void tx_fifo_advance();
    void update_txfqs();
    bool tx_scan(u32& idx);
    bool tx_next();
    void tx_finish(u32 idx, bool sent);
    void tx_event(const can_frame& tx, u32 t1, u16 ts, bool cancelled);

    u32 tx_evfifo_elems() const;

    u32 rx_fifo_elems(size_t n) const;
    size_t rx_fifo_data_size(size_t n) const;
    size_t rx_buf_data_size() const;
    void rx_fifo_ack(size_t n, u32 val);

    bool rx_buffer_busy(u32 idx) const;
    bool rx_apply_fec(u32 fec, u32 id2, rx_match& m) const;
    bool rx_filter(const can_frame& rx, rx_match& m);
    bool rx_store(u64 addr, size_t datasz, const can_frame& rx,
                  const rx_match& m, u16 ts);
    bool rx_store_fifo(size_t n, const can_frame& rx, const rx_match& m,
                       u16 ts);
    bool rx_store_buffer(const can_frame& rx, const rx_match& m, u16 ts);
    void rx_store_debug(const can_frame& rx, const rx_match& m, u16 ts);
    void rx_process(const can_frame& rx);

    void write_dbtp(u32 val);
    void write_test(u32 val);
    void write_rwd(u32 val);
    void write_cccr(u32 val);
    void write_nbtp(u32 val);
    void write_tscc(u32 val);
    void write_tscv(u32 val);
    void write_tocc(u32 val);
    void write_tocv(u32 val);
    void write_tdcr(u32 val);
    void write_ir(u32 val);
    void write_ie(u32 val);
    void write_ils(u32 val);
    void write_ile(u32 val);
    void write_gfc(u32 val);
    void write_sidfc(u32 val);
    void write_xidfc(u32 val);
    void write_xidam(u32 val);
    void write_rxf0c(u32 val);
    void write_rxf0a(u32 val);
    void write_rxf1a(u32 val);
    void write_ndat1(u32 val);
    void write_ndat2(u32 val);
    void write_rxbc(u32 val);
    void write_rxf1c(u32 val);
    void write_rxesc(u32 val);
    void write_txbc(u32 val);
    void write_txesc(u32 val);
    void write_txbar(u32 val);
    void write_txbcr(u32 val);
    void write_txefc(u32 val);
    void write_txefa(u32 val);

    u32 read_test();
    u32 read_tscv();
    u32 read_tocv();
    u32 read_ecr(bool debug);
    u32 read_psr(bool debug);

    void raise_irq(u32 val);
    void update_irq();

    void tx_thread();
    void rx_thread();

    void do_receive(can_frame& rx);

    bool cmd_inject_error(const vector<string>& args, ostream& os);

public:
    reg<u32> crel;   // core release register
    reg<u32> endn;   // endian register
    reg<u32> dbtp;   // data bit timing & prescaler register
    reg<u32> test;   // test register
    reg<u32> rwd;    // ram watchdog register
    reg<u32> cccr;   // cc control register
    reg<u32> nbtp;   // nominal bit timing & prescaler register
    reg<u32> tscc;   // timestamp counter cfg register
    reg<u32> tscv;   // timestamp counter value register
    reg<u32> tocc;   // timeout counter cfg register
    reg<u32> tocv;   // timeout counter value register
    reg<u32> ecr;    // error counter register
    reg<u32> psr;    // protocol status register
    reg<u32> tdcr;   // transmitter delay compensation register
    reg<u32> ir;     // irq register
    reg<u32> ie;     // irq enable register
    reg<u32> ils;    // irq line select register
    reg<u32> ile;    // irq line enable register
    reg<u32> gfc;    // global filter cfg register
    reg<u32> sidfc;  // standard id filter cfg register
    reg<u32> xidfc;  // extended id filter cfg register
    reg<u32> xidam;  // extended id and mask register
    reg<u32> hpms;   // high priority message status register
    reg<u32> ndat1;  // new data 1 register
    reg<u32> ndat2;  // new data 2 register
    reg<u32> rxf0c;  // rx fifo 0 cfg register
    reg<u32> rxf0s;  // rx fifo 0 status register
    reg<u32> rxf0a;  // rx fifo 0 ack register
    reg<u32> rxbc;   // rx buffer config register
    reg<u32> rxf1c;  // rx fifo 1 cfg register
    reg<u32> rxf1s;  // rx fifo 1 status register
    reg<u32> rxf1a;  // rx fifo 1 ack register
    reg<u32> rxesc;  // rx buffer/fifo element sz cfg register
    reg<u32> txbc;   // tx buffer cfg register
    reg<u32> txfqs;  // tx fifo/queue status register
    reg<u32> txesc;  // tx buffer element sz cfg register
    reg<u32> txbrp;  // tx buffer request pending register
    reg<u32> txbar;  // tx buffer add request register
    reg<u32> txbcr;  // tx buffer cancellation request register
    reg<u32> txbto;  // tx buffer transmission occurred register
    reg<u32> txbcf;  // tx buffer cancellation finished register
    reg<u32> txbtie; // tx bufer transmission irg enable register
    reg<u32> txbcie; // tx buf cancellation finished irq enable register
    reg<u32> txefc;  // tx event fifo cfg register
    reg<u32> txefs;  // tx event fifo status register
    reg<u32> txefa;  // tx event fifo ack register

    property<range> msg_ram_addr;

    gpio_initiator_socket irq0;
    gpio_initiator_socket irq1;

    tlm_target_socket in;
    tlm_initiator_socket dma;

    gpio_initiator_socket dma_req;
    gpio_target_socket dma_ack;

    can_initiator_socket can_tx;
    can_target_socket can_rx;

    m_can(const sc_module_name& name, const range& msg_ram = { 0, 0x3fff });
    virtual ~m_can();
    VCML_KIND(can::m_can);
    virtual void reset() override;

protected:
    using peripheral::read;
    using peripheral::write;
    using peripheral::gpio_notify;

    virtual void before_end_of_elaboration() override;

    virtual tlm_response_status read(const range& addr, void* data,
                                     const tlm_sbi& info) override;
    virtual tlm_response_status write(const range& addr, const void* data,
                                      const tlm_sbi& info) override;

    virtual void handle_clock_update(hz_t oldclk, hz_t newclk) override;

    virtual void gpio_notify(const gpio_target_socket& socket,
                             bool state) override;

    virtual void can_receive(const can_target_socket& socket,
                             can_frame& rx) override;
};

} // namespace can
} // namespace vcml

#endif
