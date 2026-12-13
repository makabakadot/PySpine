#include <spine/Extension.h>
#include <filesystem>
#include <spine/SpineString.h>
#include <fstream>
#include <stdexcept>

class CustomSpineExtension:public spine::DefaultSpineExtension
{
public:
    virtual char* _readFile(const spine::String& path, int* length) override
    {
        const char* utf8Str = path.buffer();
        std::string pathStr(utf8Str); 
        std::u8string u8str(reinterpret_cast<const char8_t*>(utf8Str));
        std::filesystem::path filePath(u8str); 

        std::ifstream file(filePath, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            throw std::runtime_error("Read file fail: " + pathStr + " (cannot open file)");
        }

        std::streamsize size = file.tellg();
        if (size <= 0)
        {
            file.close();
            throw std::runtime_error("Read file fail: " + pathStr + " (file is empty or tellg failed)");
        }
        file.seekg(0, std::ios::beg);

        char* data = SpineExtension::alloc<char>(static_cast<size_t>(size), __FILE__, __LINE__);
        if (!data)
        {
            file.close();
            throw std::runtime_error("Read file fail: " + pathStr + " (memory allocation failed)");
        }

        if (!file.read(data, size))
        {
            SpineExtension::free(data, __FILE__, __LINE__);
            file.close();
            throw std::runtime_error("Read file fail: " + pathStr + " (read failed)");
        }
        file.close();

        *length = static_cast<int>(size);
        return data;
    }
};






spine::SpineExtension* spine::getDefaultExtension()
{
	return new CustomSpineExtension();
}