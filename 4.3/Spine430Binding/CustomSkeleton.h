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

	std::vector<RenderObject*>& GetRenderOrder(bool pma);

	std::vector<std::string*>& GetAnimationNames();

	std::vector<std::string*>& GetSkinNames();

	void SetScale(float x, float y);

	//std::vector<RenderObject*>& GetRenderOrder_Mapping_OpenGL(float x, float y,bool pma);

	//std::vector<RenderObject*>& GetRenderOrder_MappingALL_OpenGL(int w, int h,float x, float y,bool pma);

	//std::vector<RenderObject*>& GetRenderOrderMatrix(int w, int h,bool pma);

	//std::vector<RenderObject*>& GetRenderOrderOriginal(bool pma);

	//GLArray* UpdataBuffer(int w, int h, float x, float y, bool pma);

	GLArray* OriginalBuffer();

	GLArraySetUp* RangeBuffer();

	//int GetVBOPreLength();

	//int GetIBOPreLength();

	~CustomSkeleton();
	
private:
	void ComputeRegionVertices(Slot* slot, RegionAttachment* ra, Array<float>& v, bool pma = false);//pma=false

	void ComputeMeshVertices(Slot* slot, MeshAttachment* ma, Array<float>& v, bool pma = false);//pma=false

	std::vector<std::string*> anims;

	std::vector<std::string*> skins;

	std::vector<RenderObject*> RenderObjects;

	static std::array<unsigned short, 6> QUAD_TRIANGLES;
};
