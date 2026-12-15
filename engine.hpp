#pragma once
#include <algorithm>
#include <limits>
#include <list>
#include <map>
#include <stdexcept>
#include <utility>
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
  using Queue = std::list<int>;
  using Side = std::map<int, Queue>;
  struct Entry {
    Order order;
    Queue::iterator pos;
  };
  Side bids, asks;
  std::map<int, Entry> live;
  unsigned long long next = 1;
  void verify(unsigned long long seq) const {
    if (seq != next || seq == std::numeric_limits<unsigned long long>::max())
      throw std::invalid_argument("sequence gap");
  }
  void reindexSide(Side &s) {
    for (auto &kv : s) {
      for (auto it = kv.second.begin(); it != kv.second.end(); ++it)
        live.at(*it).pos = it;
    }
  }

public:
  Book() = default;
  Book(const Book &other)
      : bids(other.bids), asks(other.asks), live(other.live), next(other.next) {
    reindexSide(bids);
    reindexSide(asks);
  }
  Book &operator=(const Book &other) {
    if (this != &other) {
      Book tmp(other);
      *this = std::move(tmp);
    }
    return *this;
  }
  Book(Book &&) noexcept = default;
  Book &operator=(Book &&) noexcept = default;

  Book snapshot() const { return *this; }
  int remaining(int id) const {
    auto it = live.find(id);
    return it != live.end() ? it->second.order.qty : 0;
  }
  void cancel(unsigned long long seq, int id) {
    verify(seq);
    auto liveIt = live.find(id);
    if (liveIt == live.end())
      throw std::invalid_argument("order");
    const auto &o = liveIt->second.order;
    auto &s = o.bid ? bids : asks;
    auto levelIt = s.find(o.price);
    levelIt->second.erase(liveIt->second.pos);
    if (levelIt->second.empty())
      s.erase(levelIt);
    live.erase(liveIt);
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
      auto makerIt = live.find(q.front());
      auto &maker = makerIt->second.order;
      int n = std::min(o.qty, maker.qty);
      out.push_back({maker.id, o.id, maker.price, n});
      o.qty -= n;
      maker.qty -= n;
      if (!maker.qty) {
        live.erase(makerIt);
        q.pop_front();
        if (q.empty())
          other.erase(it);
      }
    }
    if (o.qty) {
      auto &q = (o.bid ? bids : asks)[o.price];
      q.push_back(o.id);
      live.emplace(o.id, Entry{o, std::prev(q.end())});
    }
    ++next;
    return out;
  }
};
} // namespace tape
