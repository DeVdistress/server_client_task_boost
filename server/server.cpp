// server.cpp
//
#include "my_server.h"
#include "get_files_list.h"
#include "ser_des.h"
#include "work_with_ip.h"

#define TEST_IS_WORKING         (0)
#define THIS_ONE_HAS_MAIN       (1)

void testGetIp() {
    try {
        for (const auto& bcast : WorkWithIp::get_broadcast_addresses()) {
            std::cout << WorkWithIp::to_string(bcast) << '\n';
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
    }
}

void testFileList() {
    DirListType tmp, tmp2;
    GetFilesList::getInstance().getFilesList("E:/", tmp);
    GetFilesList::printIt(tmp);
    GetFilesList::getInstance().getFilesList("F:/", tmp);
    GetFilesList::printIt(tmp);
    GetFilesList::getInstance().getFilesList("C:/boost/boost_1_93_0", tmp);
    GetFilesList::printIt(tmp);
    GetFilesList::getInstance().getFilesList("C:/Python/Python315", tmp);
    GetFilesList::printIt(tmp);

    boost::asio::streambuf buf;
    SerDes::TypeCmd cmd = SerDes::TypeCmd::request_dir;
    SerDes::TypeCmd cmd2;

#if(1)
    SerDes::serialize(buf, tmp, cmd);

    SerDes::deserializeN(buf, tmp2, cmd2);
    std::cout << "--------------------" << std::endl;
    std::cout << "CMD = " << static_cast<unsigned long long>(cmd) << std::endl;
    GetFilesList::printIt(tmp2);
#endif
    cmd = SerDes::TypeCmd::submit_dir;
    SerDes::serialize(buf, tmp, cmd);

    SerDes::deserializeN(buf, tmp2, cmd2);
    std::cout << "--------------------" << std::endl;
    std::cout << "CMD = " << static_cast<unsigned long long>(cmd) << std::endl;
    GetFilesList::printIt(tmp2);
}

#if defined(THIS_ONE_HAS_MAIN) && (THIS_ONE_HAS_MAIN > 0)
    int main(int argc, char* argv[])
    {
        int port = 0;

        // for right print russian without wchar
        SetConsoleOutputCP(CP_UTF8);

    #if defined(TEST_IS_WORKING) && (TEST_IS_WORKING > 0)
        testGetIp();
        testFileList();
    #endif

        if (argc != 2)
        {
            std::cerr << "Usage: server <port>\n";
            return 1;
        }
        
        port = std::atoi(argv[1]);
    
        MyServer ser;
        ser.work(port);


        return 0;
    }
#endif
#undef THIS_ONE_HAS_MAIN
#undef TEST_IS_WORKING