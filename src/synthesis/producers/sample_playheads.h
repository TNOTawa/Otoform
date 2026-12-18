// Otoform sample display. GPL-3.0-or-later
#pragma once
#include "synth_constants.h"
#include <array>
#include <algorithm>
#include <atomic>
#include <cmath>

namespace vital {
  // One producer (audio), one consumer (the OpenGL editor). Each owns a
  // buffer and exchanges it with the middle one, never waiting for the other.
  // Keep sub-block positions because the host can render several video frames
  // of sound in a single callback.
  class SamplePlayheads {
    public:
      static constexpr int kCapacity = kMaxPolyphony;
      using Positions = std::array<float, kCapacity>;

      void beginBlock(int samples, double rate, double time_ms) {
        auto& b = blocks_[write_];
        b.time_ms = time_ms;
        b.rate = rate;
        b.samples = samples;
        b.count = 0;
        b.revision = revision_.load(std::memory_order_relaxed);
        active_ = nullptr;
      }

      void beginSlice(int offset, int samples) {
        auto& b = blocks_[write_];
        if (b.count < kSlices) ++b.count;
        // For very large offline renders keep the final position as well.
        active_ = &b.slices[b.count - 1];
        active_->offset = offset;
        active_->length = samples;
        active_->count = 0;
      }

      void add(float from, float to, float start, bool discontinuity) {
        if (!active_ || active_->count >= kCapacity) return;
        if (!std::isfinite(from) || !std::isfinite(to)) return;
        auto& head = active_->heads[active_->count++];
        head.from = std::clamp(discontinuity ? to : from, 0.f, 1.f);
        head.to = std::clamp(to, 0.f, 1.f);
        head.start = start;
      }

      void finishBlock() {
        active_ = nullptr;
        write_ = middle_.exchange(write_ | kFresh, std::memory_order_acq_rel) & ~kFresh;
      }

      void invalidate() { revision_.fetch_add(1, std::memory_order_relaxed); }

      int positions(double now_ms, Positions& result) {
        if (middle_.load(std::memory_order_acquire) & kFresh)
          read_ = middle_.exchange(read_, std::memory_order_acq_rel) & ~kFresh;

        const auto& b = blocks_[read_];
        if (!b.count || b.rate <= 0 || b.revision != revision_.load(std::memory_order_relaxed)) return 0;
        const double elapsed = std::max(0., now_ms - b.time_ms) * b.rate * .001;
        if (elapsed > b.samples + b.rate * .1) return 0; // Host suspended audio.
        int index = b.count - 1;
        while (index > 0 && b.slices[index].offset > elapsed) --index;
        const auto& slice = b.slices[index];
        const float phase = float(std::min(1., (elapsed - slice.offset) / slice.length));
        int count = 0;
        for (int i = 0; i < slice.count; ++i) {
          const auto& head = slice.heads[i];
          if (phase < head.start || head.start >= 1.f) continue;
          const float t = (phase - head.start) / (1.f - head.start);
          result[count++] = head.from + (head.to - head.from) * t;
        }
        return count;
      }

    private:
      static constexpr int kFresh = 4;
      static constexpr int kSlices = 64;
      struct Head { float from, to, start; };
      struct Slice {
        std::array<Head, kCapacity> heads;
        int offset, length, count;
      };
      struct Block {
        std::array<Slice, kSlices> slices;
        double time_ms = 0, rate = 0;
        int samples = 0, count = 0;
        unsigned revision = 0;
      };
      std::array<Block, 3> blocks_;
      std::atomic<int> middle_{1};
      std::atomic<unsigned> revision_{0};
      int write_ = 0;
      int read_ = 2;
      Slice* active_ = nullptr;
  };
}
