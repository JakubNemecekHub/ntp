#pragma once


namespace meta
{
    #define STRINGIFY(x) #x
    #define TO_STRING(x) STRINGIFY(x)
    #define VERSION_STRING(x, y, z) TO_STRING(x) "." TO_STRING(y) "." TO_STRING(z) 
    
    #define MAJOR 1
    #define MINOR 0
    #define PATCH 0

    inline constexpr const char* version = VERSION_STRING(MAJOR, MINOR, PATCH);

} // namespace meta
