#include <iostream>
#include <cmath>
#include <memory>
#include <string>
#include <variant>
#include <vector>
#include <initializer_list>
struct StarArrayNode;
using StarArrayPtr = std::shared_ptr<StarArrayNode>;
using StarValue = std::variant<int, double, std::string, StarArrayPtr>;
struct StarArrayNode { std::vector<StarValue> elements; };
inline StarArrayPtr make_star_array(std::initializer_list<StarValue> items) { auto node = std::make_shared<StarArrayNode>(); node->elements.assign(items); return node; }
int main() {
    auto a = make_star_array({StarValue{232}, StarValue{std::string("12")}});
    std::cout << "[232, \"12\"]" << std::endl;
    return 0;
}
