#include "CustomSpineReader.h"
#include <spine/SkeletonJson.h>
#include <spine/SkeletonBinary.h>
#include <spine/Atlas.h>
#include <vector>
#include <string>
#include <iostream>
#include "global_func.h"

SpineData::SpineData(const char* SkeletonPath, std::vector<std::string>& altasList, bool isBinary,float mixTime) :isBinary(isBinary)
{

	Count = altasList.size();
	if (altasList.size() > 1)
	{
		//atlas = new Atlas[altasList.size()];
		//for (int i = 0; i < altasList.size(); i++)
		//{
		//	atlas[i] = Atlas(altasList[i].data(), TextureLoader);
		//}
		throw std::runtime_error("Can't accept more than one atlas");
	}
	else
	{
		auto sbuffer=new std::vector<std::string*>();
		atlas = spAtlas_createFromFile(altasList[0].data(),sbuffer);
	}
	if (isBinary)
	{
		skeletonFile.sb = spSkeletonBinary_create(atlas);
		skeletonData = spSkeletonBinary_readSkeletonDataFile(skeletonFile.sb,SkeletonPath);
	}
	else
	{
		skeletonFile.sj =spSkeletonJson_create(atlas);
		skeletonData = spSkeletonJson_readSkeletonDataFile(skeletonFile.sj,SkeletonPath);
	}
	animData = spAnimationStateData_create(skeletonData);
	animData->defaultMix=mixTime;
	skeleton=new CustomSkeleton(skeletonData);
	animationState = new CustomAnimationState(animData);
}
CustomSkeleton* SpineData::getSkeleton()
{
	return skeleton;
}
CustomAnimationState* SpineData::getAnimationState()
{
	return animationState;
}
SpineData::~SpineData()
{
	if (skeleton)
	{
		delete skeleton;
	}
	if (animationState)
	{
		delete animationState;
	}
	auto sbuffer = (std::vector<std::string*>*)atlas->rendererObject;
	for (int i = 0; i < sbuffer->size(); i++)
	{
		delete sbuffer->at(i);
	}
	delete sbuffer;
	spAtlas_dispose(atlas);
	if (isBinary)
		spSkeletonBinary_dispose(skeletonFile.sb);
	else
		spSkeletonJson_dispose(skeletonFile.sj);
	spSkeletonData_dispose(skeletonData);
	spAnimationStateData_dispose(animData);

	
}
