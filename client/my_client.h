#pragma once
#include <SDKDDKVer.h>
#include <ostream>
#include <sstream>
#include <thread>
#include <boost/asio.hpp>
#include "ser_des.h"
#include "get_files_list.h"
#include "single_tone.h"

using boost::asio::ip::tcp;

struct MyClient
{
#if(1)
    static const int max_length = 100 * 1024;
    boost::asio::io_context io_context;
    tcp::socket s;
    tcp::resolver resolver;

    MyClient() : io_context(), s(io_context), resolver(io_context) {}

    std::string getPathFromConsole()
    {

        while (true) {
            std::cout << "Enter directory to view it\n(for example d:\\):\n";
            std::string consol;
            std::cin >> consol;

            const std::filesystem::path path(consol);
            std::error_code ec;
            if (std::filesystem::is_directory(path, ec))
                return consol;
        }
    }

    size_t up_to_enter(const boost::system::error_code&, size_t bytes)
    {
        for (size_t i = 0; i < bytes; ++i)
            //if (buff[i + offset] == '\n')
            //    return 0;
            return 1;
    }

    void on_read(const boost::system::error_code&, size_t) {}

	int work(char* host, char* port)
	{
		boost::asio::streambuf buf;
		boost::asio::streambuf buf_r;

		try
		{
			boost::asio::connect(s, resolver.resolve(host, port));

			while (true)
			{
				std::string path = getPathFromConsole();

				DirListType tmp;
				tmp.first = path;
				SerDes::TypeCmd cmd = SerDes::TypeCmd::request_dir;

				// Clear buffer before writing
				buf.consume(buf.size());
				size_t request_length = SerDes::serialize(buf, tmp, cmd);
				boost::asio::write(s, buf);

				// Clear read buffer
				buf_r.consume(buf_r.size());
				
				DirListType dir;
				SerDes::TypeCmd response_cmd;
				size_t total_size = 0;
				size_t already_read_ = 0;

				// Read the response
				while (true)
				{
					boost::system::error_code error;
					
					// Read header size
					if (buf_r.size() < (sizeof(SerDes::TypeCmd) + sizeof(size_t)))
					{
						if (total_size == 0) {
							size_t bytes = boost::asio::read(s, buf_r,
								boost::asio::transfer_exactly(
									sizeof(SerDes::TypeCmd) + sizeof(size_t)),
								error);

							if (error == boost::asio::error::eof)
							{
								std::cout << "Server closed connection" << std::endl;
								return 0;
							}
							else if (error)
								throw boost::system::system_error(error);

							total_size = SerDes::deserialize(buf_r, dir, response_cmd, true);
						}
						else {
							size_t bytes = boost::asio::read(s, buf_r,
								boost::asio::transfer_exactly(
									total_size - (sizeof(SerDes::TypeCmd) + sizeof(size_t))), error);

							if (error == boost::asio::error::eof)
							{
								std::cout << "Server closed connection" << std::endl;
								return 0;
							}
							else if (error)
								throw boost::system::system_error(error);
						}
					}

					// If we have the full message
					if (total_size > 0 && buf_r.size() == total_size - (sizeof(SerDes::TypeCmd) + sizeof(size_t)))
					{	
						// Deserialize the complete message
						SerDes::deserialize(buf_r, dir, response_cmd);
						
						std::cout << "get list of dir = '" << dir.first << "'" << std::endl;
						std::cout << "--------------------" << std::endl;
						std::cout << "CMD = " << static_cast<unsigned long long>(response_cmd) << std::endl;
						GetFilesList::printIt(dir);
						
						// Clear the read buffer
						buf_r.consume(buf_r.size());
						total_size = 0;
						break;
					}
				}
			}
		}
		catch (std::exception& e)
		{
			std::cerr << "Exception: " << e.what() << "\n";
		}

		return 0;
	}

#endif
};


