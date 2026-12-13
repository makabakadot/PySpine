#include "GLArray.h"
#include <limits>
GLArray::GLArray()
{
	buffer = nullptr;
	buffer_size = 0;
	Names.reserve(9);
	ibo = nullptr;
}

void GLArray::IndexName(std::string* name,int* index)
{
	for (int i = 0; i < Names.size(); i++)
	{
		if ((*name) == (*(Names[i])))
		{
			*index=i;
			return;
		}
	}
	*index = Names.size();
	Names.push_back(new std::string(*name));
}

iboBuffer* GLArray::getIBO()
{
	return ibo;
}

GLArray::~GLArray()
{
	if (buffer)
	{
		delete[] buffer;
	}
	for (int i = 0; i < Names.size(); i++)
	{
		delete Names[i];
		Names[i] = nullptr;
	}
	if (ibo)
	{
		delete ibo;
	}
}

iboBuffer::iboBuffer()
{
	ibo_data=nullptr;
	size = 0;

}

iboBuffer::~iboBuffer()
{
	if (ibo_data)
	{
		delete[] ibo_data;
	}
}

GLArraySetUp::GLArraySetUp():GLArray()
{
	maxX = std::numeric_limits<float>::lowest();
	maxY = std::numeric_limits<float>::lowest();
	minX = std::numeric_limits<float>::max();
	minY = std::numeric_limits<float>::max();
}

GLArraySetUp::~GLArraySetUp()
{
}

float GLArraySetUp::GetXsize()
{
	return maxX- minX;
}

float GLArraySetUp::GetYsize()
{
	return maxY - minY;
}

