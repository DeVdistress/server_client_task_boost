// client.cpp
//
#include <iostream>
#include <string>
#include "my_client.h"

#if(1)
int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::cerr << "Usage: client <host> <port>\n";
        return 1;
    }

    char *host = argv[1];
    char *port = argv[2];

    // for right print russian without wchar
    SetConsoleOutputCP(CP_UTF8);

    MyClient cl;
    cl.work(host, port);


    return 0;
}
#endif