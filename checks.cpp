#include "engine.hpp"
#include <cassert>
int main() {
  using namespace tape;
  Book b;
  b.submit(1, {10, 3, 5, false});
  b.submit(2, {20, 3, 5, false});
  b.submit(3, {30, 4, 8, false});
  auto copy = b.snapshot();
  try {
    b.submit(5, {40, 4, 12, true});
    assert(false);
  } catch (const std::invalid_argument &) {
  }
  auto x = b.submit(4, {40, 4, 12, true});
  assert(x == copy.submit(4, {40, 4, 12, true}));
  assert(x.size() == 3 && x[0].maker == 10 && x[1].maker == 20 &&
         x[2].qty == 2);
  assert(b.remaining(30) == 6);
  b.cancel(5, 30);
  assert(b.remaining(30) == 0);
  try {
    b.cancel(6, 999);
    assert(false);
  } catch (const std::invalid_argument &) {
  }
  try {
    b.cancel(6, 30);
    assert(false);
  } catch (const std::invalid_argument &) {
  }
  b.submit(6, {50, 5, 4, false});
  b.submit(7, {51, 5, 4, false});
  b.submit(8, {52, 5, 4, false});
  auto snap = b.snapshot();
  b.cancel(9, 51);
  assert(b.remaining(51) == 0);
  auto t = b.submit(10, {53, 5, 8, true});
  assert(t.size() == 2 && t[0].maker == 50 && t[1].maker == 52);
  snap.cancel(9, 50);
  assert(snap.remaining(50) == 0 && snap.remaining(51) == 4);
  for (int i = 0; i < 200; i++) {
    Book fresh;
    fresh.submit(1, {1, 100, i + 1, true});
    fresh.submit(2, {2, 100, 101, false});
    assert(fresh.remaining(1) + fresh.remaining(2) == std::abs(i - 100));
  }

  // A rejected duplicate must leave both the sequence and FIFO intact.
  Book bids;
  bids.submit(1, {1, 100, 3, true});
  bids.submit(2, {2, 105, 2, true});
  bids.submit(3, {3, 105, 5, true});
  try {
    bids.submit(4, {2, 100, 9, false});
    assert(false);
  } catch (const std::invalid_argument &) {
  }
  Book assigned;
  assigned = bids;
  auto fills = assigned.submit(4, {4, 100, 8, false});
  assert((fills == std::vector<Trade>{{2, 4, 105, 2}, {3, 4, 105, 5},
                                       {1, 4, 100, 1}}));
  assigned.cancel(5, 1);
  assert(assigned.remaining(1) == 0 && bids.remaining(1) == 3);
  assert(bids.remaining(2) == 2 && bids.remaining(3) == 5);
  return 0;
}
