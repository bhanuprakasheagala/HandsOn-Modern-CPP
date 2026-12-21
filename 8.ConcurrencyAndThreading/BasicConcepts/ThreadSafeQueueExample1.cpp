// Basic Example of a Thread Safe Queue

#include <iostream>
#include <queue>
#include <condition_variable>
#include <mutex>
#include <thread>

template <typename T>
class ThreadSafeQueue {
    private:
        std::queue<T> que; // Standard queue to hold the data
        std::condition_variable cv; // Condition variable for synchronization
        std::mutex mtx; // Mutex for exclusive access to the queue

    public:
        void push(T const& element) {
            std::lock_guard<std::mutex> lock(mtx); // Lock the mutex for exclusive access
            que.push(element); // Push the element into the queue
            cv.notify_one(); // Notify one waiting thread that data is available
        }

        T pop() {
            std::unique_lock<std::mutex> lock(mtx); // Lock the mutex for exclusive access
            cv.wait(lock, [&] { return !que.empty(); }); // Wait until the queue is not empty
            // The lock remains held until after both front() and pop() complete.
            T frontElement = que.front(); // Get the front element
            que.pop(); // Remove the front element from the queue
            return frontElement; // Return the front element
        }

        void printQueue() {
            std::lock_guard<std::mutex> lock(mtx); // Lock the mutex for exclusive access
            std::queue<T> copy = que; // Make a copy of the queue to print its contents
            std::cout << "Queue contents: ";
            while (!copy.empty()) {
                std::cout << copy.front() << " "; // Print the front element
                copy.pop(); // Remove the front element from the copy
            }
            std::cout << std::endl; // New line after printing all elements
        }
};

int main() {
    ThreadSafeQueue<int> tsq; // Create a thread-safe queue for integers

    int first = 0;
    int second = 0;
    std::thread consumer1([&] { first = tsq.pop(); });
    std::thread consumer2([&] { second = tsq.pop(); });

    // Both consumers may wait here; each push makes one item available.
    tsq.push(1);
    tsq.push(2);

    tsq.printQueue(); // Print the contents of the queue

    consumer1.join();
    consumer2.join();
    std::cout << "Popped elements: " << first << " and " << second << std::endl;

    tsq.printQueue(); // Print the contents of the queue

    tsq.push(3);
    tsq.printQueue(); // Print the contents of the queue

    return 0;
}