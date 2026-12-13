#pragma once
#include <spine/Skeleton.h>
#include <spine/SkeletonData.h>
#include <vector>
#include <string>
#include <array>
#include <spine/Slot.h>
#include <spine/Attachment.h>
#include <spine/MeshAttachment.h>
#include <spine/RegionAttachment.h>
#include "GLArray.h"



struct RenderObject
{
	std::array<float, 6> src;
	std::array<float, 6> dst;
	std::string* path;
};


class CustomSkeleton//不继承Skeleton
{
public:
	CustomSkeleton(SkeletonData* skeleton);

	void UpdateWorldTransform();

	void SetToSetupPose();

	void SetSkin(const char* skinName);

	void Update(float delta);

	void SetSlotsToSetupPose();


	std::vector<std::string*>& GetAnimationNames();

	std::vector<std::string*>& GetSkinNames();

	void SetScale(float x, float y);





	//GLArray* UpdataBuffer(int w, int h, float x, float y, bool pma);

	GLArray* OriginalBuffer();

	GLArraySetUp* RangeBuffer();


	//int GetVBOPreLength();

	//int GetIBOPreLength();

	~CustomSkeleton();
	Skeleton* super;//方便返回直接用
private:
	


	std::vector<std::string*> anims;

	std::vector<std::string*> skins;

	std::vector<RenderObject*> RenderObjects;

	static std::array<unsigned short, 6> QUAD_TRIANGLES;
};
