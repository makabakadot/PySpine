#include "DefaultTextureLoader.h"
#include <spine/Atlas.h>
#include <spine/SpineString.h>
void DefaultTextureLoader::load(spine::AtlasPage& page, const spine::String& path)
{
	const char* _path = path.buffer();
	for (std::string* s : sbuffer)
	{
		if (strcmp(s->data(), _path) == 0)
		{
			page.setRendererObject((void*)s);
			return;
		}
	}

	std::string* s_new = new std::string(path.buffer());
	sbuffer.push_back(s_new);
	page.setRendererObject((void*)s_new);
	s_new = nullptr;
	/*page.texturePath = String(path);*/
	return;
}

void DefaultTextureLoader::unload(void* texture)
{
	return;
}

DefaultTextureLoader::~DefaultTextureLoader()
{
	for (std::string* s : sbuffer)
	{
		delete s;
	}
	sbuffer.clear();
}
