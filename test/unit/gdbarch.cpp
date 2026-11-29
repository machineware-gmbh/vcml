/******************************************************************************
 *                                                                            *
 * Copyright (C) 2026 MachineWare GmbH                                        *
 * All Rights Reserved                                                        *
 *                                                                            *
 * This work is licensed under the terms described in the LICENSE file found  *
 * in the root directory of this source tree.                                 *
 *                                                                            *
 ******************************************************************************/

#include "testing.h"

using namespace vcml::debugging;

class gdb_target : public sc_core::sc_module, public target
{
public:
    gdb_target(const sc_core::sc_module_name& nm):
        sc_module(nm), target(*(sc_core::sc_object*)this) {
        define_cpureg_rw(0, "r0", 4);
        define_cpureg_rw(1, "d0", 8);
        define_cpureg_rw(2, "q0", 8, 2);
        define_cpureg_rw(3, "fpscr", 4);
    }

    virtual bool read_reg_dbg(size_t regno, void* buf, size_t len) override {
        memset(buf, 0, len);
        return true;
    }
};

TEST(gdbfeature, write_xml) {
    gdb_target tgt("target");
    gdbfeature feature{ "test.feature", "", { "r0" } };
    ASSERT_TRUE(feature.supported(tgt));

    std::stringstream ss;
    feature.write_xml(tgt, ss);
    EXPECT_THAT(ss.str(), HasSubstr("<feature name=\"test.feature\">"));
    EXPECT_THAT(ss.str(),
                HasSubstr("<reg name=\"r0\" regnum=\"0\" bitsize=\"32\" />"));
}

TEST(gdbfeature, write_xml_group_and_type) {
    gdb_target tgt("target");
    gdbfeature feature{ "test.fpu",
                        "float",
                        { "d0:ieee_double", "q0", "fpscr" } };
    ASSERT_TRUE(feature.supported(tgt));

    std::stringstream ss;
    feature.write_xml(tgt, ss);
    EXPECT_THAT(ss.str(), HasSubstr("<reg name=\"d0\" regnum=\"1\" "
                                    "bitsize=\"64\" group=\"float\" "
                                    "type=\"ieee_double\" />"));
    EXPECT_THAT(ss.str(), HasSubstr("<union id=\"vector_union_128\">"));
    EXPECT_THAT(ss.str(), HasSubstr("<reg name=\"q0\" regnum=\"2\" "
                                    "bitsize=\"128\" group=\"vector\" "
                                    "type=\"vector_union_128\" />"));
    EXPECT_THAT(ss.str(), HasSubstr("<reg name=\"fpscr\" regnum=\"3\" "
                                    "bitsize=\"32\" group=\"float\" />"));
}

TEST(gdbfeature, missing) {
    gdb_target tgt("target");
    gdbfeature feature{ "test.feature", "", { "r0", "d1:ieee_double" } };

    vector<string> missing;
    EXPECT_FALSE(feature.supported(tgt, missing));
    EXPECT_EQ(missing, vector<string>{ "d1" });

    std::stringstream ss;
    feature.write_xml(tgt, ss);
    EXPECT_TRUE(ss.str().empty());
}
