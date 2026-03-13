# CPAN226 Lab 4 -- Multithreading and network concurrency

**Author:** Gustavo Guidini Salerno
**Date:** March 13, 2026

## What this is

A side-by-side comparison of two TCP servers: one handles clients sequentially (one at a time), the other spawns a thread per connection using pthreads. The client fires 5 parallel requests, each of which triggers a 5-second simulated workload on the server.

## Test results

![Sequential vs Threaded server test](Screenshot%202026-03-13%20144514.png)

Left side: sequential server. Right side: threaded server.

| Server type | Total time | Requests |
|---|---|---|
| Sequential (`timedDelayNothreads`) | 25.00s | 5 |
| Threaded (`timedDelayThreads`) | 5.00s | 5 |

**Time reduction:** (25 - 5) / 25 x 100 = **80%**

## What changed in the code

The sequential server calls `handle_client()` directly inside the accept loop. That means client 2 waits until client 1 finishes, client 3 waits for client 2, and so on. Five clients, five seconds each, 25 seconds total.

The threaded server replaces that direct call with four lines:

```c
client_data_t* data = (client_data_t*)malloc(sizeof(client_data_t));
data->client_socket = client_socket;
data->client_id = client_count;

pthread_t thread;
pthread_create(&thread, NULL, handle_client_thread, data);
pthread_detach(thread);
```

Each new connection gets its own thread via `pthread_create`. The thread runs `handle_client_thread`, which does the same 5-second sleep and response as before, just on a separate thread. `pthread_detach` tells the OS to clean up thread resources automatically when it finishes, so we don't need to call `pthread_join`.

The client data struct is heap-allocated with `malloc` because each thread needs its own copy. If we used a stack variable, the next loop iteration would overwrite it before the thread had a chance to read it (race condition).

## Why the time dropped

The 5-second sleep didn't change. What changed is that instead of running those sleeps back-to-back, all five run at the same time. The OS scheduler interleaves the threads, and since `sleep()` just blocks (no CPU work), they all finish after roughly 5 seconds total instead of 25.

This is specifically effective for I/O-bound work. The server isn't doing computation during those 5 seconds. It's waiting. Threads let you wait on multiple things simultaneously.

## Scaling scenarios

**10 requests:**
- Sequential: 10 x 5 = 50 seconds
- Threaded: still about 5 seconds (all 10 sleep in parallel)

**150 requests:**
- Sequential: 150 x 5 = 750 seconds (12.5 minutes)
- Threaded: still about 5 seconds, assuming the OS can handle 150 threads. On most systems, this is fine. Thread creation has overhead (memory for each thread's stack, typically ~1MB default), but 150 threads is well within normal limits.

**1,000 requests:**
- Sequential: 1000 x 5 = 5000 seconds (about 83 minutes)
- Threaded: still around 5 seconds in theory, but this is where you start hitting limits. 1,000 threads means ~1GB of stack memory. Thread creation and context switching costs add up. The OS scheduler gets busier. At some point, the overhead of managing that many threads eats into performance.

For that kind of scale, you'd typically move to a thread pool (fixed number of worker threads pulling from a queue) or an event-driven model (like `epoll` on Linux or `IOCP` on Windows) that can handle thousands of connections without a thread per connection.

## Conclusion

Threading works well here because the bottleneck is I/O (sleep/waiting), not CPU. The server spends all its time blocked, so letting multiple clients block in parallel is almost free. The 80% reduction comes from overlapping wait times that were previously serialized.

The thread-per-connection model has limits at high scale, but for moderate concurrency (dozens to hundreds of clients), it's simple and effective.

## How to build

Requires MinGW/MSYS2 with GCC.

```bash
gcc timedDelayNothreads.c -o timedDelayNothreads.exe -lws2_32
gcc timedDelayThreads.c -o timedDelayThreads.exe -lpthread -lws2_32
gcc client.c -o client.exe -lpthread -lws2_32
```

Run the server in one terminal, then `./client.exe` in another.
