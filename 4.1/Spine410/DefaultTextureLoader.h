#pragma once
#include <spine/TextureLoader.h>
#include <vector>
#include <string>

class DefaultTextureLoader:public spine::TextureLoader
{
public:
	void load(spine::AtlasPage& page, const spine::String& path) override;
	void unload(void* texture) override;
	~DefaultTextureLoader();
private:
	std::vector<std::string*> sbuffer;
};