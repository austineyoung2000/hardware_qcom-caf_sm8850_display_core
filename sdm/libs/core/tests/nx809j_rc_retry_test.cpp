#include "../nx809j_rc_retry.h"

#include <cassert>
#include <chrono>
#include <iostream>

int main() {
  using Retry = sdm::Nx809jRcRetry;
  using namespace std::chrono;
  Retry retry;
  auto t = Retry::Time{} + seconds(10);
  // Three real stock failures before bounded fallback; no skipped first attempt.
  for (int i = 0; i < 3; ++i) {
    assert(retry.ShouldTry(true, 1, t));
    assert(retry.Record(true, true, t) == (i == 2));
    t += milliseconds(7);
  }
  // Hundreds of frames do not invoke failed proprietary preparation.
  for (int i = 0; i < 200; ++i) {
    assert(!retry.ShouldTry(true, 1, t + milliseconds(i * 7)));
  }
  t += seconds(2);
  assert(retry.ShouldTry(true, 1, t));
  assert(!retry.Record(true, true, t));
  assert(!retry.ShouldTry(true, 1, t + milliseconds(7)));
  // Updated mask set gets another chance immediately.
  assert(retry.ShouldTry(true, 2, t));
  assert(!retry.Record(true, false, t));
  assert(retry.ShouldTry(true, 2, t));
  // Dirty/handled/successful plugin results are represented by failed=false.
  for (int i = 0; i < 20; ++i) {
    assert(!retry.Record(true, false, t));
    assert(retry.ShouldTry(true, 2, t));
  }
  // Leaving High, including Max/unknown/external, resets the bounded fallback.
  for (int i = 0; i < 3; ++i) retry.Record(true, true, t);
  assert(!retry.ShouldTry(true, 2, t));
  assert(retry.ShouldTry(false, 0, t));
  assert(retry.ShouldTry(true, 2, t));
  // Explicit framebuffer transition resets even at precisely the same time.
  for (int i = 0; i < 3; ++i) retry.Record(true, true, t);
  retry.Reset();
  assert(retry.ShouldTry(true, 2, t));
  // High can recover through the original stock path after a retry.
  for (int i = 0; i < 3; ++i) retry.Record(true, true, t);
  t += seconds(2);
  assert(retry.ShouldTry(true, 2, t));
  retry.Record(true, false, t);
  assert(retry.ShouldTry(true, 2, t));
  std::cout << "PASS: bounded fallback, geometry reset, changed mask set, recovery, non-High bypass\n";
}
