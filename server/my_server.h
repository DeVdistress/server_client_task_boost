#pragma once
#include <SDKDDKVer.h>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <boost/asio.hpp>
#include "ser_des.h"
#include "get_files_list.h"

using boost::asio::ip::tcp;

struct MyServer
{
    static const int max_length = 100*1024;
    static const std::chrono::seconds READ_TIMEOUT;

    void session(tcp::socket sock)
    {
        try
        {
            boost::asio::streambuf buf;
            
            while (true)
            {
                // Clear buffer for new request
                buf.consume(buf.size());
                
                // Read header first (cmd + total_size)
                char header[sizeof(SerDes::TypeCmd) + sizeof(size_t)];
                boost::system::error_code error;
                size_t bytes_read = boost::asio::read(sock, 
                    boost::asio::buffer(header, sizeof(header)), 
                    error);
                
                if (error == boost::asio::error::eof)
                {
                    std::cout << "Client disconnected" << std::endl;
                    break;
                }
                else if (error)
                {
                    std::cerr << "Read error: " << error.message() << std::endl;
                    break;
                }
                
                if (bytes_read != sizeof(header))
                {
                    std::cerr << "Incomplete header read" << std::endl;
                    break;
                }
                
                // Parse header
                size_t* cmd_ptr = reinterpret_cast<size_t*>(header);
                size_t* size_ptr = reinterpret_cast<size_t*>(header + sizeof(SerDes::TypeCmd));
                SerDes::TypeCmd cmd = static_cast<SerDes::TypeCmd>(*cmd_ptr);
                size_t total_size = *size_ptr;
                
                // Validate size
                if (total_size == 0 || total_size > max_length)
                {
                    std::cerr << "Invalid message size: " << total_size << std::endl;
                    break;
                }
                
                // Read the rest of the message
                boost::asio::streambuf data_buf;
                bytes_read = boost::asio::read(sock, data_buf, 
                    boost::asio::transfer_exactly(total_size - sizeof(header)),
                    error);
                
                if (error)
                {
                    std::cerr << "Data read error: " << error.message() << std::endl;
                    break;
                }
                
                // Deserialize the complete message
                DirListType dir;
                SerDes::deserialize(data_buf, dir, cmd);
                
                std::cout << "Received request for dir = '" << dir.first << "'" << std::endl;
                
                // Get the directory listing
                DirListType response_dir;
                response_dir.first = dir.first;
                bool success = GetFilesList::getInstance().getFilesList(dir.first, response_dir);
                
                if (!success)
                {
                    std::cerr << "Failed to get directory listing for: " << dir.first << std::endl;
                    // Send empty response or error indicator
                }
                
                std::cout << "--------------------" << std::endl;
                std::cout << "CMD = " << static_cast<unsigned long long>(cmd) << std::endl;
                GetFilesList::printIt(response_dir);
                
                // Prepare response
                boost::asio::streambuf response_buf;
                SerDes::TypeCmd response_cmd = SerDes::TypeCmd::submit_dir;
                size_t request_length = SerDes::serialize(response_buf, response_dir, response_cmd);
                
                // Send response
                assert(boost::asio::write(sock, response_buf) == request_length);
                
                std::cout << "Response sent successfully" << std::endl;
            }
        }
        catch (std::exception& e)
        {
            std::cerr << "Exception in session: " << e.what() << "\n";
        }
        
        // Clean up socket
        try
        {
            sock.close();
        }
        catch (...)
        {
            // Ignore errors on close
        }
    }

    void server(boost::asio::io_context& io_context, unsigned short port)
    {
        try
        {
            boost::asio::ip::tcp::acceptor a(io_context, tcp::endpoint(tcp::v4(), port));
            std::cout << "Server is listening on port " << port << std::endl;
            
            for (;;)
            {
                tcp::socket sock = a.accept();
                std::cout << "New client connected from: " 
                          << sock.remote_endpoint().address().to_string() 
                          << ":" << sock.remote_endpoint().port() << std::endl;
                
                // Use a thread pool or at least manage threads better
                std::thread(&MyServer::session, this, std::move(sock)).detach();
            }
        }
        catch (std::exception& e)
        {
            std::cerr << "Server error: " << e.what() << "\n";
            throw;
        }
    }

    int work(int port)
    {
        try
        {
            boost::asio::io_context io_context;
            server(io_context, port);
            io_context.run();
        }
        catch (std::exception& e)
        {
            std::cerr << "Exception in work: " << e.what() << "\n";
            std::cout << "Exception: " << e.what() << "\n";
        }

        return 0;
    }
};