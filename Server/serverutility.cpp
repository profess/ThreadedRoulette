//
// Created by Mark on 11/27/25.
//

#include "serverutility.h"
#include <thread>

namespace {
std::map<ClientKey, std::shared_ptr<ClientInbox>> inboxes;
std::mutex inboxes_mutex;

ClientKey key_for(const sockaddr_in& addr) {
    return {addr.sin_addr.s_addr, addr.sin_port};
}

std::string wait_for_message(ClientInbox& inbox) {
    std::unique_lock<std::mutex> lock(inbox.mutex);
    inbox.cv.wait(lock, [&inbox] { return !inbox.messages.empty(); });
    std::string message = std::move(inbox.messages.front());
    inbox.messages.pop_front();
    return message;
}
}  // namespace

void dispatcher_loop(Messenger& messenger) {
    int threads_made = 0;
    while (true) {
        const std::string message = messenger.receive();
        if (message.empty()) {
            continue;
        }
        const sockaddr_in sender = messenger.get_client();
        const ClientKey key = key_for(sender);

        std::shared_ptr<ClientInbox> inbox;
        {
            std::lock_guard<std::mutex> lock(inboxes_mutex);
            auto it = inboxes.find(key);
            if (it != inboxes.end()) {
                inbox = it->second;
            } else if (is_join_message(message)) {
                inbox = std::make_shared<ClientInbox>();
                inboxes.emplace(key, inbox);
                // Each client thread gets its own Messenger copy addressed to its client;
                // they share the socket, and sendto() of one datagram is atomic.
                Messenger client_messenger = messenger;
                client_messenger.set_client(sender);
                std::cout << "New thread being made..." << std::endl;
                threads.emplace_back(&init_thread, client_messenger, threads_made++, inbox);
                continue;
            }
        }
        if (!inbox) {
            continue;  // message from a client that never joined
        }
        {
            std::lock_guard<std::mutex> lock(inbox->mutex);
            inbox->messages.push_back(message);
        }
        inbox->cv.notify_one();
    }
}

void init_thread(Messenger client_messenger, int thread_num, std::shared_ptr<ClientInbox> inbox) {
    std::cout << "Starting up thread " << thread_num << "..." << std::endl;
    clientinfo client = clientinfo();
    while (true) {
        const std::string received_message = wait_for_message(*inbox);
        if (is_exit_message(received_message)) {
            client_messenger.send_to_client("Ended");
            {
                std::lock_guard<std::mutex> lock(inboxes_mutex);
                inboxes.erase(key_for(client_messenger.get_client()));
            }
            std::cout << "Thread " << thread_num << " finished, client left." << std::endl;
            return;
        }
        if (!bet::is_bet_command(received_message)) {
            continue;
        }

        std::cout << "Received message: " << received_message << std::endl;
        bet curr_bet = bet::encode_bet_string(received_message);
        curr_bet.set_clientinfo(client);

        const bool client_won = curr_bet.is_winning_bet(get_next_outcome());
        std::cout << (client_won ? "Bet won..." : "Bet lost ):") << std::endl;
        const char code = client_won ? constants::WIN_CODE : constants::LOSS_CODE;
        const std::string response = std::string(1, code) + " " + std::to_string(curr_bet.get_amount());
        client_messenger.send_to_client(response.c_str());
    }
}

void publish_outcome(const Outcome& outcome) {
    {
        std::lock_guard<std::mutex> lock(spin_broadcast.mutex);
        spin_broadcast.outcome = outcome;
        ++spin_broadcast.round;
    }
    spin_broadcast.cv.notify_all();
}

Outcome get_next_outcome() {
    std::unique_lock<std::mutex> lock(spin_broadcast.mutex);
    const std::uint64_t seen = spin_broadcast.round;
    spin_broadcast.cv.wait(lock, [seen] { return spin_broadcast.round != seen; });
    return spin_broadcast.outcome;
}