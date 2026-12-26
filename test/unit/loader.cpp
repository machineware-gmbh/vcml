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

#ifndef MWR_MSVC

#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>

static u8* g_image = nullptr;
static size_t g_image_size = 0;
static size_t g_page_size = 0;
static size_t g_faults = 0;

static void handle_fault(int sig, siginfo_t* info, void* context) {
    u8* addr = (u8*)info->si_addr;
    if (addr < g_image || addr >= g_image + g_image_size)
        _exit(EXIT_FAILURE);

    uintptr_t page = (uintptr_t)addr & ~(uintptr_t)(g_page_size - 1);
    mprotect((void*)page, g_page_size, PROT_READ | PROT_WRITE);
    g_faults++;
}

class protected_loader : public module, public debugging::loader
{
public:
    struct sigaction oldsegv;
    struct sigaction oldbus;

    protected_loader(const sc_module_name& nm, size_t size):
        module(nm), debugging::loader(*this, false), oldsegv(), oldbus() {
        g_page_size = sysconf(_SC_PAGESIZE);
        g_image_size = size;
        g_image = (u8*)mmap(nullptr, size, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        VCML_ERROR_ON(g_image == MAP_FAILED, "mmap failed");

        struct sigaction action = {};
        action.sa_flags = SA_SIGINFO;
        action.sa_sigaction = handle_fault;
        sigemptyset(&action.sa_mask);
        sigaction(SIGSEGV, &action, &oldsegv);
        sigaction(SIGBUS, &action, &oldbus);
    }

    virtual ~protected_loader() {
        sigaction(SIGSEGV, &oldsegv, nullptr);
        sigaction(SIGBUS, &oldbus, nullptr);
        munmap(g_image, g_image_size);
        g_image = nullptr;
    }

    void protect() {
        memset(g_image, 0xee, g_image_size);
        mprotect(g_image, g_image_size, PROT_READ);
        g_faults = 0;
    }

    virtual u8* allocate_image(u64 size, u64 offset) override {
        VCML_ERROR_ON(offset + size > g_image_size, "image out of bounds");
        return g_image + offset;
    }

    virtual void copy_image(const u8* img, u64 size, u64 offset) override {
        VCML_ERROR("images should be loaded directly");
    }
};

static string write_file(const string& name, const string& data) {
    string path = mwr::temp_dir() + "/vcml_loader_test_" + name;
    ofstream file(path, std::ios::binary);
    file.write(data.data(), data.size());
    return path;
}

static string make_pattern(size_t size) {
    string data(size, '\0');
    for (size_t i = 0; i < size; i++)
        data[i] = (char)(i * 7 + 3);
    return data;
}

static const size_t IMAGE_SIZE = 4 * MiB;
static const size_t DATA_SIZE = 600 * KiB;

TEST(loader, bin_protected) {
    // binary images must load into write-protected memory
    protected_loader loader("loader", IMAGE_SIZE);
    string data = make_pattern(DATA_SIZE);
    string path = write_file("image.bin", data);

    loader.protect();
    loader.load_image(path, 0x1000, debugging::IMAGE_BIN);
    EXPECT_GT(g_faults, 0);
    EXPECT_EQ(memcmp(g_image + 0x1000, data.data(), data.size()), 0);
    EXPECT_EQ(g_image[0xfff], 0xee);
    EXPECT_EQ(g_image[0x1000 + data.size()], 0xee);
    remove(path.c_str());
}

TEST(loader, uimage_protected) {
    // uImage payloads must load into write-protected memory
    protected_loader loader("loader", IMAGE_SIZE);
    string data = make_pattern(DATA_SIZE);

    auto be32 = [](u32 val) {
        string s(4, '\0');
        s[0] = (char)(val >> 24);
        s[1] = (char)(val >> 16);
        s[2] = (char)(val >> 8);
        s[3] = (char)(val >> 0);
        return s;
    };

    string header;
    header += be32(0x27051956);
    header += be32(0);
    header += be32(0);
    header += be32(data.size());
    header += be32(0);
    header += be32(0);
    header += be32(0);
    header += string("\x05\x1a\x02\x00", 4);
    header += string(32, '\0');
    ASSERT_EQ(header.size(), 0x40);

    string path = write_file("uImage", header + data);

    loader.protect();
    loader.load_image(path, 0x2000, debugging::IMAGE_UIMAGE);
    EXPECT_GT(g_faults, 0);
    EXPECT_EQ(memcmp(g_image + 0x2000, data.data(), data.size()), 0);
    EXPECT_EQ(g_image[0x1fff], 0xee);
    EXPECT_EQ(g_image[0x2000 + data.size()], 0xee);
    remove(path.c_str());
}

TEST(loader, elf_protected) {
    // elf segments must load into write-protected memory
    protected_loader loader("loader", IMAGE_SIZE);
    string path = get_resource_path("elf.elf");

    loader.protect();
    loader.load_image(path, -0x400000ull, debugging::IMAGE_ELF);
    EXPECT_GT(g_faults, 0);
    EXPECT_EQ(memcmp(g_image,
                     "\x7f"
                     "ELF",
                     4),
              0);
    EXPECT_EQ(g_image[0x201008], 4);
    EXPECT_EQ(g_image[0x201000], 0x42);
}

TEST(loader, srec_protected) {
    // srec records must load into write-protected memory
    protected_loader loader("loader", IMAGE_SIZE);
    string path = write_file("image.srec",
                             "S00600004844521B\n"
                             "S1071000DEADBEEFB0\n"
                             "S9031000EC\n");

    loader.protect();
    loader.load_image(path, 0, debugging::IMAGE_SREC);
    EXPECT_GT(g_faults, 0);
    EXPECT_EQ(memcmp(g_image + 0x1000, "\xde\xad\xbe\xef", 4), 0);
    EXPECT_EQ(g_image[0xfff], 0xee);
    EXPECT_EQ(g_image[0x1004], 0xee);
    remove(path.c_str());
}

TEST(loader, ihex_protected) {
    // ihex records must load into write-protected memory
    protected_loader loader("loader", IMAGE_SIZE);
    string path = write_file("image.ihex",
                             ":04200000DEADBEEFA4\n"
                             ":00000001FF\n");

    loader.protect();
    loader.load_image(path, 0, debugging::IMAGE_IHEX);
    EXPECT_GT(g_faults, 0);
    EXPECT_EQ(memcmp(g_image + 0x2000, "\xde\xad\xbe\xef", 4), 0);
    EXPECT_EQ(g_image[0x1fff], 0xee);
    EXPECT_EQ(g_image[0x2004], 0xee);
    remove(path.c_str());
}

#endif
