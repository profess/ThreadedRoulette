//
// Created by Mark on 11/9/25.
//
#include <iostream>
#include <vector>
#include <thread>
#include <string>

#include <chrono>

#include "../Models/messenger.h"
#include "../Models/outcome.h"
#include "../Utility/utility.h"
#include "serverutility.h"
#include "../Models/wheel.h"
#include "../Utility/constants.h"

int main() {
    init_random_seed();
    int server_balance = constants::get_server_starting_balance();

    std::cout << "Starting server..." << std::endl;
    Messenger messenger(SERVER);

    // The dispatcher thread receives every message; this thread only runs the wheel.
    std::thread dispatcher(dispatcher_loop, std::ref(messenger));

    //main game loop
    while (true) {
        std:: cout << "Spinning wheel..." << std::endl;

        //server-side animation
        Wheel wheel;
        wheel.spin();

        //generating outcome
        Outcome outcome = Outcome::generate_random_outcome();
        publish_outcome(outcome);
        std::cout << "Spun wheel, " << outcome.to_string() << std::endl;

        std::cout << "Current house balance: " << server_balance << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    dispatcher.join();
    return 0;
}




