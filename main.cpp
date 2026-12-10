#include "common.hpp"

#include <print>
 
int main(int argc, char **argv)
{
    std::println("Number of arguments: {}", argc);

    for (u32 i = 0; i < argc; i++)
    {
        std::println("{}. {}", i + 1, argv[i]);
    }
    
    return 0;
}
