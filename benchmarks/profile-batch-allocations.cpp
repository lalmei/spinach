// macOS DYLD interposer for an untimed count of scalar C++ allocations.
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <new>

namespace {
std::atomic<unsigned long long> calls{0};
std::atomic<unsigned long long> bytes{0};

void *count_allocation(std::size_t size) {
  calls.fetch_add(1, std::memory_order_relaxed);
  bytes.fetch_add(size, std::memory_order_relaxed);
  return ::operator new(size);
}

// dyld forwards calls from inside this interposer to the original function.
using Allocator = void *(*)(std::size_t);
struct Interposition {
  Allocator replacement;
  Allocator original;
};
__attribute__((used, section("__DATA,__interpose"))) const Interposition hook{
    count_allocation, static_cast<Allocator>(&::operator new)};

__attribute__((destructor)) void report() {
  std::fprintf(stderr, "scalar new: %llu calls, %llu bytes\n", calls.load(),
               bytes.load());
}
} // namespace
