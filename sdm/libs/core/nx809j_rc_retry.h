/* NX809J experimental display V6: bounded retry of stock RC preparation.
 * Internal to libsdmcore; no vendor extension ABI or panel data changes.
 */
#ifndef SDM_NX809J_RC_RETRY_H_
#define SDM_NX809J_RC_RETRY_H_

#include <chrono>
#include <cstdint>

namespace sdm {

class Nx809jRcRetry {
 public:
  using Clock = std::chrono::steady_clock;
  using Time = Clock::time_point;

  void Reset() {
    failures_ = 0;
    mask_signature_ = 0;
    retry_at_ = Time{};
  }

  bool ShouldTry(bool scaled, uint64_t mask_signature, Time now) {
    if (!scaled || mask_signature != mask_signature_) {
      Reset();
      mask_signature_ = mask_signature;
    }
    return !scaled || failures_ < kFailureThreshold || now >= retry_at_;
  }

  // Only call with failed=true when the stock plugin reported a prepare failure
  // AND post-prepare did not handle the mask or report it dirty/ready.
  // Returns true once when entering bounded fallback (not on every retry).
  bool Record(bool scaled, bool failed, Time now) {
    if (!scaled || !failed) {
      failures_ = 0;
      retry_at_ = Time{};
      return false;
    }
    bool entered = false;
    if (failures_ < kFailureThreshold) {
      ++failures_;
      entered = failures_ == kFailureThreshold;
    }
    if (failures_ == kFailureThreshold) {
      retry_at_ = now + std::chrono::seconds(2);
    }
    return entered;
  }

 private:
  static constexpr unsigned int kFailureThreshold = 3;
  unsigned int failures_ = 0;
  uint64_t mask_signature_ = 0;
  Time retry_at_{};
};

}  // namespace sdm
#endif  // SDM_NX809J_RC_RETRY_H_
