#pragma once
#include <vector>
#include <string>

class iboBuffer
{
public:
	iboBuffer();
	int* ibo_data;
	int size;
	~iboBuffer();
};


class GLArray
{
public:
	GLArray();
	float* buffer;
	int buffer_size;

	iboBuffer* ibo;
	void IndexName(std::string* name, int* index);
	iboBuffer* getIBO();
	std::vector<std::string*> Names;
	// (ibo start, ibo count, blend mode) triples, filled by AppendBlendRanges
	std::vector<int> blendRanges;
	~GLArray();
};

class GLArraySetUp:public GLArray
{
public:
	GLArraySetUp();
	~GLArraySetUp();
	float minX;
	float maxX;
	float minY;
	float maxY;
	float GetXsize();
	float GetYsize();

};
