#pragma once

#include <print>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <chrono>
#include <algorithm>
#include <ratio>
#include <cmath>

namespace NTP 
{

enum DT : size_t
{
    LI_VN_MODE      = 0,
    STRATUM         = 1,
    POLL            = 2,
    PRESICION       = 3,
    ROOT_DELAY      = 4,
    ROOT_DISPERISON = 8,
    REFERENCE_ID    = 12,
    REFERENCE_TS    = 16,
    ORIGIN_TS       = 24,
    RECEIVE_TS      = 32,
    TRANSMIT_TS     = 40,
};


enum LI : uint8_t
{
    NO_WARNING = 0,
    LAST_61 = 1,
    LAST_59 = 2,
    UNKNOWN = 3,
};


enum VERSION : uint8_t
{
    V3 = 3,
    V4 = 4,
};


enum MODE : uint8_t
{
    SYM_ACTIVE = 1,
    SYM_PASSIVE = 2,
    CLIENT = 3,
    SERVER = 4,
    BROADCAST = 5,
    CTRL_MSG = 6
};


using ntp_duration_t = std::chrono::duration<long double, std::pico>;
using ntp_time_point_t = std::chrono::time_point<std::chrono::system_clock, ntp_duration_t>;


class Datagram
{

private:

	// Difference (in seconds) between NTP epoch (01.01.1900) and UNIX epoch (01.01.1970)
    static constexpr std::chrono::seconds DELTA_DURATION { 2208988800 }; 
    
	static constexpr long double TERA { 1e12       };
	static constexpr long double UNIT { 1ULL << 32 }; // Unit of the fraction field in NTP Timestamp format

    static const uint8_t MASK_LI   { 0b11000000 };
    static const uint8_t MASK_VN   { 0b00111000 };
    static const uint8_t MASK_MODE { 0b00000111 };

    static uint32_t _combine(std::span<const uint8_t, 4> octets)
    {
        uint32_t res;
        std::memcpy(&res, octets.data(), sizeof(res));
        if constexpr ( std::endian::native == std::endian::little )
        {
            return std::byteswap(res);
        }
        return res;
    }
    static long double _combine_ld(std::span<const uint8_t, 4> octets)
    {
		return static_cast<long double>(_combine(octets));
	}

    static std::array<uint8_t, 4> _separate(uint32_t number)
    {
        if constexpr ( std::endian::native == std::endian::little )
        {
            number = std::byteswap(number);
        }
        std::array<uint8_t, 4> res;
        std::memcpy(res.data(), &number, sizeof(number));
        return res;
    }
    
    void _insert(uint32_t number, size_t index)
    {
		if constexpr ( std::endian::native == std::endian::little )
        {
            number = std::byteswap(number);
        }
		std::memcpy(data.begin() + index, &number, sizeof(number));
	}
	
	void _print_reference_id(uint8_t stratum, std::span<const uint8_t, 4> id) const
	{
		switch ( stratum )
		{
			case 0:
			case 1:
				for ( const auto& c : id )
				{
					std::print("{}", (char)c);
				}
				break;
			default: // IP address
				std::print("{}.{}.{}.{}", data[0], data[1], data[2], data[3]);
				break;
		}
	}

public:

    static const size_t SIZE { 48 };
    std::array<uint8_t, SIZE> data { 0 };

    /*
    * Create a minimal NTP datagram   
    *
    * Version is set to 4 and Mode to client 
    * Transmit timestamp is populated with current time, this value should be copied
    * into Origin timestamp by the server
    */
    Datagram()
    {
        version(VERSION::V4);
        mode(MODE::CLIENT);
        const std::chrono::time_point origin { std::chrono::system_clock::now() };
        timestamp(TRANSMIT_TS, origin); 
    }

    /*
    * Create a NTP datagram from array of octets
    */
    explicit Datagram(std::array<uint8_t, SIZE> input_data)
        : data {input_data} {} 

    /*
    * Create a NTP datagram from vector of octets
    */
    explicit Datagram(std::vector<uint8_t> input_data)
    {
        std::copy(input_data.begin(), input_data.begin() + SIZE, data.begin());
    }

    // Set Leap indicator
    inline void leap_indicator(LI li)
    {
        data[DT::LI_VN_MODE] = uint8_t(data[DT::LI_VN_MODE] | (MASK_LI & (li << 6)));
    }
    // Get Leap indicator - Test, this is probably wrong 
    inline LI leap_indicator() const
    {
        return LI(data[DT::LI_VN_MODE] & MASK_LI );
    }

    inline void version(VERSION version)
    {
        data[DT::LI_VN_MODE] = uint8_t(data[DT::LI_VN_MODE] | (MASK_VN & (version << 3))); 
    }
    inline VERSION version() const
    {
        return VERSION((data[DT::LI_VN_MODE] & MASK_VN) >> 3); 
    }

    inline void mode(MODE mode)
    {
        data[DT::LI_VN_MODE] = uint8_t(data[DT::LI_VN_MODE] | (MASK_MODE & mode)); 
    }
    inline MODE mode() const
    {
        return MODE(data[DT::LI_VN_MODE] & MASK_MODE);
    }
    
    inline uint8_t stratum() const
    {
        return data[DT::STRATUM];
    }

    ntp_time_point_t timestamp(DT ts) const
    {      
		const auto view                    { std::span<const uint8_t, SIZE>(data)                       };
        const std::chrono::seconds seconds { _combine(view.subspan(ts).first<4>())                      };
        const ntp_duration_t fraction      { _combine_ld(view.subspan(ts + 4).first<4>()) * TERA / UNIT };
        return ntp_time_point_t { (ntp_duration_t(seconds) + fraction) - DELTA_DURATION };
    }

    template <typename C, typename D>
    void timestamp(DT ts, std::chrono::time_point<C, D> time)
    {
        time += DELTA_DURATION;
        const auto duration { std::chrono::duration_cast<ntp_duration_t>(
				time.time_since_epoch()
		) };
		long double seconds { 0.0 };
		const long double fraction { std::modf(duration.count() / TERA, &seconds) * UNIT }; 
		_insert(seconds, ts);
		_insert(fraction, ts + 4);
    }

    /*
    * Print out the datagram's octets in binary form
    */
    void print() const
    {
        // Print Header details
        std::println("Header:");
        std::print("Leap indicator: ");
        switch ( leap_indicator()  )
        {
        case LI::NO_WARNING: std::println("no warning");                             break;
        case LI::LAST_61:    std::println("last minute of the day has 61 seconds");  break;
        case LI::LAST_59:    std::println("last minute of the day has 59 seconds "); break;
        case LI::UNKNOWN:    std::println("unknown (clock unsynchronized)");         break;
        default:             std::println("invalid leap indicator");                 break;
        }
        std::print("Version: ");
        switch ( version() )
        {
        case VERSION::V3: std::println("3");               break;
        case VERSION::V4: std::println("4");               break;
        default:          std::println("Unknown version"); break;
        }
        std::print("Mode: ");
        switch ( mode() )
        {
        case MODE::CLIENT: std::println("Client");     break;
        case MODE::SERVER: std::println("Server");     break;
        default:           std::println("Some other"); break;
        }
        std::println("Stratum: {}", stratum());
        std::println("Datagram:");
        //
        size_t row_counter    { 0 };
        const size_t size { data.size() };
        const auto view { std::span<const uint8_t, SIZE>(data) };
        std::println("                       0        1        2        3");
        for ( size_t i {0}; i < size; i += 4 )
        {
            switch ( row_counter )
            {
            case 0:  std::print("Header............."); break;
            case 1:  std::print("Root Delay........."); break;
            case 2:  std::print("Root Dispersion...."); break;
            case 3:  std::print("Reference ID......."); break;
            case 4:  std::print("Reference Timestamp"); break;
            case 6:  std::print("Origin Timestamp..."); break;
            case 8:  std::print("Receive Timestamp.."); break;
            case 10: std::print("Transmit Timestamp."); break;
            default: std::print("                   "); break;
            }
            std::print(" {:02} ", row_counter * 4);
            for ( size_t j {i}; j < i + 4; ++j )
            {
                std::print("{:08b} ", data[j]);
            }
            const uint32_t row_value { _combine(view.subspan(i).first<4>()) };
            std::print(" {:10} ", row_value);
            // For rows 4, 6, 8, 10 print timestamp as std::chrono::timepoint
            switch ( row_counter )
            {
                case 4:
                case 6:
                case 8:
                case 10:
                    std::print("{:%d.%m.%Y %T}", timestamp((DT)(row_counter * 4))); break;
                default: break;
            }
            // For row 3 print ASCII
            switch ( row_counter )
            {
            case 3:
                //for ( size_t j {i}; j < i + 4; ++j )
                //{
                    //std::print("{} ", (char)data[j]);
                //}
                _print_reference_id(stratum(), view.subspan(i).first<4>());
                break;
            default: break;
            }
            ++row_counter;
            std::println();
        }
        std::println();
    }

};

}; // namespace NTP
