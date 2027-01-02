#include <atomic>
#include <iostream>

int main() {

    std::atomic<int> counter{15};

    int expected = 10;

    bool success = counter.compare_exchange_strong(expected, 20);

    std::cout << "Success: " << success << '\n';
    std::cout << "Counter: " << counter.load() << '\n';
    std::cout << "Expected: " << expected << '\n';
}

/*
Expected output:
Success: 0
Counter: 15
Expected: 15


0 means false: the CAS operation failed.
4. Your next challenge
Change just this line:
int expected = 10;


to:
int expected = 15;


Before running the program, predict:
1. Will CAS succeed?
2. What will counter contain?
3. What will expected contain?
*/

//now lets do the actual implementation 

#include <thread>

std::atomic<int> counter{0};

void increment() {

    for (int i = 0; i < 100000; i++) {

        int expected = counter.load();

        while (!counter.compare_exchange_weak(
            expected, expected + 1)) {
        }
    }
}

int main() {

    std::thread t1(increment);
    std::thread t2(increment);

    t1.join();
    t2.join();

    std::cout << "Final counter: "
              << counter.load() << '\n';
}

//expected output: Final counter: 200000