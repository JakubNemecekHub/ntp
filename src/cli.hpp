#pragma once

#include <string_view>
#include <optional>
#include <print>
#include <vector>
#include <unordered_map>
#include <functional>
#include <iterator>

#include "sock/sock.hpp"

#include "conf.hpp"
#include "version.hpp"

namespace cli
{

using ArgIterator = std::vector<std::string_view>::iterator;
using Handler = std::function<bool(ArgIterator)>;

constexpr std::string_view help { R"(
NTP client

Usage ntp [options] <address>

Arguments
    address         Address of an NTP server

Option
    -h, --help      Show this help message and exit
    -v, --version   Display version information
    )"
};

inline void show_help()
{
    std::println(help);
}


inline void show_version()
{
    std::println(meta::version);
}

inline void set_string(std::string& string, ArgIterator it)
{
    ++it;
    string = *it;
}

std::optional<sck::Conf> parse_args(int argc, const char *argv[])
{
    if ( argc > 2 )
    {
        std::println("Too many arguments");
        return std::nullopt;
    }
    else if ( argc == 1 )
    {
        std::println(stderr, "Please provide NTP server's address");
        return std::nullopt;
    }
    std::vector<std::string_view> args { argv + 1, argv + argc };

    sck::Conf conf {
        .port_str = std::string(DEFAULT_PORT),
    };

    const std::unordered_map<std::string_view, Handler> flags {
        {"-h",        [&](auto it){ show_help(); return true; }                    },
        {"--help",    [&](auto it){ show_help(); return true; }                    },
        {"-v",        [&](auto it){ show_version(); return true; }                 },
        {"--version", [&](auto it){ show_version(); return true; }                 },
    };

    for ( auto it { args.begin() }; it != args.end(); ++it )
    {
        if ( auto flag { flags.find(*it)}; flag != flags.end() )
        {
            if ( flag->second(it) )
            {
                return std::nullopt;
            }
        }
        else if ( it->starts_with('_') )
        {
            std::println(stderr, "Unknown option {}", *it);
            return std::nullopt;
        }
        else
        {
            conf.addr_str = *it;
        }
    }

    return conf;
    
}

} // namespace cli