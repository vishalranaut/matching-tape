# matching-tape

Recover an order book after missing events.

Apply a contiguous sequence of synthetic order events. Maintain separate bid and ask price maps with FIFO queues, an active-order index, and a snapshot cursor. Reject sequence gaps before mutation. A restored snapshot can replay subsequent events deterministically.

## Run the checks

Use G++ with C++20 on Linux with address and undefined behavior sanitizers. From the repository root run the same checks as CI.

```sh
bash verify.sh
```

## Executable example

[Source](engine.hpp) · [Full test suite](checks.cpp) · [Design decision](docs/design.md)

Exercise price and time priority, a gap in the input sequence and recovery from a snapshot. The following example is the full contents of `checks.cpp`.

```cpp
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
  for (int i = 0; i < 200; i++) {
    Book fresh;
    fresh.submit(1, {1, 100, i + 1, true});
    fresh.submit(2, {2, 100, 101, false});
    assert(fresh.remaining(1) + fresh.remaining(2) == std::abs(i - 100));
  }
  return 0;
}
```

## Limits

An integer simulation for studying state recovery. A cancellation removes a resting order and a crossing order may match multiple price levels. Inputs are synthetic and the library has no network or execution adapter.

## Further work

Simulate multiple venues. See [contribution notes](CONTRIBUTING.md) and [license](LICENSE).
