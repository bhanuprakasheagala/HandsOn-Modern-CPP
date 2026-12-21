// Thread Safe Queue

#include <queue>
#include <condition_variable>
#include <mutex>
#include <iostream>
#include <thread>
#include <utility>
#include <string>
#include <variant>

/// @brief CustomData class template that holds a value of type T and provides a method to retrieve it. 
/// It also overloads the stream insertion operator for easy printing of the contained data.
/// @tparam T Input type for the data to be stored in the CustomData class.

template <typename T>
class CustomData {
    private:
        T data;
    public:
        CustomData(T val) : data(val) {}
        T getData() const { return data; }
        friend std::ostream& operator<<(std::ostream& os, const CustomData& obj) {
            os << obj.data;
            return os;
        }
}; 

// Define a variant type that can hold different types of CustomData. Why do we need std::variant? 
// std::variant allows us to create a type-safe union that can hold one of several types. 
// In this case, we want to create a queue that can hold different types of CustomData (int, std::string, double).
// Using std::variant allows us to store these different types in the same queue while ensuring type safety.
// I am trying to visualize a queue of different types of data, and std::variant allows us to do that without losing type information.

using QueueData = std::variant<
    CustomData<int>,
    CustomData<std::string>,
    CustomData<double>
>;

// Overload the stream insertion operator for QueueData to print the contained data.
// This function uses std::visit to apply a lambda function to the contained value of the variant, which then prints the value to the output stream.
std::ostream& operator<<(std::ostream& os, const QueueData& data) {
    std::visit([&os](const auto& value) { os << value; }, data);
    return os;
}

/// @brief ThreadSafeQueue class template that provides a thread-safe queue implementation using mutex and condition variable for synchronization.
/// @tparam T Input type for the data to be stored in the ThreadSafeQueue class.

template <typename T>
class ThreadSafeQueue{
    private:
        std::queue<T> que;
        std::condition_variable cv; // condition variable for synchronization
        std::mutex mtx;  // Mutex for exclusing access to the queue

    public:
        ThreadSafeQueue() = default; // Default constructor for ThreadSafeQueue
        ThreadSafeQueue(const ThreadSafeQueue&) = delete; // Delete copy constructor to prevent copying of the queue
        ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete; // Delete copy assignment operator to prevent copying of the queue
        ThreadSafeQueue& operator=(ThreadSafeQueue&&) = delete; // Delete move assignment operator to prevent moving of the queue

        /// @brief Move constructor for ThreadSafeQueue that transfers ownership of the queue from another ThreadSafeQueue instance. 
        /// We need to lock the mutex of the other instance to ensure that no other thread is accessing the queue while we are moving it.
        ThreadSafeQueue(ThreadSafeQueue&& other) {
            std::lock_guard<std::mutex> lock(other.mtx);
            que = std::move(other.que);
        }

        // Push an element into the queue
        void push(T const& element) {
            std::lock_guard<std::mutex> glock(mtx);
            que.push(element);
            cv.notify_one(); // Notify one waiting thread that data is available
        }

        // Pop and return the front element from the queue
        T pop() {
            std::unique_lock<std::mutex> ulock(mtx);
            cv.wait(ulock, [&] { return !que.empty(); }); // Wait until the queue is not empty
            T frontElement = que.front();
            que.pop();
            return frontElement;
        }

        // Print the elements of the queue
        void printQueue() {
            std::lock_guard<std::mutex> glock(mtx);
            std::queue<T> tempQueue = que; // Create a copy of the queue to print its elements
            std::cout << "Queue elements: ";
            while (!tempQueue.empty()) {
                std::cout << tempQueue.front() << " ";
                tempQueue.pop();
            }
            std::cout << std::endl;
        }
};

// Create a queue that can hold the supported CustomData types.
ThreadSafeQueue<QueueData> createThreadSafeQueue() {
    ThreadSafeQueue<QueueData> tsq;

    tsq.push(QueueData{CustomData<int>(10)});
    tsq.push(QueueData{CustomData<std::string>("Hello")});
    tsq.push(QueueData{CustomData<double>(3.14)});

    return tsq;
}

int main() {
    auto tsq = createThreadSafeQueue();
    tsq.printQueue();

    auto poppedElement = tsq.pop();
    std::cout << "Popped element: " << poppedElement << std::endl;
    tsq.printQueue();

    return 0;
}