#pragma once
#include <boost/asio.hpp>
#include <boost/asio/ip/udp.hpp>
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/socket_base.hpp>
#include <boost/system/error_code.hpp>
#include <array>
#include <string>
#include <thread>
#include "work_with_ip.h"

struct ReceiveAndSend {
    static void sender() {
        std::vector<WorkWithIp::IpAndBroadcastType> ip_and_broadcasts;

        try {
            ip_and_broadcasts = WorkWithIp::get_broadcast_addresses();
            for (const auto& bcast : ip_and_broadcasts) {
                std::cout << WorkWithIp::to_string(bcast) << '\n';
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << '\n';
        }

        boost::asio::io_context io;
        auto work_guard = boost::asio::make_work_guard(io); // Prevent run() from exiting when the queue is empty

        boost::asio::ip::udp::socket socket(io);
        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::socket_base::broadcast(true));
        socket.bind(boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0));

        boost::asio::ip::udp::endpoint target(
            boost::asio::ip::make_address(!ip_and_broadcasts.empty()?
                ip_and_broadcasts[0].second.to_string():"255.255.255.255"), 9123);

        std::string msg = !ip_and_broadcasts.empty() ?
            ip_and_broadcasts[0].first.to_string() : "127.0.0.1";
        socket.async_send_to(boost::asio::buffer(msg), target,
            [](const boost::system::error_code& ec, std::size_t bytes) {
                if (!ec) { /* Sent successfully */ }
            });

        std::thread t([&] { io.run(); });
        // ... After sending is complete
        work_guard.reset();
        io.stop();
        t.join();
    }

    static void receiver() {
        boost::asio::io_context io;
        boost::asio::ip::udp::socket socket(io);

        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::socket_base::reuse_address(true));
        socket.set_option(boost::asio::socket_base::broadcast(true));
        socket.bind(boost::asio::ip::udp::endpoint(
            boost::asio::ip::address_v4::any(), 9123));

        std::array<char, 1024> buf;
        boost::asio::ip::udp::endpoint sender;

        // Key: submit the first asynchronous receive before run()
        socket.async_receive_from(boost::asio::buffer(buf), sender,
            [&](const boost::system::error_code& ec, std::size_t len) {
                if (!ec) {
                    // Process buf[0..len)
                }
                // Resubmit to maintain the receive loop
                socket.async_receive_from(boost::asio::buffer(buf), sender, /* same lambda */);
            });

        io.run(); // At this point the queue already has tasks, it won't exit immediately
    }
};