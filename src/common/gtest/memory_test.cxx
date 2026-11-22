/*
 * Copyright (c) 2026 Thomas Hugo Williams
 * License MIT <https://opensource.org/licenses/MIT>
 */

#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>

extern "C" {

#include "../memory.h"
#include "../mmresult.h"
#include "stubs/error_stubs.h"

int LocalIndex = 0;

MMINTEGER getinteger(const char *p) {
    return std::strtoll(p, nullptr, 10);
}

} // extern "C"

namespace {

class MemoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        LocalIndex = 0;
        TempMemoryIsChanged = false;
        ASSERT_EQ(kOk, memory_init(0));
    }

    void TearDown() override {
        EXPECT_EQ(kOk, memory_term());
    }
};

TEST_F(MemoryTest, AllocatesZeroedMemoryRoundedToPages) {
    auto *one_byte = static_cast<unsigned char *>(GetMemory(1));
    ASSERT_NE(nullptr, one_byte);
    EXPECT_EQ(0, one_byte[0]);
    EXPECT_EQ(PAGESIZE, UsedHeap());
    EXPECT_EQ(MEMORY_DEFAULT_HEAP_SIZE - 2 * PAGESIZE, FreeSpaceOnHeap());

    auto *one_page = static_cast<unsigned char *>(GetMemory(PAGESIZE));
    auto *over_one_page = static_cast<unsigned char *>(GetMemory(PAGESIZE + 1));
    ASSERT_NE(nullptr, one_page);
    ASSERT_NE(nullptr, over_one_page);
    EXPECT_EQ(0, one_page[0]);
    EXPECT_EQ(0, over_one_page[0]);
    EXPECT_EQ(4 * PAGESIZE, UsedHeap());

    FreeMemory(one_byte);
    EXPECT_EQ(3 * PAGESIZE, UsedHeap());
    FreeMemory(one_page);
    FreeMemory(over_one_page);
    EXPECT_EQ(0, UsedHeap());
    EXPECT_EQ(MEMORY_DEFAULT_HEAP_SIZE - PAGESIZE, FreeSpaceOnHeap());
}

TEST_F(MemoryTest, FreeMemoryIgnoresAlreadyFreedBlocks) {
    void *block = GetMemory(PAGESIZE + 1);
    ASSERT_NE(nullptr, block);
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());

    FreeMemory(block);
    EXPECT_EQ(0, UsedHeap());
    FreeMemory(block);
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, ReallocKeepsOrGrowsAllocationAndPreservesContents) {
    auto *block = static_cast<unsigned char *>(GetMemory(8));
    ASSERT_NE(nullptr, block);
    std::memcpy(block, "memory", 7);

    EXPECT_EQ(block, ReAllocMemory(block, 8));
    EXPECT_EQ(block, ReAllocMemory(block, 1));
    EXPECT_EQ(PAGESIZE, UsedHeap());

    auto *larger = static_cast<unsigned char *>(ReAllocMemory(block, PAGESIZE + 1));
    ASSERT_NE(nullptr, larger);
    EXPECT_STREQ("memory", reinterpret_cast<char *>(larger));
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());

    FreeMemory(larger);
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, ReallocWithNullAddressAllocatesMemory) {
    auto *block = static_cast<unsigned char *>(ReAllocMemory(nullptr, PAGESIZE + 1));
    ASSERT_NE(nullptr, block);
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());
    EXPECT_EQ(0, block[0]);
    FreeMemory(block);
}

TEST_F(MemoryTest, ClearHeapReleasesAllocationsAndTemporaryPointers) {
    ASSERT_NE(nullptr, GetTempMemory(1));
    ASSERT_NE(nullptr, GetMemory(1));
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());

    EXPECT_EQ(kOk, memory_clear_heap());
    EXPECT_EQ(0, UsedHeap());
    ClearTempMemory();
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, TemporaryMemoryRespectsLocalScope) {
    void *outer = GetTempMemory(1);
    ASSERT_NE(nullptr, outer);
    LocalIndex = 1;
    void *inner = GetTempMemory(1);
    ASSERT_NE(nullptr, inner);
    EXPECT_TRUE(TempMemoryIsChanged);
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());

    ClearTempMemory();
    EXPECT_FALSE(TempMemoryIsChanged);
    EXPECT_EQ(PAGESIZE, UsedHeap());

    LocalIndex = 0;
    ClearTempMemory();
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, ClearSpecificTemporaryMemoryOnlyFreesMatchingBuffer) {
    void *first = GetTempMemory(1);
    void *second = GetTempMemory(1);
    ASSERT_NE(nullptr, first);
    ASSERT_NE(nullptr, second);

    ClearSpecificTempMemory(first);
    EXPECT_EQ(PAGESIZE, UsedHeap());
    ClearSpecificTempMemory(nullptr);
    EXPECT_EQ(PAGESIZE, UsedHeap());

    ClearTempMemory();
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, TemporaryStringMemoryUsesStringSize) {
    auto *buffer = static_cast<char *>(GetTempStrMemory());
    ASSERT_NE(nullptr, buffer);
    EXPECT_EQ(0, buffer[0]);
    EXPECT_EQ(PAGESIZE, UsedHeap());
    ClearTempMemory();
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, ReportsExhaustedTemporaryBufferSlots) {
    for (int i = 0; i < MAXTEMPSTRINGS; ++i) {
        ASSERT_NE(nullptr, GetTempMemory(1));
    }
    EXPECT_EQ(MAXTEMPSTRINGS * PAGESIZE, UsedHeap());

    EXPECT_EQ(nullptr, GetTempMemory(1));
    EXPECT_STREQ("Out of temporary memory buffers", error_msg);
    ClearTempMemory();
    EXPECT_EQ(0, UsedHeap());
}

TEST_F(MemoryTest, ConvertsPeekAndPokeAddressesThroughIntegerParser) {
    EXPECT_EQ(123456, get_peek_addr("123456"));
    EXPECT_EQ(654321, get_poke_addr("654321"));
}

TEST_F(MemoryTest, EnforcesModuleLifecycle) {
    EXPECT_EQ(kInternalFault, memory_init(0));
    EXPECT_EQ(kOk, memory_term());
    EXPECT_EQ(kInternalFault, memory_term());
    EXPECT_EQ(kOk, memory_init(0));
}

TEST_F(MemoryTest, ZeroHeapSizeUsesDefault) {
    EXPECT_EQ(MEMORY_DEFAULT_HEAP_SIZE, memory_get_heap_size());
}

TEST_F(MemoryTest, UsesConfiguredHeapSize) {
    constexpr size_t heap_size = 4 * PAGESIZE;
    ASSERT_EQ(kOk, memory_term());
    ASSERT_EQ(kOk, memory_init(heap_size));

    EXPECT_EQ(heap_size, memory_get_heap_size());
    EXPECT_EQ(heap_size - PAGESIZE, FreeSpaceOnHeap());
    auto *allocated = static_cast<unsigned char *>(GetMemory(2 * PAGESIZE));
    ASSERT_NE(nullptr, allocated);
    EXPECT_EQ(0, reinterpret_cast<uintptr_t>(allocated) % 8);
    EXPECT_EQ(2 * PAGESIZE, UsedHeap());
}

TEST_F(MemoryTest, AcceptsMaximumHeapSize) {
    ASSERT_EQ(kOk, memory_term());
    ASSERT_EQ(kOk, memory_init(MEMORY_MAX_HEAP_SIZE));
    EXPECT_EQ(MEMORY_MAX_HEAP_SIZE, memory_get_heap_size());
}

TEST_F(MemoryTest, RejectsHeapSizesOutsideAllowedPageAlignedRange) {
    ASSERT_EQ(kOk, memory_term());

    EXPECT_EQ(kInvalidArgument, memory_init(PAGESIZE + 1));
    EXPECT_EQ(kInvalidArgument, memory_init(MEMORY_MAX_HEAP_SIZE + PAGESIZE));
    EXPECT_EQ(0, memory_get_heap_size());

    EXPECT_EQ(kOk, memory_init(0));
}

}  // namespace
