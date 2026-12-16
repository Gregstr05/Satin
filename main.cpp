#include <Entry.hpp>
#include <iostream>

#include "SatinApp.hpp"

int main()
{
    std::cout << "Hello, World!" << std::endl;

    return silk::RunApp<SatinApp>("Satin");
}
