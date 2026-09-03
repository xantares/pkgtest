#include <iostream>
#include <CoACD/coacd.h>

int main() {
  coacd::Mesh input;
  input.vertices = {
    {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0},
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1},
  };
  input.indices = {
    {0, 1, 2}, {2, 3, 0},
    {1, 5, 6}, {6, 2, 1},
    {5, 4, 7}, {7, 6, 5},
    {4, 0, 3}, {3, 7, 4},
    {3, 2, 6}, {6, 7, 3},
    {4, 5, 1}, {1, 0, 4},
  };

  auto result = coacd::CoACD(input, 0.05, -1, "auto", 50, 2000,
                              20, 150, 3, false, true, false, 256,
                              false, 0.01, "ch", 0, false);
  std::cout << "coacd: " << result.size() << " convex parts" << std::endl;
  return 0;
}
