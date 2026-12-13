#include <spine/extension.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include "global_func.h"
//static std::vector<std::string*> sbuffer;

void _spAtlasPage_createTexture(spAtlasPage* self, const char* path)
{
    std::vector<std::string*>* sbuffer = (std::vector<std::string*>*)self->atlas->rendererObject;
    for (int i=0;i<sbuffer->size();i++)
    {
        if (strcmp(sbuffer->at(i)->data(), path) == 0)
        {
            self->rendererObject=(void*)sbuffer->at(i);
            return;
        }
    }

    std::string* s_new = new std::string(path);
    sbuffer->push_back(s_new);
    self->rendererObject = (void*)s_new;
    s_new = nullptr;
    /*page.texturePath = String(path);*/
    return;
}

void _spAtlasPage_disposeTexture(spAtlasPage* self)
{

}


char* _spUtil_readFile(const char* path, int* length)
{
    const char* utf8Str = path;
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

    char* data = MALLOC(char,static_cast<size_t>(size));
    if (!data)
    {
        file.close();
        throw std::runtime_error("Read file fail: " + pathStr + " (memory allocation failed)");
    }

    if (!file.read(data, size))
    {
        FREE(data);
        file.close();
        throw std::runtime_error("Read file fail: " + pathStr + " (read failed)");
    }
    file.close();

    *length = static_cast<int>(size);
    return data;
};



