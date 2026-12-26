#include <iostream>
#include <vector>
#include <memory>

// Custom Allocator class
template <typename T>
class CustomAllocator : public std::allocator<T> {
  public:
      using std::allocator<T>::allocator;

      T* allocate(size_t n) {
        std::cout << "Allocating " << n << " elements.\n";
        return std::allocator<T>::allocate(n);
      }
      void deallocate(T* p, size_t n){
        std::cout << "Deallocating " << n << " elements.\n";
        std::allocator<T>::deallocate(p, n);
      }
};

// Comparison operator for allocators (necessary for containers that use allocators)
template <typename T>
bool operator==(const CustomAllocator<T>&, const CustomAllocator<T>&) {
  return true;
}

template <typename T>
bool operator!=(const CustomAllocator<T>&, const CustomAllocator<T>&) {
  return false;
}

int main() {
  // Create a vector of integers with a custom allocator
  std::vector<int, CustomAllocator<int>> vec1 = {1, 2, 3, 4, 5};

  // Print the elements of type vector
  for(const int& val : vec1) {
    std::cout << val << " ";
  }
  std::cout << '\n';

  std::vector<int, CustomAllocator<int>> vec2 = {2, 4, 8, 3, 1};

  // Print the elements of type vector
  for(const int& val : vec2) {
    std::cout << val << " ";
  }
  std::cout << '\n';

  std::cout << "vec1 data: " << static_cast<const void*>(vec1.data()) << '\n';
  std::cout << "vec2 data: " << static_cast<const void*>(vec2.data()) << '\n';
  std::cout << std::boolalpha << "Same storage address? " << (vec1.data() == vec2.data()) << '\n';

  std::vector<int, CustomAllocator<int>> vec3 = std::move(vec1);
  std::cout << "vec3 data: " << static_cast<const void*>(vec3.data()) << '\n';
  std::cout << "vec1 data after move: " << static_cast<const void*>(vec1.data()) << '\n';
  std::cout << std::boolalpha << "Same storage address after move? " << (vec3.data() == vec1.data()) << '\n'; 
  
  return 0;
}

/*
Notes:
This example uses a custom allocator that inherits from std::allocator. The custom allocator overrides the allocate and
deallocate methods to print messages when memory is allocated or deallocated.
By using this custom allocator with std::vector, you can see how allocation and deallocation are handled.

This code is compiled only with C++20 or later versions as checked in online gdb C++ compiler.

Output:
Allocating 5 elements.
1 2 3 4 5 
Deallocating 5 elements.
*/
