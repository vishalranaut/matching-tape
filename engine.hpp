#pragma once
#include <algorithm>
#include <deque>
#include <limits>
#include <map>
#include <stdexcept>
#include <vector>
namespace tape {
struct Order {
  int id, price, qty;
  bool bid;
};
struct Trade {
  int maker, taker, price, qty;
  bool operator==(const Trade &) const = default;
};
class Book {
  using Side = std::map<int, std::deque<int>>;
  Side bids, asks;
  std::map<int, Order> live;
  unsigned long long next = 1;
  void verify(unsigned long long seq) const {
    if (seq != next || seq == std::numeric_limits<unsigned long long>::max())
      throw std::invalid_argument("sequence gap");
  }

public:
  Book snapshot() const { return *this; }
  int remaining(int id) const {
    return live.contains(id) ? live.at(id).qty : 0;
  }
  void cancel(unsigned long long seq, int id) {
    verify(seq);
    auto o = live.at(id);
    auto &s = o.bid ? bids : asks;
    auto &q = s.at(o.price);
    std::erase(q, id);
    if (q.empty())
      s.erase(o.price);
    live.erase(id);
    ++next;
  }
  std::vector<Trade> submit(unsigned long long seq, Order o) {
    verify(seq);
    if (o.qty <= 0 || o.price <= 0 || live.contains(o.id))
      throw std::invalid_argument("order");
    std::vector<Trade> out;
    auto &other = o.bid ? asks : bids;
    while (o.qty && !other.empty()) {
      auto it = o.bid ? other.begin() : std::prev(other.end());
      if (o.bid ? it->first > o.price : it->first < o.price)
        break;
      auto &q = it->second;
      auto &maker = live.at(q.front());
      int n = std::min(o.qty, maker.qty);
      out.push_back({maker.id, o.id, maker.price, n});
      o.qty -= n;
      maker.qty -= n;
      if (!maker.qty) {
        live.erase(q.front());
        q.pop_front();
        if (q.empty())
          other.erase(it);
      }
    }
    if (o.qty) {
      (o.bid ? bids : asks)[o.price].push_back(o.id);
      live[o.id] = o;
    }
    ++next;
    return out;
  }
};
} // namespace tape
