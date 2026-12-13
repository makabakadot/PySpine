#pragma once
#include <spine/Atlas.h>
#include "DefaultTextureLoader.h"
#include <spine/SkeletonBinary.h>
#include <spine/SkeletonJson.h>
#include <spine/SkeletonData.h>
#include <spine/AnimationStateData.h>
#include "CustomSkeleton.h"
#include "CustomAnimationState.h"
#include <vector>
#include <string>
using namespace spine;
//基础调用流程封装
union SkeletonFile
{
	SkeletonJson* sj;
	SkeletonBinary* sb;
};

class SpineData
{
public:
	SpineData(const char* SkeletonPath, std::vector<std::string>& altasList, bool isBinary, float mixTime);
	CustomSkeleton* getSkeleton();
	CustomAnimationState* getAnimationState();
	~SpineData();
private:
	int Count;
	bool isBinary;
	DefaultTextureLoader* TextureLoader;
	Atlas* atlas;
	SkeletonFile skeletonFile;
	SkeletonData* skeletonData;
	AnimationStateData* animData;
	CustomSkeleton* skeleton;
	CustomAnimationState* animationState;

	size_t size;
};