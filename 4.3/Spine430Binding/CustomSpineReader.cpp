#include "CustomSpineReader.h"
#include "DefaultTextureLoader.h"
#include <spine/SkeletonJson.h>
#include <spine/SkeletonBinary.h>
#include <spine/Atlas.h>
#include <vector>
#include <string>
#include <iostream>
SpineData::SpineData(const char* SkeletonPath, std::vector<std::string>& altasList, bool isBinary,float mixTime) :isBinary(isBinary)
{

	Count = altasList.size();
	TextureLoader = new DefaultTextureLoader();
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
		atlas = new Atlas(altasList[0].data(), TextureLoader);
	}
	if (isBinary)
	{
		skeletonFile.sb = new SkeletonBinary(*atlas);
		skeletonData = skeletonFile.sb->readSkeletonDataFile(SkeletonPath);
	}
	else
	{
		skeletonFile.sj = new SkeletonJson(*atlas);
		skeletonData = skeletonFile.sj->readSkeletonDataFile(SkeletonPath);
	}
	animData = new AnimationStateData(*skeletonData);
	animData->setDefaultMix(mixTime);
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
	if (isBinary)
	{
		delete skeletonFile.sb;
	}
	else
	{
		delete skeletonFile.sj;
	}
	delete atlas;
	delete TextureLoader;
	delete skeletonData;
	delete animData;
}
