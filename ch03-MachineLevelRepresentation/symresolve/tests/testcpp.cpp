#include <iostream>
#include <string>

namespace Math
{
class Calculator
{
public:
    int add(int a, int b)
    {
        return a + b;
    }

    double add(double a, double b)
    {
        return a + b;
    }

    int add(int a, int b, int c)
    {
        return a + b + c;
    }

    std::string name() const
    {
        return "Calculator";
    }
};
}

int square(int value)
{
    return value * value;
}

double square(double value)
{
    return value * value;
}

int main()
{
    Math::Calculator calc;

    std::cout << calc.add(10, 20) << std::endl;
    std::cout << calc.add(1.5, 2.5) << std::endl;
    std::cout << calc.add(1, 2, 3) << std::endl;

    std::cout << square(5) << std::endl;
    std::cout << square(2.5) << std::endl;

    std::cout << calc.name() << std::endl;

    return 0;
}