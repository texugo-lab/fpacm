#include <filesystem>
#include <string>

extern "C" {
void create_directory(const char* path);
void remove_directory(const char* path);
int	 exists(const char* path);
int	 substringinstring(const char* string, const char* substring);
}

void create_directory(const char* path) { std::filesystem::create_directories(std::string(path)); }
void remove_directory(const char* path) { std::filesystem::remove_all(std::string(path)); }
int	 exists(const char* path) { return std::filesystem::exists(std::string(path)); }
int	 substringinstring(const char* string, const char* substring) { return std::string(string).find(std::string(substring)) != std::string::npos; }
