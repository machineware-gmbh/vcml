/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/core/systemc.h"
#include "vcml/core/version.h"
#include "vcml/core/component.h"

#include "vcml/debugging/vspclient.h"
#include "vcml/debugging/vspserver.h"
#include "vcml/debugging/target.h"
#include "vcml/debugging/loader.h"

#include "vcml/protocols/base.h"
#include "vcml/ui/input.h"

#include "vcml/models/serial/terminal.h"
#include "vcml/models/ethernet/bridge.h"

#include <filesystem>

namespace vcml {
namespace debugging {

static vspserver* session = nullptr;

static string announce_host(const string& host) {
    if (host.empty() || host == "0.0.0.0" || host == "::" || host == "[::]")
        return "localhost";
    return host;
}

static void cleanup_session() {
    if (session != nullptr)
        session->cleanup();
}

static string xml_escape(const string& s) {
    stringstream ss;
    for (char c : s) {
        switch (c) {
        case '<':
            ss << "&lt;";
            break;
        case '>':
            ss << "&gt;";
            break;
        case '&':
            ss << "&amp;";
            break;
        case '\'':
            ss << "&apos;";
            break;
        case '\"':
            ss << "&quot;";
            break;
        default:
            ss << c;
        }
    }

    return escape(ss.str(), ",");
}

static string json_escape(const string& s) {
    stringstream ss;
    for (char c : s) {
        switch (c) {
        case '\'':
        case '\"':
        case '\\':
            ss << "\\" << c;
            break;
        case '\n':
            ss << "\\n";
            break;
        default:
            ss << c;
        }
    }

    return escape(ss.str(), ",");
}

static string attr_type(const sc_attr_base* attr) {
    const property_base* prop = dynamic_cast<const property_base*>(attr);
    return prop != nullptr ? prop->type() : "unknown";
}

static string attr_name(const sc_attr_base* attr) {
    const string& name = attr->name();

    size_t pos = name.find_last_of(SC_HIERARCHY_CHAR);
    return pos == string::npos ? name : name.substr(pos + 1);
}

static size_t attr_count(const sc_attr_base* attr) {
    const property_base* prop = dynamic_cast<const property_base*>(attr);
    return prop != nullptr ? prop->count() : 0;
}

static size_t attr_count_min(const sc_attr_base* attr) {
    const property_base* prop = dynamic_cast<const property_base*>(attr);
    return prop != nullptr ? prop->count_min() : 0;
}

static size_t attr_count_max(const sc_attr_base* attr) {
    const property_base* prop = dynamic_cast<const property_base*>(attr);
    return prop != nullptr ? prop->count_max() : 0;
}

static const char* obj_version(sc_object* obj) {
    module* mod = dynamic_cast<module*>(obj);
    if (mod)
        return mod->version();

    base_socket* socket = dynamic_cast<base_socket*>(obj);
    if (socket)
        return socket->version();

    const char* kind = obj->kind();
    return starts_with(kind, "vcml::") ? VCML_VERSION_STRING : SC_VERSION;
}

static vector<string> obj_events(sc_object* obj) {
    auto* publisher = dynamic_cast<vsppublisher*>(obj);
    return publisher ? publisher->published_events() : vector<string>();
}

static void list_object_xml(ostream& os, sc_object* obj) {
    // hide object names starting with $$$
    if (starts_with(obj->basename(), "$$$"))
        return;

    os << "<object"
       << " name=\"" << xml_escape(obj->basename()) << "\""
       << " kind=\"" << xml_escape(obj->kind()) << "\""
       << " version=\"" << xml_escape(obj_version(obj)) << "\"";

    // list events published by the object itself, not by its children
    vector<string> events = obj_events(obj);
    if (!events.empty())
        os << " events=\"" << xml_escape(join(events, ",")) << "\"";

    os << ">";

    // list object attributes
    for (const sc_attr_base* attr : obj->attr_cltn()) {
        os << "<attribute"
           << " name=\"" << xml_escape(attr_name(attr)) << "\""
           << " type=\"" << xml_escape(attr_type(attr)) << "\""
           << " count=\"" << attr_count(attr) << "\""
           << " count-min=\"" << attr_count_min(attr) << "\""
           << " count-max=\"" << attr_count_max(attr) << "\""
           << " />";
    }

    // list object commands
    module* mod = dynamic_cast<module*>(obj);
    if (mod != nullptr) {
        for (const auto* cmd : mod->get_commands()) {
            os << "<command"
               << " name=\"" << xml_escape(cmd->name()) << "\""
               << " argc=\"" << cmd->argc() << "\""
               << " desc=\"" << xml_escape(cmd->desc()) << "\""
               << " />";
        }
    }

    // list object children
    for (sc_object* child : obj->get_child_objects())
        list_object_xml(os, child); // recursive call

    os << "</object>";
}

static void list_xml(ostream& os) {
    os << "<?xml version=\"1.0\" ?><hierarchy>";

    for (auto obj : sc_core::sc_get_top_level_objects())
        list_object_xml(os, obj);

    for (auto tgt : debugging::target::all()) {
        os << "<target arch=\"" << xml_escape(tgt->arch_safe()) << "\""
           << " group=\"" << xml_escape(tgt->target_group()) << "\""
           << " host=\"" << xml_escape(tgt->target_host().name()) << "\">"
           << xml_escape(tgt->target_name()) << "</target>";
    }

    for (auto loader : debugging::loader::all())
        os << "<loader>" << xml_escape(loader->loader_name()) << "</loader>";

    for (auto kbd : ui::input::all<ui::keyboard>())
        os << "<keyboard>" << xml_escape(kbd->input_name()) << "</keyboard>";

    for (auto ptr : ui::input::all<ui::mouse>())
        os << "<mouse>" << xml_escape(ptr->input_name()) << "</mouse>";

    for (auto terminal : serial::terminal::all())
        os << "<serial>" << xml_escape(terminal->name()) << "</serial>";

    for (auto bridge : ethernet::bridge::all())
        os << "<ethernet>" << xml_escape(bridge->name()) << "</ethernet>";

    os << "</hierarchy>";
}

static bool list_object_json(ostream& os, sc_object* obj) {
    // hide object names starting with $$$
    if (starts_with(obj->basename(), "$$$"))
        return false;

    os << "{"
       << "\"name\":\"" << json_escape(obj->basename()) << "\","
       << "\"kind\":\"" << json_escape(obj->kind()) << "\","
       << "\"version\":\"" << json_escape(obj_version(obj)) << "\",";

    // list events published by the object itself, not by its children
    vector<string> events = obj_events(obj);
    if (!events.empty()) {
        os << "\"events\":[";
        for (size_t i = 0; i < events.size(); i++)
            os << (i ? "," : "") << "\"" << json_escape(events[i]) << "\"";
        os << "],";
    }

    // list object attributes
    os << "\"attributes\":[";
    int nattr = 0;
    for (const sc_attr_base* attr : obj->attr_cltn()) {
        os << "{\"name\":\"" << json_escape(attr_name(attr)) << "\","
           << "\"type\":\"" << json_escape(attr_type(attr)) << "\","
           << "\"count\":" << attr_count(attr) << ","
           << "\"count-min\":" << attr_count_min(attr) << ","
           << "\"count-max\":" << attr_count_max(attr) << "}";
        if (nattr++ < obj->attr_cltn().size() - 1)
            os << ",";
    }
    os << "],";

    // list object commands
    if (module* mod = dynamic_cast<module*>(obj)) {
        os << "\"commands\":[";
        for (size_t i = 0; i < mod->get_commands().size(); i++) {
            const auto* cmd = mod->get_commands()[i];
            os << "{\"name\":\"" << json_escape(cmd->name()) << "\","
               << "\"argc\":" << cmd->argc() << ","
               << "\"desc\":\"" << json_escape(cmd->desc()) << "\"}";
            if (i < mod->get_commands().size() - 1)
                os << ",";
        }
        os << "],";
    }
    os << "\"objects\":[";

    // list object children
    for (size_t i = 0; i < obj->get_child_objects().size(); i++) {
        if (list_object_json(os, obj->get_child_objects()[i]) &&
            i < obj->get_child_objects().size() - 1) {
            os << ",";
        }
    }

    os << "]}";
    return true;
}

static void list_json(ostream& os) {
    os << "{\"objects\":[";
    for (size_t i = 0; i < sc_core::sc_get_top_level_objects().size(); i++) {
        if (list_object_json(os, sc_core::sc_get_top_level_objects()[i]) &&
            i < sc_core::sc_get_top_level_objects().size() - 1) {
            os << ",";
        }
    }
    os << "],";

    os << "\"targets\":[";
    for (size_t i = 0; i < debugging::target::all().size(); i++) {
        auto* target = debugging::target::all()[i];
        os << "{\"name\":\"" << json_escape(target->target_name()) << "\","
           << "\"arch\":\"" << json_escape(target->arch_safe()) << "\","
           << "\"group\":\"" << json_escape(target->target_group()) << "\","
           << "\"host\":\"" << json_escape(target->target_host().name())
           << "\"}";
        if (i < debugging::target::all().size() - 1)
            os << ",";
    }
    os << "],";

    os << "\"loaders\":[";
    for (size_t i = 0; i < debugging::loader::all().size(); i++) {
        auto* loader = debugging::loader::all()[i];
        os << "{\"name\":\"" << json_escape(loader->loader_name()) << "\"}";
        if (i < debugging::loader::all().size() - 1)
            os << ",";
    }
    os << "],";

    os << "\"keyboards\":[";
    auto keyboards = ui::input::all<ui::keyboard>();
    for (size_t i = 0; i < keyboards.size(); i++) {
        os << "{\"name\":\"" << json_escape(keyboards[i]->input_name())
           << "\"}";
        if (i < keyboards.size() - 1)
            os << ",";
    }
    os << "],";

    os << "\"mice\":[";
    auto mice = ui::input::all<ui::mouse>();
    for (size_t i = 0; i < mice.size(); i++) {
        os << "{\"name\":\"" << json_escape(mice[i]->input_name()) << "\"}";
        if (i < mice.size() - 1)
            os << ",";
    }
    os << "],";

    os << "\"serial\":[";
    for (size_t i = 0; i < serial::terminal::all().size(); i++) {
        auto* term = serial::terminal::all()[i];
        os << "{\"name\":\"" << json_escape(term->name()) << "\"}";
        if (i < serial::terminal::all().size() - 1)
            os << ",";
    }
    os << "],";

    os << "\"ethernet\":[";
    for (size_t i = 0; i < ethernet::bridge::all().size(); i++) {
        auto* bridge = ethernet::bridge::all()[i];
        os << "{\"name\":\"" << json_escape(bridge->name()) << "\"}";
        if (i < ethernet::bridge::all().size() - 1)
            os << ",";
    }
    os << "]";

    os << "}";
}

shared_ptr<vspclient> vspserver::find_client(int id) const {
    lock_guard<mutex> guard(m_clients_mtx);
    auto it = m_clients.find(id);
    VCML_REPORT_ON(it == m_clients.end(), "client %d not found", id);
    return it->second;
}

vector<shared_ptr<vspclient>> vspserver::all_clients() const {
    lock_guard<mutex> guard(m_clients_mtx);
    vector<shared_ptr<vspclient>> clients;
    clients.reserve(m_clients.size());
    for (const auto& [id, client] : m_clients)
        clients.push_back(client);
    return clients;
}

string vspserver::handle_version(int client, const string& cmd) {
    stringstream ss;
    ss << "OK,";
    ss << SC_VERSION << ",";
    ss << VCML_VERSION_STRING;
#ifdef VCML_DEBUG
    ss << "-debug";
#endif
    ss << "," << PROTOVER;
    return ss.str();
}

string vspserver::handle_status(int client, const string& cmd) {
    return find_client(client)->handle_status(cmd);
}

string vspserver::handle_resume(int client, const string& cmd) {
    return find_client(client)->handle_resume(cmd);
}

string vspserver::handle_step(int client, const string& cmd) {
    return find_client(client)->handle_step(cmd);
}

string vspserver::handle_stop(int client, const string& cmd) {
    return find_client(client)->handle_stop(cmd);
}

string vspserver::handle_quit(int client, const string& cmd) {
    force_quit();
    return "OK";
}

string vspserver::handle_list(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    string format = "xml";
    vector<string> args = split(cmd, ',');
    if (args.size() > 1)
        format = to_lower(args[1]);

    stringstream ss;
    ss << "OK,";

    if (format == "xml") {
        list_xml(ss);
        return ss.str();
    }

    if (format == "json") {
        list_json(ss);
        return ss.str();
    }

    return mkstr("E,unknown hierarchy format '%s'", format.c_str());
}

string vspserver::handle_exec(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    string name = args[1];
    sc_object* obj = find_object(name);
    if (obj == nullptr)
        return mkstr("E,object '%s' not found", name.c_str());

    module* mod = dynamic_cast<module*>(obj);
    if (mod == nullptr)
        return mkstr("E,object '%s' does not support commands", name.c_str());

    try {
        stringstream ss;
        vector<string> cmdargs(args.begin() + 3, args.end());
        bool success = mod->execute(args[2], cmdargs, ss);
        string resp = escape(ss.str(), ",");
        return mkstr("%s,%s", success ? "OK" : "E", resp.c_str());
    } catch (std::exception& e) {
        return mkstr("E,%s", escape(e.what(), ",").c_str());
    }
}

string vspserver::handle_getq(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    sc_time quantum = tlm::tlm_global_quantum::instance().get();
    return mkstr("OK,%llu", time_to_ns(quantum));
}

string vspserver::handle_setq(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    sc_time quantum((double)from_string<u64>(args[1]), SC_NS);
    tlm::tlm_global_quantum::instance().set(quantum);

    return "OK";
}

string vspserver::handle_geta(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    stringstream ss;
    ss << "OK";

    for (size_t i = 1; i < args.size(); i++) {
        const string& name = args[i];
        sc_attr_base* attr = find_attribute(name);
        if (attr == nullptr)
            return mkstr("E,attribute '%s' not found", name.c_str());

        property_base* prop = dynamic_cast<property_base*>(attr);
        ss << "," << escape(prop ? prop->str() : attr->name(), ",");
    }

    return ss.str();
}

string vspserver::handle_seta(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    string name = args[1];
    vector<string> values(args.begin() + 2, args.end());

    sc_attr_base* attr = find_attribute(name);
    if (attr == nullptr)
        return mkstr("E,attribute '%s' not found", name.c_str());

    property_base* prop = dynamic_cast<property_base*>(attr);
    if (prop == nullptr)
        return mkstr("E,attribute '%s' not writable", name.c_str());

    if (values.size() < prop->count_min()) {
        return mkstr("E,attribute '%s' at least %zu initializers (%zu given)",
                     name.c_str(), prop->count_min(), values.size());
    }

    if (values.size() > prop->count_max()) {
        return mkstr("E,attribute '%s' at most %zu initializers (%zu given)",
                     name.c_str(), prop->count_max(), values.size());
    }

    prop->assign(values);

    return "OK";
}

string vspserver::handle_mkbp(int client, const string& cmd) {
    return find_client(client)->handle_mkbp(cmd);
}

string vspserver::handle_rmbp(int client, const string& cmd) {
    return find_client(client)->handle_rmbp(cmd);
}

string vspserver::handle_mkwp(int client, const string& cmd) {
    return find_client(client)->handle_mkwp(cmd);
}

string vspserver::handle_rmwp(int client, const string& cmd) {
    return find_client(client)->handle_rmwp(cmd);
}

string vspserver::handle_setsm(int client, const string& cmd) {
    return find_client(client)->handle_setsm(cmd);
}

string vspserver::handle_lreg(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    const auto regs = tgt->cpuregs();

    stringstream ss;
    ss << "OK";
    for (const auto& reg : regs)
        ss << "," << reg.name << ":" << reg.size;
    return ss.str();
}

string vspserver::handle_getr(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    stringstream ss;
    ss << "OK";

    bool bulk = args.size() > 3;
    for (size_t i = 2; i < args.size(); i++) {
        const cpureg* reg = tgt->find_cpureg(args[i]);
        if (reg == nullptr)
            return mkstr("E,no such register: %s", args[i].c_str());

        vector<u8> data(reg->total_size());
        bool ok = reg->read(data.data(), data.size());
        if (!ok && !bulk)
            return mkstr("E,error reading %s", args[i].c_str());

        if (bulk)
            ss << ",";
        for (size_t j = 0; ok && j < data.size(); j++)
            ss << mkstr(bulk ? "%02hhx" : ",0x%02hhx", data[j]);
    }

    return ss.str();
}

string vspserver::handle_setr(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 4)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    const cpureg* reg = tgt->find_cpureg(args[2]);
    if (reg == nullptr)
        return mkstr("E,no such register: %s", args[2].c_str());

    vector<u8> data;
    for (size_t i = 3; i < args.size(); i++)
        data.push_back(from_string<u8>(args[i]));

    if (!reg->write(data.data(), data.size()))
        return mkstr("E,error writing %s", args[2].c_str());

    return mkstr("OK,%zu bytes written", data.size());
}

string vspserver::handle_vapa(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 phys = ~0ull;
    u64 virt = from_string<u64>(args[2]);

    if (!tgt->virt_to_phys(virt, phys))
        return "E,translation error";

    return mkstr("OK,0x%llx", phys);
}

string vspserver::handle_vread(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 4)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 addr = from_string<u64>(args[2]);
    u64 size = from_string<u64>(args[3]);
    if (size > 4096)
        return mkstr("E,too much data requested %llu / 4096", size);

    bool with_status = args.size() > 4 && args[4] == "status";

    vector<u8> data(size);
    vector<vmem_status> status(size);
    tgt->read_vmem_dbg(addr, data.data(), data.size(), status.data());

    stringstream ss;
    ss << "OK";
    for (size_t i = 0; i < data.size(); i++) {
        if (!with_status)
            ss << mkstr(",0x%02hhx", data[i]);
        else if (status[i] == VMEM_MMU_FAULT)
            ss << ",--";
        else if (status[i] == VMEM_BUS_ERROR)
            ss << ",**";
        else
            ss << mkstr(",%02hhx", data[i]);
    }

    return ss.str();
}

string vspserver::handle_lsym(int client, const string& cmd) {
    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    const symtab& syms = tgt->symbols();
    stringstream ss;
    ss << "OK";
    for (const auto& func : syms.functions()) {
        ss << mkstr(",F,0x%llx,%llu,", func.virt_addr(), func.size())
           << escape(func.name(), ",");
    }
    for (const auto& obj : syms.objects()) {
        ss << mkstr(",O,0x%llx,%llu,", obj.virt_addr(), obj.size())
           << escape(obj.name(), ",");
    }

    return ss.str();
}

static string symbol_fields(const symbol* sym, u64 addr) {
    if (sym == nullptr)
        return ",,";
    return mkstr(",%s,0x%llx", escape(sym->name(), ",").c_str(),
                 addr - sym->virt_addr());
}

string vspserver::handle_disas(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 4)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 addr = from_string<u64>(args[2]);
    u64 count = from_string<u64>(args[3]);
    if (count > 1024)
        return mkstr("E,too many instructions requested %llu / 1024", count);

    vector<disassembly> insns;
    tgt->disassemble(addr, count, insns);
    if (insns.empty() && count > 0)
        return "E,disassembler reported error";

    u64 pgsz = 0;
    bool paged = tgt->page_size(pgsz);

    stringstream ss;
    ss << "OK";
    for (const auto& insn : insns) {
        u64 phys = insn.addr;
        ss << mkstr(",0x%llx,", insn.addr);
        if (!paged || tgt->virt_to_phys(insn.addr, phys))
            ss << mkstr("0x%llx", phys);

        ss << ",";
        for (u64 i = 0; i < insn.size; i++)
            ss << mkstr("%02hhx", insn.insn[i]);

        ss << symbol_fields(insn.sym, insn.addr) << ","
           << escape(insn.code, ",");
    }

    return ss.str();
}

string vspserver::handle_stack(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 limit = args.size() > 2 ? from_string<u64>(args[2]) : 64;

    vector<stackframe> frames;
    tgt->stacktrace(frames, limit);

    stringstream ss;
    ss << "OK";
    for (const auto& frame : frames) {
        ss << mkstr(",0x%llx,0x%llx", frame.program_counter,
                    frame.frame_pointer)
           << symbol_fields(frame.sym, frame.program_counter);
    }

    return ss.str();
}

string vspserver::handle_vwrite(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 addr = from_string<u64>(args[2]);

    vector<u8> data;
    for (size_t i = 3; i < args.size(); i++)
        data.push_back(from_string<u8>(args[i]));

    size_t n = tgt->write_vmem_dbg(addr, data.data(), data.size());
    return mkstr("OK,%zu bytes written", n);
}

string vspserver::handle_pread(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 4)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 addr = from_string<u64>(args[2]);
    u64 size = from_string<u64>(args[3]);
    if (size > 4096)
        return mkstr("E,too much data requested %llu / 4096", size);

    vector<u8> data(size);
    tgt->read_pmem_dbg(addr, data.data(), data.size());

    stringstream ss;
    ss << "OK";
    for (u8 ch : data)
        ss << mkstr(",0x%02hhx", ch);
    return ss.str();
}

string vspserver::handle_pwrite(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 3)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    u64 addr = from_string<u64>(args[2]);

    vector<u8> data;
    for (size_t i = 3; i < args.size(); i++)
        data.push_back(from_string<u8>(args[i]));

    size_t n = tgt->write_pmem_dbg(addr, data.data(), data.size());
    return mkstr("OK,%zu bytes written", n);
}

string vspserver::handle_arch(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    const char* arch = tgt->arch();
    if (arch == nullptr)
        return "E,architecture not defined by target";

    return mkstr("OK,%s", arch);
}

string vspserver::handle_tinfo(int client, const string& cmd) {
    if (is_running())
        return "E,simulation running";

    vector<string> args = split(cmd, ',');
    if (args.size() < 2)
        return mkstr("E,insufficient arguments %zu", args.size());

    target* tgt = target::find(args[1]);
    if (tgt == nullptr)
        return mkstr("E,no such target: %s", args[1].c_str());

    return mkstr("OK,id:0x%llx,pc:0x%llx,lr:0x%llx,sp:0x%llx,fp:0x%llx",
                 tgt->core_id(), tgt->program_counter(), tgt->link_register(),
                 tgt->stack_pointer(), tgt->frame_pointer());
}

string vspserver::handle_sub(int client, const string& cmd) {
    return find_client(client)->handle_sub(cmd);
}

string vspserver::handle_unsub(int client, const string& cmd) {
    return find_client(client)->handle_unsub(cmd);
}

string vspserver::handle_sebs(int client, const string& cmd) {
    return find_client(client)->handle_sebs(cmd);
}

string vspserver::handle_sebm(int client, const string& cmd) {
    return find_client(client)->handle_sebm(cmd);
}

void vspserver::disconnect_all() {
    unordered_map<int, shared_ptr<vspclient>> clients;
    {
        lock_guard<mutex> guard(m_clients_mtx);
        clients.swap(m_clients);
    }

    for (const auto& [id, client] : clients)
        disconnect(id);
}

void vspserver::force_quit() {
    stop();
    suspender::quit();
}

void vspserver::notify_step_complete() {
    for (const auto& client : all_clients())
        client->notify_step_complete();
}

bool vspserver::check_suspension_point() {
    if (m_finished)
        return !all_clients().empty();

    bool soft_stop = false;

    for (const auto& client : all_clients())
        soft_stop |= client->soft_stop_requested();

    if (soft_stop) {
        for (auto& target : target::all()) {
            if (!target->is_suspendable())
                return false;
        }
    }

    return true;
}

vspserver::vspserver(const string& server_host, u16 server_port):
    rspserver(server_host, server_port, 16),
    suspender("vspserver"),
    m_announce(mwr::temp_dir() + mkstr("/vcml_session_%u", mwr::getpid())),
    m_duration(),
    m_finished(false),
    m_events_full(false),
    m_clients_mtx(),
    m_clients() {
    VCML_ERROR_ON(session != nullptr, "vspserver already created");
    session = this;
    atexit(&cleanup_session);

    register_handler("version", &vspserver::handle_version);
    register_handler("status", &vspserver::handle_status);
    register_handler("resume", &vspserver::handle_resume);
    register_handler("step", &vspserver::handle_step);
    register_handler("stop", &vspserver::handle_stop);
    register_handler("quit", &vspserver::handle_quit);
    register_handler("list", &vspserver::handle_list);
    register_handler("exec", &vspserver::handle_exec);
    register_handler("getq", &vspserver::handle_getq);
    register_handler("setq", &vspserver::handle_setq);
    register_handler("geta", &vspserver::handle_geta);
    register_handler("seta", &vspserver::handle_seta);
    register_handler("mkbp", &vspserver::handle_mkbp);
    register_handler("rmbp", &vspserver::handle_rmbp);
    register_handler("mkwp", &vspserver::handle_mkwp);
    register_handler("rmwp", &vspserver::handle_rmwp);
    register_handler("lreg", &vspserver::handle_lreg);
    register_handler("getr", &vspserver::handle_getr);
    register_handler("setr", &vspserver::handle_setr);
    register_handler("vapa", &vspserver::handle_vapa);
    register_handler("vread", &vspserver::handle_vread);
    register_handler("lsym", &vspserver::handle_lsym);
    register_handler("disas", &vspserver::handle_disas);
    register_handler("stack", &vspserver::handle_stack);
    register_handler("vwrite", &vspserver::handle_vwrite);
    register_handler("pread", &vspserver::handle_pread);
    register_handler("pwrite", &vspserver::handle_pwrite);
    register_handler("setsm", &vspserver::handle_setsm);
    register_handler("arch", &vspserver::handle_arch);
    register_handler("tinfo", &vspserver::handle_tinfo);
    register_handler("sub", &vspserver::handle_sub);
    register_handler("unsub", &vspserver::handle_unsub);
    register_handler("sebs", &vspserver::handle_sebs);
    register_handler("sebm", &vspserver::handle_sebm);

    // Create announce file
    ofstream of(m_announce.c_str());
    of << announce_host(server_host) << std::endl
       << std::dec << port() << std::endl
       << mwr::username() << std::endl
       << mwr::progname() << std::endl;
}

vspserver::~vspserver() {
    shutdown();
    disconnect_all();
    cleanup();
    session = nullptr;
}

void vspserver::start() {
    // Finish elaboration first before processing commands
    sc_start(SC_ZERO_TIME);
    suspend();

    run_async();

    log_info("vspserver waiting on port %hu", port());

    while (sim_running()) {
        suspender::handle_requests();

        if (!sim_running())
            break;

        if (m_duration == sc_max_time())
            sc_start();
        else {
            sc_start(m_duration);
            notify_step_complete();
        }
    }
}

void vspserver::cleanup() {
    if (!mwr::file_exists(m_announce))
        return;

    std::error_code ec;
    if (!std::filesystem::remove(m_announce)) {
        log_warn("failed to remove file '%s': %s", m_announce.c_str(),
                 ec.message().c_str());
    }
}

void vspserver::linger() {
    m_finished = true;

    size_t n = all_clients().size();
    if (n == 0 || suspender::quitting())
        return;

    log_info("simulation finished, waiting for %zu vspclient(s) to leave", n);
    suspend();
    suspender::handle_requests();
}

void vspserver::update() {
    if (!sim_running())
        return;

    if (m_finished) {
        if (all_clients().empty())
            resume();
        return;
    }

    m_duration = sc_max_time();

    sc_time until = sc_max_time();
    auto clients = all_clients();
    bool stopped = clients.empty();

    for (const auto& client : clients) {
        stopped |= client->stop_requested();
        until = min(until, client->until());
    }

    if (stopped && !is_suspending()) {
        sc_pause();
        suspend();
    }

    if (!stopped && is_suspending()) {
        m_duration = until < sc_max_time() ? until - sc_time_stamp() : until;
        sc_pause();
        resume();
    }
}

void vspserver::handle_connect(int client, const string& peer, u16 port) {
    log_info("vspserver connected to client %d at %s", client, peer.c_str());
    auto vsp = std::make_shared<vspclient>(*this, client, peer, port);
    {
        lock_guard<mutex> guard(m_clients_mtx);
        m_clients[client] = std::move(vsp);
    }

    update();
}

void vspserver::handle_disconnect(int client) {
    shared_ptr<vspclient> vsp;
    {
        lock_guard<mutex> guard(m_clients_mtx);
        auto it = m_clients.find(client);
        if (it == m_clients.end())
            return;

        vsp = std::move(it->second);
        m_clients.erase(it);
    }

    log_info("vspclient %d disconnected", client);

    // the client destructor removes its breakpoints and watchpoints from the
    // targets, so we must make sure the simulation is paused at that point
    bool was_running = !is_suspending();
    suspend();

    // also end the current sc_start call, like update does for a stop:
    // its duration was computed for the old set of clients, so a later
    // resume must start a new one with the duration the remaining or new
    // clients ask for
    if (was_running)
        sc_pause();

    vsp.reset();
    update();
}

void vspserver::wait_for_event_space() {
    if (!m_events_full || !is_sysc_thread())
        return;

    m_events_full = false;
    for (const auto& client : all_clients())
        client->wait_for_event_space();
}

vspserver* vspserver::instance() {
    return session;
}

} // namespace debugging
} // namespace vcml
