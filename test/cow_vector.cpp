#include "../asteria/rocket/cow_vector.hpp"
#include <sstream>
#include <cstdlib>
using namespace ::asteria;

static void check(bool result)
  {
    if(!result)
      ::std::abort();
  }

struct Element
  {
    inline static int live = 0;
    int value;

    Element(int arg) : value(arg)
      {
        if(arg < 0)
          throw arg;
        ++live;
      }

    Element(const Element& other) : Element(other.value) { }
    Element(Element&& other) noexcept : value(other.value) { other.value = 0; ++live; }
    Element& operator=(Element&&) = default;
    ~Element() { --live; }
  };

int main()
  {
    cow_vector<int> reserved;
    reserved.reserve(256);
    reserved.append(96, 3);
    auto initial = reserved.capacity();
    reserved.erase(0, 80);
    check(reserved.capacity() == initial - 80);
    auto tail = reserved.capacity() - reserved.size();
    auto copy = reserved;
    copy.insert(copy.begin(), 4);
    check(copy.capacity() - copy.size() >= tail);
    auto previous = copy.data();
    copy.insert(0, 80, 5);
    check(copy.data() + 80 == previous);
    copy = reserved;
    copy.reserve(1);
    check(copy.capacity() >= reserved.capacity());
    copy = reserved;
    copy.insert(1, 8);
    check(copy.capacity() >= reserved.capacity());
    copy = reserved;
    copy.shrink_to_fit();
    check(copy.data() == reserved.data());
    copy.mut(0) = 4;
    copy.shrink_to_fit();
    check(copy.capacity() < reserved.capacity() && copy.size() == reserved.size());
    ::std::istringstream input_stream("7 8");
    using numbers = ::std::istream_iterator<int>;
    reserved.insert(0, numbers(input_stream), numbers());
    check(reserved.front() == 7 && reserved.at(1) == 8);
    check(reserved.capacity() - reserved.size() >= tail);

    cow_vector<int> vec = { 1, 2, 3, 4 };
    auto base = vec.data();
    vec.erase(0, 2);
    check(vec.data() == base + 2);
    auto pos = vec.insert(vec.begin(), vec.rbegin(), vec.rend());
    check(vec.data() == base && *pos == 4 && vec.at(1) == 3);
    vec.insert(0, 32, 7);
    auto shared = vec;
    auto reversed = vec;
    reversed.insert(reversed.begin(), reversed.rbegin(), reversed.rbegin() + 3);
    check(reversed.size() == 39 && reversed.front() == 4 && reversed.at(1) == 3);
    check(vec.size() == 36 && vec.front() == 7);
    vec.mut(0) = 5;
    check(shared.front() == 7 && vec.front() == 5);
    shared.insert(shared.begin() + 1, shared.rbegin() + 1, shared.rbegin() + 10);
    check(shared.size() == 45 && shared.at(1) == 3 && shared.at(3) == 4);

    {
      cow_vector<Element> items;
      items.insert(0, Element(42));
      int args[] = { 8, -1 };
      for(int attempt = 0;  attempt != 2;  ++attempt) {
        auto original = items.data();
        try {
          items.insert(0, args, args + 2);
          check(false);
        }
        catch(int) { }
        check(items.data() == original && items.front().value == 42 && Element::live == 1);
        items.reserve(100);
      }
      items.insert(items.begin(), Element(9));
      ::std::stringstream stream;
      for(int index = 0;  index != 500;  ++index)
        stream << index << ' ';
      using input = ::std::istream_iterator<int>;
      items.append(input(stream), input());
      check(items.size() == 502 && items.front().value == 9 && items.at(1).value == 42);
      for(int index = 0;  index != 500;  ++index)
        check(items.at(static_cast<size_t>(index) + 2).value == index);
    }
    check(Element::live == 0);
  }
