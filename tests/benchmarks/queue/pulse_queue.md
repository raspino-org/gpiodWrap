int counter = 1;
std::this_thread::sleep_for(std::chrono::seconds(3));

// queue.front()

if (has_data) {

    std::cout << counter << ": PULSE-THREAD READ FLAGS FROM QUEUE\n";
    getPinFlags(data.flags);
    has_data = false;
    counter++;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    continue;
}
std::cout << counter << ": PULSE-THREAD QUEUE NO DATA\n";
std::this_thread::sleep_for(std::chrono::milliseconds(500));
continue;



sudo ./pulse_queue
1: MAIN WRITE FLAGS
2: MAIN WRITE FLAGS
3: MAIN WRITE FLAGS
4: MAIN WRITE FLAGS
5: MAIN WRITE FLAGS
6: MAIN WRITE FLAGS
7: MAIN WRITE FLAGS
8: MAIN WRITE FLAGS
9: MAIN WRITE FLAGS
10: MAIN WRITE FLAGS
11: MAIN WRITE FLAGS
12: MAIN WRITE FLAGS
sizeof queue: 80
sizeof queue data: 16
1: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
2: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
3: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
4: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
5: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
6: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
7: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
8: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
9: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
10: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
11: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     RUN
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     DIRECT
   SpinMode:   OFF
   Latency:    BALANCED
   Priority:   NONE
   JitterOffset: 0
   IdleDuration: 10
12: PULSE-THREAD READ FLAGS FROM QUEUE
[PinFlags]:
   Worker:     PAUSE
   RunMode:    SEQUENCE
   TimeUnit:   MILLIS
   Invert:     INVERT
   SpinMode:   NOP
   Latency:    BALANCED
   Priority:   HIGH
   JitterOffset: 0
   IdleDuration: 1000
13: PULSE-THREAD QUEUE NO DATA
13: PULSE-THREAD QUEUE NO DATA
13: PULSE-THREAD QUEUE NO DATA
13: PULSE-THREAD QUEUE NO DATA
13: PULSE-THREAD QUEUE NO DATA
^Cattempt closeChip
success closeChip