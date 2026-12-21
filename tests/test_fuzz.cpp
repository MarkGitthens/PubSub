// Randomized tests for BrokerDB.
//
// Invariant checked: subscriber s lists msg m  <=>  pub_sub entry m lists s,
// and every pub_sub entry's msg_id matches its key.
//
// Usage:
//   test_fuzz              single-threaded, checks the invariant after every op
//   test_fuzz concurrent   8 threads of random ops, checks the invariant after
//                          (most useful in a -DPUBSUB_SANITIZER=thread build)

#include "Coordinator/brokerDB.hpp"

#include <cstdio>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using namespace DriftPubSub;

namespace {

constexpr msg_type kMsgRange = 8;

bool invariant_holds(const BrokerDB &db, id_type max_id) {
  for (id_type s = 0; s <= max_id; ++s) {
    const auto sub = db.subscriber_get(s);
    for (msg_type m = 0; m < kMsgRange; ++m) {
      const auto ps = db.pub_sub_get(m);
      const bool sub_side = sub && sub->subscribed_msgs.contains(m);
      const bool routing_side = ps && ps->registered_subscribers.contains(s);
      if (sub_side != routing_side) {
        std::printf("  violation: sub=%u msg=%u (sub side %d, routing side %d)\n",
                    s, m, sub_side, routing_side);
        return false;
      }
      if (ps && ps->msg_id != m) {
        std::printf("  violation: pub_sub key %u has msg_id %u\n", m, ps->msg_id);
        return false;
      }
    }
  }
  return true;
}

// Performs one random operation. max_id tracks the largest id handed out so
// random ids cover both existing and unknown entries.
void random_op(BrokerDB &db, std::mt19937 &rng, id_type &max_id) {
  auto id = [&] { return static_cast<id_type>(rng() % (max_id + 3)); };
  auto msg = [&] { return static_cast<msg_type>(rng() % kMsgRange); };

  switch (rng() % 11) {
  case 0: {
    auto s = db.subscriber_register("s", {msg(), msg()});
    max_id = std::max(max_id, s.u_id);
    break;
  }
  case 1: db.subscriber_unregister(id()); break;
  case 2: db.subscriber_subscribe_msg(id(), msg()); break;
  case 3: db.subscriber_unsubscribe_msg(id(), msg()); break;
  case 4: (void)db.pub_sub_create(msg()); break;
  case 5: db.pub_sub_delete(msg()); break;
  case 6: (void)db.pub_sub_add_subscriber(msg(), id()); break;
  case 7: db.pub_sub_remove_subscriber(msg(), id()); break;
  case 8: {
    auto p = db.publisher_register("p", {msg()});
    max_id = std::max(max_id, p.u_id);
    break;
  }
  case 9: db.publisher_add_msg(id(), msg()); break;
  case 10: db.publisher_unregister(id()); break;
  }
}

int run_single_threaded() {
  constexpr int kSeeds = 200;
  constexpr int kOpsPerSeed = 300;

  for (int seed = 0; seed < kSeeds; ++seed) {
    BrokerDB db;
    std::mt19937 rng(seed);
    id_type max_id = 0;
    for (int op = 0; op < kOpsPerSeed; ++op) {
      random_op(db, rng, max_id);
      if (!invariant_holds(db, max_id + 2)) {
        std::printf("FAIL  invariant broken at seed %d, op %d\n", seed, op);
        return 1;
      }
    }
  }
  std::printf("PASS  invariant fuzz (%d seeds x %d ops)\n", kSeeds, kOpsPerSeed);
  return 0;
}

int run_concurrent() {
  constexpr int kThreads = 8;
  constexpr int kOpsPerThread = 20000;

  BrokerDB db;
  std::vector<std::thread> threads;
  std::vector<id_type> max_ids(kThreads, 50);

  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&db, &max_ids, t] {
      std::mt19937 rng(t);
      for (int op = 0; op < kOpsPerThread; ++op)
        random_op(db, rng, max_ids[t]);
    });
  }
  for (auto &th : threads)
    th.join();

  id_type max_id = 0;
  for (auto m : max_ids)
    max_id = std::max(max_id, m);

  if (!invariant_holds(db, max_id + 2)) {
    std::printf("FAIL  invariant broken after concurrent stress\n");
    return 1;
  }
  std::printf("PASS  concurrent stress (%d threads x %d ops)\n", kThreads,
              kOpsPerThread);
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  if (argc > 1 && std::strcmp(argv[1], "concurrent") == 0)
    return run_concurrent();
  return run_single_threaded();
}
