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
#include <spine/Array.h>
#include <spine/TextureRegion.h>
#include "GLArray.h"

using namespace spine;

struct RenderObject
{
	std::array<float, 6> src;
	std::array<float, 6> dst;
	std::string* path;
};


class CustomSkeleton:public spine::Skeleton
{
public:
	CustomSkeleton(SkeletonData* skeletonData);

	void UpdateWorldTransform();

	void SetToSetupPose();

	void SetSkin(const char* skinName);

	void SetSlotsToSetupPose();
	void setSlotsToSetupPose();

	void Update(float delta);


	std::vector<std::string*>& GetAnimationNames();

	std::vector<std::string*>& GetSkinNames();

	void SetScale(float x, float y);





	//GLArray* UpdataBuffer(int w, int h, float x, float y, bool pma);

	GLArray* OriginalBuffer();

	GLArraySetUp* RangeBuffer();

	//int GetVBOPreLength();

	//int GetIBOPreLength();

	~CustomSkeleton();
	
private:


	std::vector<std::string*> anims;

	std::vector<std::string*> skins;

	std::vector<RenderObject*> RenderObjects;

	static std::array<unsigned short, 6> QUAD_TRIANGLES;
};
