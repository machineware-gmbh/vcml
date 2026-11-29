/******************************************************************************
 *                                                                            *
 * Copyright (C) 2022 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "vcml/debugging/gdbarch.h"

namespace vcml {
namespace debugging {

bool gdbfeature::collect_regs(const target& t, vector<const cpureg*>& regs,
                              vector<string>& missing) const {
    regs.clear();
    missing.clear();
    for (const auto& reg : registers) {
        if (const cpureg* r = t.find_cpureg(reg.name))
            regs.push_back(r);
        else
            missing.push_back(reg.name);
    }

    std::sort(regs.begin(), regs.end(),
              [](const cpureg* a, const cpureg* b) -> bool {
                  return a->regno < b->regno;
              });

    return missing.empty();
}

static string vec_union_type(size_t vlen) {
    return mkstr("vector_union_%zu", vlen);
}

static void write_vec_union(size_t vlen, ostream& os) {
    struct vec_type_size {
        const char* gdb_type;
        const char* id;
        size_t size;
        const char suffix;
    };

    static constexpr vec_type_size vec_lanes[] = {
        { "uint128", "quads", 128, 'q' }, { "uint64", "longs", 64, 'l' },
        { "uint32", "words", 32, 'w' },   { "uint16", "shorts", 16, 's' },
        { "uint8", "bytes", 8, 'b' },
    };

    for (auto& vec : vec_lanes) {
        if (vec.size <= vlen) {
            os << "<vector id=\"vl" << vlen << "_" << vec.id << "\""
               << " type=\"" << vec.gdb_type << "\""
               << " count=\"" << vlen / vec.size << "\" />" << std::endl;
        }
    }

    os << "<union id=\"" << vec_union_type(vlen) << "\">" << std::endl;

    for (auto& vec : vec_lanes) {
        if (vec.size <= vlen) {
            os << "<field name=\"" << vec.suffix << "\""
               << "  type=\"vl" << vlen << "_" << vec.id << "\"/>"
               << std::endl;
        }
    }

    os << "</union>" << std::endl;
}

gdbregister::gdbregister(const char* spec): name(spec), type() {
    size_t pos = name.find(':');
    if (pos != string::npos) {
        type = name.substr(pos + 1);
        name.erase(pos);
    }
}

string gdbregister::type_of(const cpureg& reg) const {
    if (!type.empty())
        return type;
    if (reg.count > 1)
        return vec_union_type(reg.total_width());
    return "";
}

string gdbfeature::group_of(const cpureg& reg) const {
    if (reg.count > 1)
        return "vector";
    return group;
}

const gdbregister& gdbfeature::find_register(const string& nm) const {
    for (const auto& reg : registers) {
        if (reg.name == nm)
            return reg;
    }

    VCML_ERROR("register %s not found in feature %s", nm.c_str(), name);
}

void gdbfeature::write_xml(const target& t, ostream& os) const {
    vector<const cpureg*> cpuregs;
    if (!collect_regs(t, cpuregs) || cpuregs.empty())
        return;

    os << "<feature name=\"" << name << "\">" << std::endl;
    if (types)
        os << types << std::endl;

    std::set<size_t> vlens;
    for (const cpureg* reg : cpuregs) {
        if (reg->count > 1 && vlens.insert(reg->total_width()).second)
            write_vec_union(reg->total_width(), os);

        os << "<reg name=\"" << reg->name << "\""
           << " regnum=\"" << reg->regno << "\""
           << " bitsize=\"" << reg->total_width() << "\"";

        string group = group_of(*reg);
        if (!group.empty())
            os << " group=\"" << group << "\"";

        string type = find_register(reg->name).type_of(*reg);
        if (!type.empty())
            os << " type=\"" << type << "\"";

        os << " />" << std::endl;
    }

    os << "</feature>" << std::endl;
}

static vector<gdbarch*>& all_gdbarchs() {
    static vector<gdbarch*> archs;
    return archs;
}

const gdbarch* gdbarch::lookup(const string& name) {
    if (name.empty())
        return nullptr;

    const vector<gdbarch*>& all = all_gdbarchs();
    for (auto arch : all)
        if (name.compare(arch->name) == 0)
            return arch;

    return nullptr;
}

gdbarch::gdbarch(const char* nm, const char* gdb, const char* abi,
                 const vector<gdbfeature>& feats):
    name(nm), gdb_name(gdb), abi_name(abi), features(feats) {
    VCML_ERROR_ON(lookup(name), "gdbarch %s already exists", name);
    all_gdbarchs().push_back(this);
}

gdbarch::~gdbarch() {
    stl_remove(all_gdbarchs(), this);
}

void gdbarch::write_xml(target& t, ostream& os) const {
    os << "<?xml version=\"1.0\"?>" << std::endl
       << "<!DOCTYPE target SYSTEM \"gdb-target.dtd\">" << std::endl
       << "<target version=\"1.0\">" << std::endl;

    os << "<architecture>" << gdb_name << "</architecture>" << std::endl;
    if (abi_name && strlen(abi_name))
        os << "<osabi>" << abi_name << "</osabi>" << std::endl;

    // allow targets to write their xml first to define custom types
    t.write_gdb_xml_feature(os);

    for (auto& feat : features)
        feat.write_xml(t, os);

    os << "</target>" << std::endl;
}

bool gdbarch::collect_core_regs(const target& t,
                                vector<const cpureg*>& r) const {
    if (features.empty())
        return false;
    if (!features[0].collect_regs(t, r) || r.empty())
        return false;
    return !r.empty();
}

static const char* const AARCH64_CORE_TYPES = R"(
<flags id="cpsr_flags" size="4">
  <field name="SP" start="0" end="0"/>
  <field name="EL" start="2" end="3"/>
  <field name="nRW" start="4" end="4"/>
  <field name="F" start="6" end="6"/>
  <field name="I" start="7" end="7"/>
  <field name="A" start="8" end="8"/>
  <field name="D" start="9" end="9"/>
  <field name="BTYPE" start="10" end="11"/>
  <field name="SSBS" start="12" end="12"/>
  <field name="IL" start="20" end="20"/>
  <field name="SS" start="21" end="21"/>
  <field name="PAN" start="22" end="22"/>
  <field name="UAO" start="23" end="23"/>
  <field name="DIT" start="24" end="24"/>
  <field name="TCO" start="25" end="25"/>
  <field name="V" start="28" end="28"/>
  <field name="C" start="29" end="29"/>
  <field name="Z" start="30" end="30"/>
  <field name="N" start="31" end="31"/>
</flags>
)";

static const char* const AARCH64_FPU_TYPES = R"(
<vector id="v2d" type="ieee_double" count="2"/>
<vector id="v2u" type="uint64" count="2"/>
<vector id="v2i" type="int64" count="2"/>
<vector id="v4f" type="ieee_single" count="4"/>
<vector id="v4u" type="uint32" count="4"/>
<vector id="v4i" type="int32" count="4"/>
<vector id="v8f" type="ieee_half" count="8"/>
<vector id="v8u" type="uint16" count="8"/>
<vector id="v8i" type="int16" count="8"/>
<vector id="v8bf16" type="bfloat16" count="8"/>
<vector id="v16u" type="uint8" count="16"/>
<vector id="v16i" type="int8" count="16"/>
<vector id="v1u" type="uint128" count="1"/>
<vector id="v1i" type="int128" count="1"/>
<union id="vnd">
  <field name="f" type="v2d"/>
  <field name="u" type="v2u"/>
  <field name="s" type="v2i"/>
</union>
<union id="vns">
  <field name="f" type="v4f"/>
  <field name="u" type="v4u"/>
  <field name="s" type="v4i"/>
</union>
<union id="vnh">
  <field name="bf" type="v8bf16"/>
  <field name="f" type="v8f"/>
  <field name="u" type="v8u"/>
  <field name="s" type="v8i"/>
</union>
<union id="vnb">
  <field name="u" type="v16u"/>
  <field name="s" type="v16i"/>
</union>
<union id="vnq">
  <field name="u" type="v1u"/>
  <field name="s" type="v1i"/>
</union>
<union id="aarch64v">
  <field name="d" type="vnd"/>
  <field name="s" type="vns"/>
  <field name="h" type="vnh"/>
  <field name="b" type="vnb"/>
  <field name="q" type="vnq"/>
</union>
<flags id="fpsr_flags" size="4">
  <field name="IOC" start="0" end="0"/>
  <field name="DZC" start="1" end="1"/>
  <field name="OFC" start="2" end="2"/>
  <field name="UFC" start="3" end="3"/>
  <field name="IXC" start="4" end="4"/>
  <field name="IDC" start="7" end="7"/>
  <field name="QC" start="27" end="27"/>
  <field name="V" start="28" end="28"/>
  <field name="C" start="29" end="29"/>
  <field name="Z" start="30" end="30"/>
  <field name="N" start="31" end="31"/>
</flags>
<flags id="fpcr_flags" size="4">
  <field name="FIZ" start="0" end="0"/>
  <field name="AH" start="1" end="1"/>
  <field name="NEP" start="2" end="2"/>
  <field name="IOE" start="8" end="8"/>
  <field name="DZE" start="9" end="9"/>
  <field name="OFE" start="10" end="10"/>
  <field name="UFE" start="11" end="11"/>
  <field name="IXE" start="12" end="12"/>
  <field name="EBF" start="13" end="13"/>
  <field name="IDE" start="15" end="15"/>
  <field name="Len" start="16" end="18"/>
  <field name="FZ16" start="19" end="19"/>
  <field name="Stride" start="20" end="21"/>
  <field name="RMode" start="22" end="23"/>
  <field name="FZ" start="24" end="24"/>
  <field name="DN" start="25" end="25"/>
  <field name="AHP" start="26" end="26"/>
</flags>
)";

static const char* const ARM_CORE_TYPES = R"(
<flags id="cpsr_flags" size="4">
  <field name="M" start="0" end="4"/>
  <field name="T" start="5" end="5"/>
  <field name="F" start="6" end="6"/>
  <field name="I" start="7" end="7"/>
  <field name="A" start="8" end="8"/>
  <field name="E" start="9" end="9"/>
  <field name="IT_HI" start="10" end="15"/>
  <field name="GE" start="16" end="19"/>
  <field name="IL" start="20" end="20"/>
  <field name="DIT" start="21" end="21"/>
  <field name="PAN" start="22" end="22"/>
  <field name="SSBS" start="23" end="23"/>
  <field name="J" start="24" end="24"/>
  <field name="IT_LO" start="25" end="26"/>
  <field name="Q" start="27" end="27"/>
  <field name="V" start="28" end="28"/>
  <field name="C" start="29" end="29"/>
  <field name="Z" start="30" end="30"/>
  <field name="N" start="31" end="31"/>
</flags>
)";

static const char* const ARM_M_PROFILE_TYPES = R"(
<flags id="xpsr_flags" size="4">
  <field name="EXC" start="0" end="8"/>
  <field name="IT_HI" start="10" end="15"/>
  <field name="GE" start="16" end="19"/>
  <field name="T" start="24" end="24"/>
  <field name="IT_LO" start="25" end="26"/>
  <field name="Q" start="27" end="27"/>
  <field name="V" start="28" end="28"/>
  <field name="C" start="29" end="29"/>
  <field name="Z" start="30" end="30"/>
  <field name="N" start="31" end="31"/>
</flags>
)";

static const char* const OR1K_TYPES = R"(
<flags id="sr_flags" size="4">
  <field name="SM" start="0" end="0"/>
  <field name="TEE" start="1" end="1"/>
  <field name="IEE" start="2" end="2"/>
  <field name="DCE" start="3" end="3"/>
  <field name="ICE" start="4" end="4"/>
  <field name="DME" start="5" end="5"/>
  <field name="IME" start="6" end="6"/>
  <field name="LEE" start="7" end="7"/>
  <field name="CE" start="8" end="8"/>
  <field name="F" start="9" end="9"/>
  <field name="CY" start="10" end="10"/>
  <field name="OV" start="11" end="11"/>
  <field name="OVE" start="12" end="12"/>
  <field name="DSX" start="13" end="13"/>
  <field name="EPH" start="14" end="14"/>
  <field name="FO" start="15" end="15"/>
  <field name="SUMRA" start="16" end="16"/>
  <field name="CID" start="28" end="31"/>
</flags>
)";

const gdbarch gdbarch::AARCH64 = gdbarch(
    "aarch64", "aarch64", "none",
    {
        { "org.gnu.gdb.aarch64.core",
          "general",
          { "x0",          "x1",
            "x2",          "x3",
            "x4",          "x5",
            "x6",          "x7",
            "x8",          "x9",
            "x10",         "x11",
            "x12",         "x13",
            "x14",         "x15",
            "x16",         "x17",
            "x18",         "x19",
            "x20",         "x21",
            "x22",         "x23",
            "x24",         "x25",
            "x26",         "x27",
            "x28",         "x29",
            "x30",         "sp:data_ptr",
            "pc:code_ptr", "cpsr:cpsr_flags" },
          AARCH64_CORE_TYPES },
        { "org.gnu.gdb.aarch64.fpu",
          "float",
          { "v0:aarch64v",    "v1:aarch64v",  "v2:aarch64v",
            "v3:aarch64v",    "v4:aarch64v",  "v5:aarch64v",
            "v6:aarch64v",    "v7:aarch64v",  "v8:aarch64v",
            "v9:aarch64v",    "v10:aarch64v", "v11:aarch64v",
            "v12:aarch64v",   "v13:aarch64v", "v14:aarch64v",
            "v15:aarch64v",   "v16:aarch64v", "v17:aarch64v",
            "v18:aarch64v",   "v19:aarch64v", "v20:aarch64v",
            "v21:aarch64v",   "v22:aarch64v", "v23:aarch64v",
            "v24:aarch64v",   "v25:aarch64v", "v26:aarch64v",
            "v27:aarch64v",   "v28:aarch64v", "v29:aarch64v",
            "v30:aarch64v",   "v31:aarch64v", "fpsr:fpsr_flags",
            "fpcr:fpcr_flags" },
          AARCH64_FPU_TYPES },
        { "org.gnu.gdb.aarch64.sve",
          "vector",
          { "z0",  "z1",  "z2",  "z3",  "z4",  "z5",   "z6",  "z7",  "z8",
            "z9",  "z10", "z11", "z12", "z13", "z14",  "z15", "z16", "z17",
            "z18", "z19", "z20", "z21", "z22", "z23",  "z24", "z25", "z26",
            "z27", "z28", "z29", "z30", "z31", "p0",   "p1",  "p2",  "p3",
            "p4",  "p5",  "p6",  "p7",  "p8",  "p9",   "p10", "p11", "p12",
            "p13", "p14", "p15", "ffr", "vg",  "fpsr", "fpcr" } },
        { "org.gnu.gdb.aarch64.pauth",
          "system",
          { "pauth_dmask", "pauth_cmask" } },
    });

const gdbarch gdbarch::ARM = gdbarch(
    "arm", "arm", "none",
    {
        { "org.gnu.gdb.arm.core",
          "general",
          { "r0:uint32", "r1:uint32", "r2:uint32", "r3:uint32", "r4:uint32",
            "r5:uint32", "r6:uint32", "r7:uint32", "r8:uint32", "r9:uint32",
            "r10:uint32", "r11:uint32", "r12:uint32", "sp:data_ptr", "lr",
            "pc:code_ptr", "cpsr:cpsr_flags" },
          ARM_CORE_TYPES },
        { "org.gnu.gdb.arm.m-profile",
          "general",
          { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10",
            "r11", "r12", "sp:data_ptr", "lr", "pc:code_ptr",
            "xpsr:xpsr_flags" },
          ARM_M_PROFILE_TYPES },
        { "org.gnu.gdb.arm.fpa",
          "float",
          { "f0:arm_fpa_ext", "f1:arm_fpa_ext", "f2:arm_fpa_ext",
            "f3:arm_fpa_ext", "f4:arm_fpa_ext", "f5:arm_fpa_ext",
            "f6:arm_fpa_ext", "f7:arm_fpa_ext", "fps" } },
        { "org.gnu.gdb.arm.vfp",
          "float",
          { "d0:ieee_double", "d1:ieee_double", "d2:ieee_double",
            "d3:ieee_double", "d4:ieee_double", "d5:ieee_double",
            "d6:ieee_double", "d7:ieee_double", "d8:ieee_double",
            "d9:ieee_double", "d10:ieee_double", "d11:ieee_double",
            "d12:ieee_double", "d13:ieee_double", "d14:ieee_double",
            "d15:ieee_double", "fpscr" } },
    });

const gdbarch gdbarch::ARM_M = gdbarch(
    "arm-m", "arm", "none",
    {
        { "org.gnu.gdb.arm.m-profile",
          "general",
          { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10",
            "r11", "r12", "sp:data_ptr", "lr", "pc:code_ptr",
            "xpsr:xpsr_flags" },
          ARM_M_PROFILE_TYPES },
        { "org.gnu.gdb.arm.vfp",
          "float",
          { "d0:ieee_double", "d1:ieee_double", "d2:ieee_double",
            "d3:ieee_double", "d4:ieee_double", "d5:ieee_double",
            "d6:ieee_double", "d7:ieee_double", "d8:ieee_double",
            "d9:ieee_double", "d10:ieee_double", "d11:ieee_double",
            "d12:ieee_double", "d13:ieee_double", "d14:ieee_double",
            "d15:ieee_double", "fpscr" } },
        { "org.gnu.gdb.arm.m-system",
          "system",
          { "msp:data_ptr", "psp:data_ptr" } },
    });

const gdbarch gdbarch::AVR = gdbarch(
    "avr", "avr", "none",
    {
        { "org.gnu.gdb.avr.core",
          "general",
          { "r0",  "r1",  "r2",  "r3",  "r4",  "r5",   "r6",  "r7",  "r8",
            "r9",  "r10", "r11", "r12", "r13", "r14",  "r15", "r16", "r17",
            "r18", "r19", "r20", "r21", "r22", "r23",  "r24", "r25", "r26",
            "r27", "r28", "r29", "r30", "r31", "sreg", "sp",  "pc2" } },
    });

const gdbarch gdbarch::OR1K = gdbarch(
    "or1k", "or1k", "none",
    {
        { "org.gnu.gdb.or1k.group0",
          "general",
          { "r0",           "r1:data_ptr",  "r2:data_ptr", "r3",
            "r4",           "r5",           "r6",          "r7",
            "r8",           "r9:code_ptr",  "r10",         "r11",
            "r12",          "r13",          "r14",         "r15",
            "r16",          "r17",          "r18",         "r19",
            "r20",          "r21",          "r22",         "r23",
            "r24",          "r25",          "r26",         "r27",
            "r28",          "r29",          "r30",         "r31",
            "ppc:code_ptr", "npc:code_ptr", "sr:sr_flags" },
          OR1K_TYPES },
    });

const gdbarch gdbarch::RISCV = gdbarch(
    "riscv", "riscv", "none",
    {
        { "org.gnu.gdb.riscv.cpu",
          "general",
          { "zero", "ra:code_ptr", "sp:data_ptr", "gp:data_ptr", "tp:data_ptr",
            "t0",   "t1",          "t2",          "s0:data_ptr", "s1",
            "a0",   "a1",          "a2",          "a3",          "a4",
            "a5",   "a6",          "a7",          "s2",          "s3",
            "s4",   "s5",          "s6",          "s7",          "s8",
            "s9",   "s10",         "s11",         "t3",          "t4",
            "t5",   "t6",          "pc:code_ptr" } },
        { "org.gnu.gdb.riscv.fpu",
          "float",
          { "ft0:float",  "ft1:float",  "ft2:float",  "ft3:float", "ft4:float",
            "ft5:float",  "ft6:float",  "ft7:float",  "fs0:float", "fs1:float",
            "fa0:float",  "fa1:float",  "fa2:float",  "fa3:float", "fa4:float",
            "fa5:float",  "fa6:float",  "fa7:float",  "fs2:float", "fs3:float",
            "fs4:float",  "fs5:float",  "fs6:float",  "fs7:float", "fs8:float",
            "fs9:float",  "fs10:float", "fs11:float", "ft8:float", "ft9:float",
            "ft10:float", "ft11:float", "fflags",     "frm",       "fcsr" } },
        { "org.gnu.gdb.riscv.vector",
          "vector",
          { "v0",  "v1",  "v2",  "v3",  "v4",  "v5",  "v6",  "v7",
            "v8",  "v9",  "v10", "v11", "v12", "v13", "v14", "v15",
            "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23",
            "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31" } },
        { "org.gnu.gdb.riscv.virtual", "system", { "priv" } },
    });

} // namespace debugging
} // namespace vcml
