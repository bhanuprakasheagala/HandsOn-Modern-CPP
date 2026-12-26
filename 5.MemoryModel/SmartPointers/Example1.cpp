/*
ownership model in std::unique_ptr object
*/
#include <memory>
#include <iostream>

template <typename T>
void print_pointee(T* p) {
    if(p) {
        std::cout << *p << std::endl;
    }
}

template<typename T>
std::unique_ptr<T> make_one(const T& arg) {
    return std::make_unique<T>(arg);
}

int main() {
    auto p = make_one(3);   // p is (owns) a std::unique_ptr<int>
    print_pointee(p.get()); // caller and callee share the pointer during this call
}

/*
Notes:

make_one() constructs std::unique_ptr<T> and transfers ownership to the caller; then, that caller keeps ownership of that object 
and shares the underlying pointer with others (here, print_pointee()) but does not relinquish ownership of the pointee.
Using yet not owning is modeled by a raw pointer. This shows us in a highly simplified setting that there is a difference between owning 
and sharing a resource – p in main() owns the resource, yet it shares it with the non-owner, p, in print_pointee().
*/