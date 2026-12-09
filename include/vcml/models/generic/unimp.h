/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef VCML_GENERIC_UNIMP_H
#define VCML_GENERIC_UNIMP_H

#include "vcml/core/types.h"
#include "vcml/core/systemc.h"
#include "vcml/core/range.h"
#include "vcml/core/peripheral.h"
#include "vcml/core/model.h"

#include "vcml/protocols/tlm.h"

namespace vcml {
namespace generic {

class unimp : public peripheral
{
private:
    std::unordered_set<u64> m_seen_r;
    std::unordered_set<u64> m_seen_w;

    void report_read(const range& addr);
    void report_write(const range& addr, const void* data);

public:
    tlm_target_socket in;

    unimp() = delete;
    unimp(const sc_module_name& nm);
    virtual ~unimp();
    VCML_KIND(generic::unimp);

    virtual void reset() override;

protected:
    virtual tlm_response_status read(const range& addr, void* data,
                                     const tlm_sbi& info) override;
    virtual tlm_response_status write(const range& addr, const void* data,
                                      const tlm_sbi& info) override;
};

} // namespace generic
} // namespace vcml

#endif
