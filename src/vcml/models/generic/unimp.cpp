/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/models/generic/unimp.h"

namespace vcml {
namespace generic {

void unimp::report_read(const range& addr) {
    if (m_seen_r.insert(addr.start).second)
        log_warn("unimplemented read from 0x%llx", addr.start);
    else
        log_debug("unimplemented read from 0x%llx", addr.start);
}

void unimp::report_write(const range& addr, const void* data) {
    string bytes;
    for (u64 i = 0; i < addr.length(); i++)
        bytes += mkstr(i ? " %02hhx" : "%02hhx", ((const u8*)data)[i]);

    if (m_seen_w.insert(addr.start).second) {
        log_warn("unimplemented write of [%s] to 0x%llx", bytes.c_str(),
                 addr.start);
    } else {
        log_debug("unimplemented write of [%s] to 0x%llx", bytes.c_str(),
                  addr.start);
    }
}

unimp::unimp(const sc_module_name& nm):
    peripheral(nm), m_seen_r(), m_seen_w(), in("in") {
    // nothing to do
}

unimp::~unimp() {
    // nothing to do
}

void unimp::reset() {
    peripheral::reset();
    m_seen_r.clear();
    m_seen_w.clear();
}

tlm_response_status unimp::read(const range& addr, void* data,
                                const tlm_sbi& info) {
    memset(data, 0, addr.length());
    if (!info.is_debug)
        report_read(addr);
    return TLM_OK_RESPONSE;
}

tlm_response_status unimp::write(const range& addr, const void* data,
                                 const tlm_sbi& info) {
    if (!info.is_debug)
        report_write(addr, data);
    return TLM_OK_RESPONSE;
}

VCML_EXPORT_MODEL(vcml::generic::unimp, name, args) {
    return new unimp(name);
}

} // namespace generic
} // namespace vcml
