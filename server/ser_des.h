#pragma once
#include <SDKDDKVer.h>
#include "get_files_list.h"
#include <boost/asio.hpp>

struct SerDes
{
    enum class TypeCmd : size_t
    {
        request_dir = 0xFFA07502,
        submit_dir  = 0x55A07501,
    };

    inline static const size_t serialize(boost::asio::streambuf& buf, const DirListType& wt, const TypeCmd& cmd) {
        std::ostream out(&buf);
        size_t total_size = 0;

        // Cmd
        size_t my_cmd = static_cast<size_t>(cmd);
        out.write(reinterpret_cast<const char*>(&my_cmd), sizeof(my_cmd));

        // Total size
        total_size = sizeof(my_cmd) + sizeof(total_size) +
            sizeof(size_t) + wt.first.size();

        if (cmd != TypeCmd::request_dir) {
            total_size += sizeof(size_t);
            for (size_t i = 0; i < wt.second.size(); ++i) {
                total_size += sizeof(wt.second[i].size_name) +
                    wt.second[i].size_name + sizeof(wt.second[i].size_type) +
                    wt.second[i].size_type + sizeof(wt.second[i].enum_type) +
                    sizeof(wt.second[i].size_of_file);
            }
        }

        out.write(reinterpret_cast<const char*>(&total_size), sizeof(total_size));

        // First size
        size_t first_size = wt.first.size();
        out.write(reinterpret_cast<const char*>(&first_size), sizeof(first_size));

        // First
        out.write(wt.first.c_str(), wt.first.size());

        if (cmd != TypeCmd::request_dir) {
            // Second size
            size_t second_size = wt.second.size();
            out.write(reinterpret_cast<const char*>(&second_size), sizeof(second_size));
                        
            // Second
            if (!wt.second.empty())
            {
                for (const auto& elem : wt.second) {
                    out.write(reinterpret_cast<const char*>(&elem.size_name), sizeof(elem.size_name));
                    out.write(reinterpret_cast<const char*>(elem.name.data()), elem.size_name);
                    out.write(reinterpret_cast<const char*>(&elem.size_type), sizeof(elem.size_type));
                    out.write(reinterpret_cast<const char*>(elem.type.data()), elem.size_type);
                    out.write(reinterpret_cast<const char*>(&elem.enum_type), sizeof(elem.enum_type));
                    out.write(reinterpret_cast<const char*>(&elem.size_of_file), sizeof(elem.size_type));
                }
            }
        }

        assert(total_size == buf.size());
        return total_size;
    }

    inline static void deserializeFileInfo(std::istream &is, size_t &total_size, DirListType& wt) {
        FileInfo tmp;

        is.read(reinterpret_cast<char*>(&tmp.size_name), sizeof(tmp.size_name));
        total_size += sizeof(tmp.size_name);

        tmp.name.resize(tmp.size_name);
        is.read(tmp.name.data(), tmp.size_name);
        total_size += tmp.size_name;

        is.read(reinterpret_cast<char*>(&tmp.size_type), sizeof(tmp.size_type));
        total_size += sizeof(tmp.size_type);

        tmp.type.resize(tmp.size_type);
        is.read(tmp.type.data(), tmp.size_type);
        total_size += tmp.size_type;

        is.read(reinterpret_cast<char*>(&tmp.enum_type), sizeof(tmp.enum_type));
        total_size += sizeof(tmp.enum_type);

        is.read(reinterpret_cast<char*>(&tmp.size_of_file), sizeof(tmp.size_of_file));
        total_size += sizeof(tmp.size_of_file);

        wt.second.emplace_back(std::move(tmp));
    }

    inline static const size_t deserializeN(boost::asio::streambuf& buf, DirListType& wt, TypeCmd& cmd) {
        std::istream is(&buf);

        size_t my_cmd = static_cast<size_t>(cmd);
        size_t total_size = 0;
        size_t first_size = 0;
        size_t second_size = 0;
        size_t true_total_size = 0;

        // Cmd
        is.read(reinterpret_cast<char*>(&my_cmd), sizeof(my_cmd));
        total_size += sizeof(my_cmd);

        // Total size
        is.read(reinterpret_cast<char*>(&true_total_size), sizeof(true_total_size));
        total_size += sizeof(total_size);

        // First size
        is.read(reinterpret_cast<char*>(&first_size), sizeof(first_size));
        total_size += sizeof(first_size);

        // First
        wt.first.resize(first_size);
        is.read(wt.first.data(), first_size);
        total_size += wt.first.size();

        cmd = static_cast<TypeCmd>(my_cmd);
        if (cmd != TypeCmd::request_dir) {
            // Second size
            is.read(reinterpret_cast<char*>(&second_size), sizeof(second_size));
            total_size += sizeof(second_size);

            for (size_t i = 0; i < second_size; ++i)
                deserializeFileInfo(is, total_size, wt);
        }

        assert(true_total_size == total_size);
        return total_size;
    }

    inline static const size_t deserialize(boost::asio::streambuf& buf, DirListType& wt, TypeCmd& cmd, bool only_cmd_and_size = false) {
        std::istream is(&buf);

        size_t my_cmd = static_cast<size_t>(cmd);
        size_t total_size = 0;
        size_t first_size = 0;
        size_t second_size = 0;
        size_t true_total_size = 0;

        if (only_cmd_and_size) {
            // Cmd
            is.read(reinterpret_cast<char*>(&my_cmd), sizeof(my_cmd));
            total_size += sizeof(my_cmd);
            cmd = static_cast<TypeCmd>(my_cmd);

            // Total size
            is.read(reinterpret_cast<char*>(&true_total_size), sizeof(true_total_size));
            total_size += sizeof(total_size);

            return true_total_size;
        }
        else 
        {
            // First size
            is.read(reinterpret_cast<char*>(&first_size), sizeof(first_size));
            total_size += sizeof(first_size);

            // First
            wt.first.resize(first_size);
            is.read(wt.first.data(), first_size);
            total_size += wt.first.size();

            cmd = static_cast<TypeCmd>(my_cmd);
            if (cmd != TypeCmd::request_dir) {
                // Second size
                is.read(reinterpret_cast<char*>(&second_size), sizeof(second_size));
                total_size += sizeof(second_size);

                for (size_t i = 0; i < second_size; ++i)
                    deserializeFileInfo(is, total_size, wt);
            }
        }
        return total_size;
    }
};

