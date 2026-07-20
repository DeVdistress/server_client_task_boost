#include "get_files_list.h"

namespace fs = std::filesystem;

bool GetFilesList::exploreFolder(const std::string& name)
{
    MY_LOCKER_MUTEX

    bool res = false;
    const std::string pathString = name;
    const fs::path path(pathString);
    std::error_code ec;

    DirListType tmp;
    
    if (fs::is_directory(path, ec))
    {
        tmp.first = path.string();

        // Check cache before exploring
        if (!this->cash.isValid(tmp.first)) {
            try {
                for (auto const& entry : fs::directory_iterator(path)) {
                    FileInfo tmp_f_i;
                    getFileStatus(entry.path(), tmp_f_i);
                    tmp.second.emplace_back(std::move(tmp_f_i));
                }
                this->cash.setList(tmp);
            }
            catch (const std::exception& e) {
                std::cerr << "Error exploring directory: " << e.what() << std::endl;
                return false;
            }
        }
        res = true;
    }

    if (ec)
    {
        std::cerr << "Error in is_directory: " << ec.message() << std::endl;
        std::cout << "Error in is_directory: " << ec.message() << std::endl;
        res = false;
    }
    return res;
}

bool GetFilesList::getFilesList(const std::string& name, DirListType& out_list)
{
    bool res = false;
    
    // Explore folder (already has lock)
    res = exploreFolder(name);
    
    if (res) {
        MY_LOCKER_MUTEX
        out_list.first = name;
        res = cash.getList(out_list);
    }
    return res;
}

bool GetFilesList::getFileStatus(const fs::path& name, FileInfo& f)
{   
    bool res = false;

    try {
        fs::file_status s = fs::status(name);

        if (fs::is_regular_file(s)){ 
            f.enum_type = FileInfo::TypeFile::file;
            f.size_of_file = fs::file_size(name);
            f.name = name.filename().string();      
        }
        else if (fs::is_directory(s)) {
            f.enum_type = FileInfo::TypeFile::dir;
            f.name = name.filename().string();
        }
        else if (fs::is_symlink(s)) {
            f.enum_type = FileInfo::TypeFile::symlink;
            f.name = name.filename().string();
        }
        else {
            f.enum_type = FileInfo::TypeFile::unknown;
            f.name = name.filename().string();
        }

        f.type = FileInfo::getFileTypeString(f.enum_type);
        res = true;
    }
    catch (const std::exception& e) {
        std::cerr << "Error getting file status for " << name << ": " << e.what() << std::endl;
    }
    
    return res;
}

void GetFilesList::printIt(const DirListType& stuff)
{
    MY_LOCKER_MUTEX

    std::cout << "--------------------" << std::endl;
    std::cout << "Directory: " << stuff.first << std::endl;
    std::cout << "Files: " << stuff.second.size() << std::endl;

    for (const auto& i : stuff.second) {
        std::cout << "\t" << i.name << " " << i.type;

        if (i.enum_type == FileInfo::TypeFile::file)
            std::cout << " " << HumanReadable{ i.size_of_file };

        std::cout << std::endl;
    }
}