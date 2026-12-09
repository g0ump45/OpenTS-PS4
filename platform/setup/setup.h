/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace otsetup {
using Progress=std::function<bool(const std::string&)>;
struct Item {std::string name;bool directory;};
std::vector<Item> browse(const std::string& directory,bool zip);
std::string destination_name(std::string path);
bool ready(const std::string& directory);
void import_data(const std::string& source,const std::string& destination,const std::string& language,Progress progress);
void install(const std::string& destination,const std::string& language,Progress progress,bool include_movies=true);
void download(const std::string& url,const std::string& path,uint64_t expected,Progress progress);
std::string download_page(const std::string& url,Progress progress);
std::string sha256(const std::string& file,Progress progress);
#ifdef OPENTS_PS4_HOST_TEST
void test_raw(const std::string& source,const std::string& destination,uint64_t bytes,uint32_t crc);
#endif
}
