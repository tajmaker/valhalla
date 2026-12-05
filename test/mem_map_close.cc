#include "midgard/sequence.h"

#include <gtest/gtest.h>

namespace {
bool fail_close = false;
size_t unmap_count = 0;
} // namespace

extern "C" int __real_close(int);
extern "C" int __real_munmap(void*, size_t);

extern "C" int __wrap_close(int fd) {
  const int result = __real_close(fd);
  if (fail_close && result == 0) {
    fail_close = false;
    errno = EIO;
    return -1;
  }
  return result;
}

extern "C" int __wrap_munmap(void* address, size_t length) {
  const int result = __real_munmap(address, length);
  if (result == 0) {
    ++unmap_count;
  }
  errno = EINVAL;
  return result;
}

TEST(MemMap, CloseFailure) {
  const std::string path = "mem-map-close.bin";
  {
    std::ofstream file(path, std::ios::binary);
    file.write("test", 4);
  }
  const auto before = unmap_count;
  fail_close = true;
  try {
    valhalla::midgard::mem_map<char> mapping(path, 4);
    ADD_FAILURE() << "Expected close failure";
  } catch (const std::runtime_error& e) { EXPECT_EQ(e.what(), path + "(close): " + strerror(EIO)); }
  EXPECT_FALSE(fail_close);
  EXPECT_EQ(unmap_count, before + 1);
  {
    valhalla::midgard::mem_map<char> mapping(path, 4);
    EXPECT_EQ(mapping.size(), 4);
    EXPECT_EQ(mapping.get()[0], 't');
  }
  EXPECT_EQ(unmap_count, before + 2);
  std::filesystem::remove(path);
}

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
