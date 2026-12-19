//
// Created by Mark on 11/27/25.
//

#ifndef THREADUTIL_H
#define THREADUTIL_H

#include "../Models/messenger.h"
#include "../Models/bet.h"
#include <iostream>
#include <string>
#include "../Utility/utility.h"
#include <chrono>
#include "../Utility/constants.h"
#include <thread>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

// The main thread publishes each spin as a new "round"; client threads block on the
// condition variable until the round number changes, so no spin is ever missed and
// no thread busy-waits.
struct SpinBroadcast {
    std::mutex mutex;
    std::condition_variable cv;
    std::uint64_t round = 0;
    Outcome outcome;
};

inline SpinBroadcast spin_broadcast;
inline std::vector<std::thread> threads;

// Messages for one client. The dispatcher thread pushes, that client's thread pops.
struct ClientInbox {
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<std::string> messages;
};

// Clients are identified by their UDP address (IPv4 address, port).
using ClientKey = std::pair<std::uint32_t, std::uint16_t>;

// Owns the server socket: blocks on every incoming datagram and routes it to the
// sender's inbox, starting a new client thread when a client joins. Having a single
// reader means no thread can consume (and drop) a message meant for another.
void dispatcher_loop(Messenger& messenger);

void init_thread(Messenger client_messenger, int thread_num, std::shared_ptr<ClientInbox> inbox);

// Called by the main thread after every spin; wakes every waiting client thread.
void publish_outcome(const Outcome& outcome);

// Blocks until the next spin and returns its outcome.
Outcome get_next_outcome();






#endif //THREADUTIL_H
