# BlocksDS SDK examples: Multithreading

This folder contains examples of how to use threads with the native API of
libnds.

- `detached_threads`: Creates detached threads that don't require manual cleanup when they end.
- `many_threads`: How to create many threads with preemptive multithreading.
- `message_queue`: Usage of message queues from different threads.
- `mutex`: Usage of mutexes with threads.
- `mutex_timeout`: Usage of mutexes with timeouts.
- `stack_in_tcm`: Creates threads with their context and stack in ITCM/DTCM.
- `semaphore`: How to use semaphores with threads.
- `semaphore_timeout`: How to use semaphores with timeouts.
- `sync_to_vbl`: How to wait for interrupts with preemptive multithreading.
- `thread_priority`: Creates multiple threads with different priorities.
- `wait_for_signal`: How to wait for user-defined signals with preemptive threads.
