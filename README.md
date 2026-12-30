# server-client task
## Dependency:
* MSVC 2022 - 14.3
* Boost - 1.93.0 - lib64-msvc-14.3
### It needs that boost was installed in a folder:
* src to C:\boost\boost_1_91_0\
* bins to C:\boost\boost_1_91_0\lib64-msvc-14.3
### This one has *big issue*. When server trying to return data after request from client, the server and client does not work correctly and freezes, I think that I need to rework the client, but there is no time for this

ToDo:
To study this:
1. https://github.com/sun1211/boost_asio_cpp_network_programming
2. https://github.com/sun1211/boost_library_tutorial
3. https://habr.com/ru/post/192284/
4. https://www.boost.org/doc/libs/1_93_0/
