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
	// 逐段的 (ibo 起始, ibo 个数, 混合模式 0=normal 1=additive 2=multiply 3=screen)，
	// 三连一组。渲染端可据此用不同的 GL 混合函数分批绘制（原先只能整骨架一个全局
	// 混合函数，乘法的影子因此被当成普通 alpha 画成浅粉）。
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
