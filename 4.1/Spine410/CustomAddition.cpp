#include <spine/Skeleton.h>
#include <spine/Slot.h>
#include <spine/MeshAttachment.h>
#include <spine/RegionAttachment.h>


//float getR();
//float getG();
//float getB();
//float getA();
//float* getUVsPtr();

using namespace spine;
//Skeleton 添加float getR,getG,getB,getA
float Skeleton::getR()
{
	return  this->_color.r;
}
float Skeleton::getG()
{
    return this->_color.g;
}

float Skeleton::getB()
{
    return this->_color.b;
}

float Skeleton::getA()
{
    return this->_color.a;
}
//Slot 添加 float getR,getG,getB,getA
float Slot::getR()
{
    return  this->_color.r;
}
float Slot::getG()
{
    return this->_color.g;
}

float Slot::getB()
{
    return this->_color.b;
}

float Slot::getA()
{
    return this->_color.a;
}

//MeshAttachment 添加 float getR,getG,getB,getA, float*  getUVsPtr()
float MeshAttachment::getR()
{
    return this->_color.r;
}

float MeshAttachment::getG()
{
    return this->_color.g;
}

float MeshAttachment::getB()
{
    return this->_color.b;
}

float MeshAttachment::getA()
{
    return this->_color.a;
}
float* MeshAttachment::getUVsPtr()
{
    return this->_uvs.buffer();
}
//RegionAttachment 添加 float getR,getG,getB,getA, float*  getUVsPtr()
float RegionAttachment::getR()
{
    return this->_color.r;
}

float RegionAttachment::getG()
{
    return this->_color.g;
}

float RegionAttachment::getB()
{
    return this->_color.b;
}

float RegionAttachment::getA()
{
    return this->_color.a;
}

float* RegionAttachment::getUVsPtr()
{
    return this->_uvs.buffer();
}
//Altas
