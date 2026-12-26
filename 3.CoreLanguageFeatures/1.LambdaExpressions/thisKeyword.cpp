#include <iostream>

class MyClass {
public:
    int value = 5;
    void print() {
    auto lambda = [this]() { std::cout << value << std::endl; };
    lambda(); // Prints 5
    }
};

int main() {
    MyClass obj;
    // obj.value = 8;
    obj.print();
    return 0;
}

