#include "snowstorm/core/Tick.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char* argv[])
{
    if (argc > 1)
    {
        if (argc == 2 && std::string_view(argv[1]) == "--help")
        {
            std::cout << "Usage: snowstorm_server [--help]\n"
                         "Build foundation only; hosting is not implemented.\n";
            return 0;
        }
        std::cerr << "Unknown arguments. Use --help.\n";
        return 1;
    }
    std::cout << "Snowstorm server foundation: " << snowstorm::ticksPerSecond
              << " TPS configured. Hosting is not implemented yet.\n";
}
