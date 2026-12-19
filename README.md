# ThreadedRoulette

[![CI](https://github.com/profess/ThreadedRoulette/actions/workflows/ci.yml/badge.svg)](https://github.com/profess/ThreadedRoulette/actions/workflows/ci.yml)

A multiplayer roulette game in C++20 over raw POSIX UDP sockets. One server spins the
wheel on a fixed schedule, and any number of terminal clients join, bet on a color, and
watch an ASCII wheel animation while they wait for the result.

## Architecture

```mermaid
flowchart LR
    C1[Client 1] -- UDP --> D
    C2[Client 2] -- UDP --> D
    subgraph Server
        D[Dispatcher thread<br/>sole socket reader] -->|inbox| W1[Client thread 1]
        D -->|inbox| W2[Client thread 2]
        M[Wheel thread<br/>spins every ~5 s] -->|SpinBroadcast<br/>round + outcome| W1
        M --> W2
    end
    W1 -- result --> C1
    W2 -- result --> C2
```

* **Dispatcher thread.** It is the only thread that reads the socket. Each datagram is routed by
  sender address to that client's inbox (a `deque` + mutex + condition variable). A join
  message (`j`) from a new address creates the inbox and starts a dedicated client thread.
* **Client threads.** Each blocks on its own inbox, parses bets (`b <amount> <color>`), waits
  for the next spin, and replies `w <amount>` or `l <amount>` straight to its client. Replies
  go out on the shared socket, which is safe because `sendto` of one datagram is atomic.
* **Wheel thread.** It spins, then publishes the outcome as a new *round* on a
  condition variable. Waiting client threads wake on the round change, so every bet
  placed before a spin is settled by that spin, with no polling and no missed spins.
* **Client.** It reads commands from the terminal and runs the wheel animation on a second
  thread until the server's reply arrives (signalled with a `std::atomic<bool>`).

## Build and run

Requires CMake ≥ 3.20, a C++20 compiler, and POSIX sockets (Linux or macOS).

```sh
cmake -S . -B build
cmake --build build -j

./build/Server        # terminal 1
./build/Client        # terminal 2 (and 3, 4, ...)
```

In the client, type `B` to bet (then a color, `R`/`B`/`G`, and an amount) or `E` to exit.
The server listens on `127.0.0.1:8080`.

## Project layout

```
Server/   dispatcher, per-client threads, spin broadcast
Client/   terminal client + animation thread
Models/   bet, outcome, wheel (ASCII animation), messenger (UDP socket wrapper), colors
Utility/  protocol constants and string helpers
```

## Next steps

* Track the house balance on the server and validate bets against it
* Time out idle clients and treat lost UDP datagrams (retries, sequence numbers)
* Unit tests for the bet protocol and payout logic
