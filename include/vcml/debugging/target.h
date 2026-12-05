/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#ifndef VCML_DEBUGGING_TARGET_H
#define VCML_DEBUGGING_TARGET_H

#include "vcml/core/types.h"
#include "vcml/core/range.h"
#include "vcml/core/module.h"
#include "vcml/core/systemc.h"

#include "vcml/logging/logger.h"
#include "vcml/debugging/symtab.h"
#include "vcml/debugging/subscriber.h"
#include "vcml/debugging/suspender.h"
#include "vcml/debugging/vspevents.h"

namespace vcml {
namespace debugging {

class target;

enum vmem_status : u8 {
    VMEM_OK = 0,
    VMEM_MMU_FAULT = 1,
    VMEM_BUS_ERROR = 2,
};

struct cpureg {
    size_t regno;
    string name;
    size_t size;
    size_t count;
    int prot;
    target* host;
    shared_ptr<property<void>> prop;

    cpureg(const cpureg&) = default;
    cpureg(): regno(), name(), size(), count(), prot(), host(), prop() {}
    cpureg(u64 no, const string& nm, u64 sz, u64 cnt, int p):
        regno(no), name(nm), size(sz), count(cnt), prot(p), host(), prop() {}

    size_t width() const { return size * 8; }
    size_t total_size() const { return size * count; }
    size_t total_width() const { return total_size() * 8; }

    bool is_readable() const { return is_read_allowed(prot); }
    bool is_writeable() const { return is_write_allowed(prot); }
    bool is_read_only() const { return prot == VCML_ACCESS_READ; }
    bool is_write_only() const { return prot == VCML_ACCESS_WRITE; }
    bool is_read_write() const { return prot == VCML_ACCESS_READ_WRITE; }

    bool read(void* buf, size_t len) const;
    bool write(const void* buf, size_t len) const;
};

struct disassembly {
    string code;
    u8 insn[16];
    u64 addr;
    u64 size;
    const symbol* sym;
};

struct stackframe {
    u64 program_counter;
    u64 frame_pointer;
    const symbol* sym;
};

class target : public vsppublisher
{
private:
    mutable mutex m_mtx;

    sc_object& m_host;
    mwr::logger& m_log;

    string m_name;
    string m_group;

    atomic<bool> m_suspendable;

    atomic<bool> m_running;

    endianess m_endian;
    std::map<size_t, cpureg> m_cpuregs;
    symtab m_symbols;

    vector<subscriber*> m_steppers;
    vector<subscriber*> m_bbtracer;

    vector<breakpoint*> m_breakpoints;
    vector<watchpoint*> m_watchpoints;

    vector<string> m_callstack;

    target(const target&) = delete;
    target(target&&) = delete;

    bool cmd_cpustatus(const vector<string>& args, ostream& os);
    bool cmd_loadsyms(const vector<string>& args, ostream& os);
    bool cmd_lsym(const vector<string>& args, ostream& os);
    bool cmd_disas(const vector<string>& args, ostream& os);
    bool cmd_v2p(const vector<string>& args, ostream& os);
    bool cmd_stack(const vector<string>& args, ostream& os);
    bool cmd_vread(const vector<string>& args, ostream& os);
    bool cmd_vwrite(const vector<string>& args, ostream& os);
    bool cmd_pread(const vector<string>& args, ostream& os);
    bool cmd_pwrite(const vector<string>& args, ostream& os);

    static std::map<string, target*> s_targets;

protected:
    virtual void define_cpureg(size_t regno, const string& name, size_t size,
                               size_t n, int prot = VCML_ACCESS_READ_WRITE);
    virtual void define_cpureg_r(size_t regno, const string& name, size_t size,
                                 size_t count = 1);
    virtual void define_cpureg_w(size_t regno, const string& name, size_t size,
                                 size_t count = 1);
    virtual void define_cpureg_rw(size_t regno, const string& name,
                                  size_t size, size_t count = 1);

    virtual void fetch_cpuregs();
    virtual void flush_cpuregs();
    virtual void reset_cpuregs();

    virtual void update_single_stepping(bool on);

    virtual bool start_basic_block_trace();
    virtual bool stop_basic_block_trace();

    virtual bool insert_breakpoint(u64 addr);
    virtual bool remove_breakpoint(u64 addr);

    virtual bool insert_breakpoint_id(u64 addr, u64& id);
    virtual bool remove_breakpoint_id(u64 id);

    virtual bool insert_watchpoint(const range& addr, vcml_access prot);
    virtual bool remove_watchpoint(const range& addr, vcml_access prot);

    virtual bool insert_watchpoint_id(const range& a, vcml_access p, u64& id);
    virtual bool remove_watchpoint_id(u64 id);

    bool try_remove_breakpoint(const breakpoint& wp);
    bool try_remove_watchpoint(const watchpoint& wp, vcml_access prot);

    void notify_breakpoint_hit(u64 addr, const sc_time& t);
    void notify_watchpoint_read(const range& addr, const sc_time& t);
    void notify_watchpoint_write(const range& addr, const void* newval,
                                 const sc_time& t);

    void notify_singlestep(const sc_time& t);
    void notify_basic_block(u64 pc, size_t blksz, size_t icount,
                            const sc_time& t);

    void notify_callstack(const vector<stackframe>& frames, const sc_time& t);

public:
    bool is_suspendable() const { return m_suspendable; }
    void set_suspendable(bool val) { m_suspendable = val; }

    bool is_running() const { return m_running; }
    void set_running(bool val) { m_running = val; }

    void set_little_endian();
    void set_big_endian();

    bool is_little_endian() const;
    bool is_big_endian() const;
    bool is_host_endian() const;

    const symtab& symbols() const;
    u64 load_symbols_from_elf(const string& file, u64 offset = 0);

    const char* target_name() const { return m_name.c_str(); }
    const char* target_group() const { return m_group.c_str(); }

    void set_target_group(const string& group) { m_group = group; }
    void set_target_group(const sc_object& grp) { m_group = grp.name(); }

    sc_object& target_host() { return m_host; }

    target(sc_object& host): target(host, host.name()) {}
    target(sc_object& host, const string& group):
        target(host, host.name(), group) {}
    target(sc_object& host, const string& name, const string& group);
    virtual ~target();

    vector<cpureg> cpuregs() const;

    const cpureg* find_cpureg(size_t regno) const;
    const cpureg* find_cpureg(const string& name) const;

    virtual bool read_cpureg_dbg(const cpureg& reg, void* buf, size_t len);
    virtual bool write_cpureg_dbg(const cpureg& reg, const void*, size_t len);

    virtual bool read_reg_dbg(size_t regno, void* buf, size_t len);
    virtual bool write_reg_dbg(size_t regno, const void* buf, size_t len);

    virtual u64 read_pmem_dbg(u64 addr, void* buffer, u64 size);
    virtual u64 write_pmem_dbg(u64 addr, const void* buffer, u64 size);

    virtual u64 read_vmem_dbg(u64 addr, void* buffer, u64 size,
                              vmem_status* status = nullptr);
    virtual u64 write_vmem_dbg(u64 addr, const void* buffer, u64 size);

    virtual bool page_size(u64& size);
    virtual bool virt_to_phys(u64 vaddr, u64& paddr);

    virtual void write_gdb_xml_feature(ostream& os);

    virtual const char* arch();
    const char* arch_safe();

    virtual u64 core_id();
    virtual u64 program_counter();
    virtual u64 link_register();
    virtual u64 stack_pointer();
    virtual u64 frame_pointer();

    virtual void stacktrace(vector<stackframe>& trace, size_t limit = 64);

    virtual bool disassemble(u8* ibuf, u64& addr, string& code);
    virtual bool disassemble(u64 addr, u64 count, vector<disassembly>& s);
    virtual bool disassemble(const range& addr, vector<disassembly>& s);

    const vector<breakpoint*>& breakpoints() const;
    const vector<watchpoint*>& watchpoints() const;

    const breakpoint* lookup_breakpoint(u64 addr);
    const breakpoint* insert_breakpoint(u64 addr, subscriber* subscr);
    bool remove_breakpoint(const breakpoint* bp, subscriber* subscr);
    bool remove_breakpoint(u64 addr, subscriber* subscr);

    const watchpoint* insert_watchpoint(const range& mem, vcml_access a,
                                        subscriber* s);
    bool remove_watchpoint(const watchpoint* wp, vcml_access a, subscriber* s);
    bool remove_watchpoint(const range& mem, vcml_access a, subscriber* s);

    bool is_stepping() const;
    void request_singlestep(subscriber* subscr);
    void cancel_singlestep(subscriber* subscr);

    bool is_tracing_basic_blocks() const;
    bool trace_basic_blocks(subscriber* subscr);
    bool untrace_basic_blocks(subscriber* subscr);

    virtual vector<string> published_events() const override;
    virtual void on_subscribe(const string& event, vspsubscriber* s) override;

    static vector<target*> all();
    static target* find(const string& name);
};

inline void target::set_little_endian() {
    m_endian = ENDIAN_LITTLE;
}

inline void target::set_big_endian() {
    m_endian = ENDIAN_BIG;
}

inline bool target::is_little_endian() const {
    return m_endian == ENDIAN_LITTLE;
}

inline bool target::is_big_endian() const {
    return m_endian == ENDIAN_BIG;
}

inline bool target::is_host_endian() const {
    return m_endian == host_endian();
}

inline const symtab& target::symbols() const {
    return m_symbols;
}

inline u64 target::load_symbols_from_elf(const string& file, u64 offset) {
    return m_symbols.load_elf(file, offset);
}

inline const vector<breakpoint*>& target::breakpoints() const {
    return m_breakpoints;
}

inline const vector<watchpoint*>& target::watchpoints() const {
    return m_watchpoints;
}

inline bool target::is_stepping() const {
    lock_guard<mutex> guard(m_mtx);
    return !m_steppers.empty();
}

inline void target::request_singlestep(subscriber* subscr) {
    lock_guard<mutex> guard(m_mtx);
    if (m_steppers.empty())
        update_single_stepping(true);
    stl_add_unique(m_steppers, subscr);
}

inline void target::cancel_singlestep(subscriber* subscr) {
    lock_guard<mutex> guard(m_mtx);
    stl_remove(m_steppers, subscr);
    if (m_steppers.empty())
        update_single_stepping(false);
}

inline bool target::is_tracing_basic_blocks() const {
    lock_guard<mutex> guard(m_mtx);
    return !m_bbtracer.empty();
}

} // namespace debugging
} // namespace vcml

#endif
