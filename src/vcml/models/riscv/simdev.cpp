/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/models/riscv/simdev.h"

namespace vcml {
namespace riscv {

void simdev::write_finish(u32 val) {
    finish = val;

    u32 status = val & 0xffff;
    u32 code = val >> 16;

    switch (status) {
    case FINISH_FAIL:
        log_info("simulation abort requested by cpu %d", current_cpu());
        exit(code);
        break;

    case FINISH_PASS:
        log_info("simulation exit requested by cpu %d", current_cpu());
        request_stop();
        break;

    case FINISH_RESET:
        log_info("system reset requested by cpu %d", current_cpu());
        m_rstev.notify(SC_ZERO_TIME);
        break;

    default:
        log_warn("illegal exit request 0x%08x", val);
        break;
    }
}

void simdev::pulse_reset() {
    rst_out.pulse();
}

simdev::simdev(const sc_module_name& nm):
    peripheral(nm),
    m_rstev("rstev"),
    finish("finish", 0x0, 0),
    in("in"),
    rst_out("rst_out") {
    finish.sync_always();
    finish.allow_read_write();
    finish.on_write(&simdev::write_finish);

    SC_HAS_PROCESS(simdev);
    SC_METHOD(pulse_reset);
    sensitive << m_rstev;
    dont_initialize();
}

simdev::~simdev() {
    // nothing to do
}

void simdev::before_end_of_elaboration() {
    peripheral::before_end_of_elaboration();
    if (!rst_out.is_bound())
        rst_out.stub();
}

void simdev::end_of_elaboration() {
    peripheral::end_of_elaboration();
    rst_out.pulse();
}

VCML_EXPORT_MODEL(vcml::riscv::simdev, name, args) {
    return new simdev(name);
}

} // namespace riscv
} // namespace vcml
