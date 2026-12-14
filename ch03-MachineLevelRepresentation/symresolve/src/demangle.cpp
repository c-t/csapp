#include <cstdlib>
#include <cxxabi.h>

extern "C"
{
    const char *demangle_symbol(const char *name)
    {
        static char *demangled = nullptr;

        free(demangled);
        demangled = nullptr;

        int status = 0;

        demangled = abi::__cxa_demangle(name, nullptr, nullptr, &status);

        if (status == 0 && demangled)
            return demangled;

        return name;
    }
}