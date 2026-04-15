#include <iostream>
#include<algorithm>

#include "sock/sock.hpp"

#include "datagram.h"
#include "cli.hpp"


void run(sck::Conf conf);


int main(int argc, const char *argv[])
{
    const std::optional<sck::Conf> conf { cli::parse_args(argc, argv) };
    if ( conf.has_value() )
    {
        run(conf.value());
    }
    return 0;
}

void run(sck::Conf conf)
{
    NTP::Datagram datagram {};
    conf.data.resize(datagram.data.size());
    std::copy(datagram.data.begin(), datagram.data.end(), conf.data.begin());

    const auto response { sck::send_udp(conf) };
    if ( !response.has_value() )
    {
        return;
    }
    
    NTP::Datagram response_datagram { response.value() };
	response_datagram.print();
	const NTP::ntp_time_point_t client_transmit { response_datagram.timestamp(NTP::DT::ORIGIN_TS)   }; // t0
	const NTP::ntp_time_point_t server_receive  { response_datagram.timestamp(NTP::DT::RECEIVE_TS)  }; // t1
	const NTP::ntp_time_point_t server_transmit { response_datagram.timestamp(NTP::DT::TRANSMIT_TS) }; // t2
	const NTP::ntp_time_point_t client_receive  { std::chrono::system_clock::now()                  }; // t3
	
	const auto delay { (client_receive - client_transmit) - (server_transmit - server_receive) };
	std::println("Delay: {}", delay);
	const auto offset { ((server_receive - client_transmit) + (server_transmit - client_receive)) / 2 };
	std::println("Offset {}", offset);
	
}
