// Standalone Metal feasibility probe for the seeded mixed-batch fixture.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using Clock = std::chrono::steady_clock;

static uint32_t pack(const std::string &s) {
  // The input marker '@' distinguishes indices from slashes. Zero padding
  // makes this injective for the nonempty, NUL-free tags supported here.
  if (s.empty() || s.size() > 4 || s.find('\0') != std::string::npos)
    throw std::runtime_error("expected a fixture tag of one to four bytes");
  uint32_t key = 0;
  std::memcpy(&key, s.data(), s.size());
  return key;
}

static double milliseconds(Clock::time_point from) {
  return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

static double median(std::vector<double> samples) {
  std::sort(samples.begin(), samples.end());
  return samples.at(samples.size() / 2);
}

static void run(const char *path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open batch");
  std::set<std::vector<std::string>> words;
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream row(line);
    int coefficient, power;
    std::string mode, label;
    if (!(row >> coefficient >> power >> mode) || mode != "paired")
      throw std::runtime_error("expected paired input");
    std::vector<std::string> word;
    while (row >> label) word.push_back(label);
    words.insert(std::move(word));
  }
  // Include cancelled words: the reducer validates labels before that check.
  std::vector<std::string> labels, dictionary;
  std::vector<uint32_t> expected;
  for (const auto &word : words) {
    for (const auto &label : word) {
      if (label == "5") continue;
      labels.push_back(label);
      auto it = std::find(dictionary.begin(), dictionary.end(), label);
      expected.push_back(static_cast<uint32_t>(it - dictionary.begin()));
      if (it == dictionary.end()) dictionary.push_back(label);
    }
  }
  if (labels.empty()) throw std::runtime_error("empty fixture");
  // A warmed CPU table using the reducer's short-label operation. String
  // views strip the fixture's index marker once, as the real input parser does.
  struct Tag { std::string_view label; unsigned kind; };
  auto tag = [](const std::string &s) {
    unsigned kind = s.front() == '@';
    return Tag{std::string_view(s).substr(kind), kind};
  };
  std::vector<Tag> cpu_tags;
  for (const auto &label : labels) cpu_tags.push_back(tag(label));
  struct Entry { unsigned key, id; };
  std::array<std::array<Entry, 64>, 2> slots{};
  auto locate = [&](Tag t) {
    if (t.label.size() != 1 && t.label.size() != 2)
      throw std::runtime_error("expected short CPU fixture label");
    unsigned a = static_cast<unsigned char>(t.label[0]);
    unsigned b = t.label.size() == 2 ? static_cast<unsigned char>(t.label[1]) : 0;
    return std::pair<Entry &,unsigned>{
      slots[t.kind][(a+17*b) % slots[0].size()],
      static_cast<unsigned>((t.label.size() << 16) | (b << 8) | a)};
  };
  for (unsigned id = 0; id < dictionary.size(); ++id) {
    auto [entry,key] = locate(tag(dictionary[id]));
    if (entry.key) throw std::runtime_error("fixture table collision");
    entry = {key,id};
  }
  std::vector<uint32_t> keys;
  for (const auto &s : dictionary) keys.push_back(pack(s));
  id<MTLDevice> device = MTLCreateSystemDefaultDevice();
  if (!device) throw std::runtime_error("no Metal compute device");
  id<MTLCommandQueue> queue = [device newCommandQueue];
  NSError *error = nil;
  NSString *source = @R"MSL(
    #include <metal_stdlib>
    using namespace metal;
    kernel void lookup(device const uint *labels [[buffer(0)]],
                       constant uint *dict [[buffer(1)]],
                       device uint *ids [[buffer(2)]],
                       constant uint &n [[buffer(3)]],
                       uint i [[thread_position_in_grid]]) {
      uint id = 0;
      while (id < n && labels[i] != dict[id]) ++id;
      ids[i] = id;
    }
  )MSL";
  id<MTLLibrary> lib = [device newLibraryWithSource:source options:nil error:&error];
  if (!lib) throw std::runtime_error(error.localizedDescription.UTF8String);
  id<MTLComputePipelineState> pipeline = [device
      newComputePipelineStateWithFunction:[lib newFunctionWithName:@"lookup"] error:&error];
  if (!pipeline) throw std::runtime_error(error.localizedDescription.UTF8String);
  NSUInteger bytes = labels.size() * sizeof(uint32_t);
  id<MTLBuffer> input = [device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
  id<MTLBuffer> output = [device newBufferWithLength:bytes options:MTLResourceStorageModeShared];
  if (!queue || !input || !output) throw std::runtime_error("Metal allocation failed");
  auto *tags = static_cast<uint32_t *>(input.contents);
  auto *gpu_ids = static_cast<uint32_t *>(output.contents);
  const uint32_t n = static_cast<uint32_t>(keys.size());
  std::vector<uint32_t> cpu_ids(labels.size());
  std::vector<double> packing, cpu, short_cpu, gpu, roundtrip, total;
  for (int rep = 0; rep < 36; ++rep) {
    @autoreleasepool {
      auto t = Clock::now();
      for (size_t i = 0; i < cpu_tags.size(); ++i) {
        auto [entry,key] = locate(cpu_tags[i]);
        if (entry.key != key) throw std::runtime_error("missing CPU tag");
        cpu_ids[i] = entry.id;
      }
      double short_ms = milliseconds(t);
      if (cpu_ids != expected) throw std::runtime_error("CPU short-tag ID mismatch");
      t = Clock::now();
      std::transform(labels.begin(), labels.end(), tags, pack);
      double pack_ms = milliseconds(t);
      t = Clock::now();
      for (size_t i = 0; i < labels.size(); ++i)
        cpu_ids[i] = std::find(keys.begin(), keys.end(), tags[i]) - keys.begin();
      double cpu_ms = milliseconds(t);
      t = Clock::now();
      id<MTLCommandBuffer> command = [queue commandBuffer];
      id<MTLComputeCommandEncoder> encoder = [command computeCommandEncoder];
      [encoder setComputePipelineState:pipeline];
      [encoder setBuffer:input offset:0 atIndex:0];
      [encoder setBytes:keys.data() length:keys.size() * sizeof(uint32_t) atIndex:1];
      [encoder setBuffer:output offset:0 atIndex:2];
      [encoder setBytes:&n length:sizeof(n) atIndex:3];
      [encoder dispatchThreads:MTLSizeMake(labels.size(), 1, 1)
          threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
      [encoder endEncoding];
      [command commit];
      [command waitUntilCompleted];
      double rt_ms = milliseconds(t);
      if (command.status != MTLCommandBufferStatusCompleted)
        throw std::runtime_error(command.error.localizedDescription.UTF8String);
      if (cpu_ids != expected || !std::equal(expected.begin(), expected.end(), gpu_ids))
        throw std::runtime_error("generator ID mismatch");
      if (rep >= 5) {
        short_cpu.push_back(short_ms); packing.push_back(pack_ms); cpu.push_back(cpu_ms); roundtrip.push_back(rt_ms);
        total.push_back(rt_ms + pack_ms);
        gpu.push_back((command.GPUEndTime - command.GPUStartTime) * 1000.);
      }
    }
  }
  std::cout << device.name.UTF8String << ", unified memory " << device.hasUnifiedMemory
            << ", words " << words.size() << ", lookups " << labels.size()
            << ", tags " << n << "\nmedian ms: host packing " << median(packing)
            << ", CPU short-label lookup " << median(short_cpu) << ", CPU packed lookup " << median(cpu) << ", GPU command execution "
            << median(gpu) << ", Metal submit+wait " << median(roundtrip)
            << ", packing+submit+wait " << median(total) << '\n';
}

int main(int argc, char **argv) {
  @autoreleasepool {
    try {
      if (argc != 2) throw std::runtime_error("usage: metal-label-lookup batch");
      run(argv[1]);
    } catch (const std::exception &e) {
      std::cerr << e.what() << '\n';
      return 1;
    }
  }
}
