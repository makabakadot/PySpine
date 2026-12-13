#include "CustomSkeleton.h"
#include "Chunk.h"
#include <spine/Animation.h>
#include <spine/Vector.h>
#include <spine/Skin.h>
#include <spine/Atlas.h>
#include <spine/SlotData.h>      // getBlendMode()（按槽位混合模式分批要用到完整定义）
#include <array>
#include <cmath>
#include <limits>
#include <cstring>
#include <iostream>
#include <cstdio>
//#define Debug
std::array<unsigned short, 6> CustomSkeleton::QUAD_TRIANGLES ={ 0, 1, 2, 2, 3, 0 };

CustomSkeleton::CustomSkeleton(SkeletonData* skeletonData):Skeleton(skeletonData)
{
	auto data = getData();
	auto animations = &(data->getAnimations());
	anims.resize(animations->size(), nullptr);
	for (int i = 0; i < animations->size(); i++)
	{
		auto ani = (*animations)[i]->getName();
		anims[i] = new std::string(ani.buffer());
	}
	auto skinList= &(data->getSkins());
	skins.resize(skinList->size(), nullptr);
	for (int i = 0; i < skinList->size(); i++)
	{
		auto skin = (*skinList)[i]->getName();
		skins[i] = new std::string(skin.buffer());
	}
}

void CustomSkeleton::UpdateWorldTransform()
{
	updateWorldTransform();
}

void CustomSkeleton::SetToSetupPose()
{
	setToSetupPose();
}

void CustomSkeleton::SetSkin(const char* skinName)
{
	setSkin(spine::String(skinName));
}

void CustomSkeleton::Update(float delta)
{
	update(delta);
}

CustomSkeleton::~CustomSkeleton()
{
	for (auto s : anims) delete s;
	for (auto s : skins) delete s;
	for (auto ro : RenderObjects) delete ro;
}
void CustomSkeleton::SetScale(float x = 1, float y = 1)
{
	setScaleX(x);
	setScaleY(y);
}

// ============================================================================
// 单遍构建 VBO/IBO（原实现是「先统计 vLen/iboLen，再按 OffsetVboCount 写」，
// 两遍一旦对"每个 slot 占多少"判断不一致就会**越界写** → 堆被踩坏 →
// 在 getInitBuffer()/RangeBuffer() 里以原生 0xC0000005 崩掉，且 try/except 拦不住。
// 见同目录 `预备修正.md`。这里改成一遍用 vector 累积，拼完再拷进 GLArray。
//
// 顺带做两件事：
//   · 空 region / 空 page 直接跳过（原来会解引用空指针）；
//   · 记录 blendRanges（每段的 ibo 起始/个数/混合模式），供渲染端分批设置 GL 混合。
// ============================================================================
static void BuildMeshData38(CustomSkeleton& sk, std::vector<float>& vbo,
                            std::vector<int>& ibo, std::vector<std::string*>& names,
                            std::vector<int>& blendRanges, float* bounds)
{
	vbo.clear();
	ibo.clear();
	names.clear();
	blendRanges.clear();
	float minX = std::numeric_limits<float>::max();
	float maxX = std::numeric_limits<float>::lowest();
	float minY = std::numeric_limits<float>::max();
	float maxY = std::numeric_limits<float>::lowest();

	Slot** drawOrder = sk.getDrawOrder().buffer();
	const int slotCount = (int)sk.getDrawOrder().size();
	for (int slotIndex = 0; slotIndex < slotCount; slotIndex++)
	{
		Slot* slot = drawOrder[slotIndex];
		if (slot == nullptr) continue;
		Attachment* attachment = slot->getAttachment();
		if (!attachment) continue;
		const bool isRegion = attachment->getRTTI().isExactly(RegionAttachment::rtti);
		const bool isMesh = attachment->getRTTI().isExactly(MeshAttachment::rtti);
		if (!isRegion && !isMesh) continue;

		// 3.8 里只有 RegionAttachment / MeshAttachment 各自有 getRendererObject()，
		// 基类 Attachment 没有 → 这里只准备一个取纹理索引的 lambda，各分支再调用。
		auto texIndexOf = [&names](AtlasRegion* region) -> int {
			if (region == nullptr || region->page == nullptr) return -1;
			std::string* texPath = (std::string*)(region->page->getRendererObject());
			if (texPath == nullptr) return -1;
			for (int i = 0; i < (int)names.size(); i++)
				if ((*names[i]) == (*texPath)) return i;
			names.push_back(new std::string(*texPath));
			return (int)names.size() - 1;
		};
		const int QUAD[6] = { 0, 1, 2, 2, 3, 0 };

		const int iboStart = (int)ibo.size();
		const size_t baseVertex = vbo.size() / 9;

		if (isRegion)
		{
			RegionAttachment* ra = (RegionAttachment*)attachment;
			const int texIndex = texIndexOf((AtlasRegion*)(ra->getRendererObject()));
			if (texIndex < 0) continue;
			const size_t vcount = 4;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			ra->computeWorldVertices(slot->getBone(), w, 0, 9);
			float* uv = ra->getUVsPtr();
			const float rr = sk.getR() * slot->getR() * ra->getR();
			const float gg = sk.getG() * slot->getG() * ra->getG();
			const float bb = sk.getB() * slot->getB() * ra->getB();
			const float aa = sk.getA() * slot->getA() * ra->getA();
			for (size_t v = 0; v < vcount; v++)
			{
				w[v * 9 + 2] = uv[v * 2 + 0];
				w[v * 9 + 3] = uv[v * 2 + 1];
				w[v * 9 + 4] = (float)texIndex;
				w[v * 9 + 5] = rr;
				w[v * 9 + 6] = gg;
				w[v * 9 + 7] = bb;
				w[v * 9 + 8] = aa;
			}
			for (int t = 0; t < 6; t++)
				ibo.push_back((int)baseVertex + (int)QUAD[t]);
			for (size_t v = 0; v < vcount; v++)
			{
				const float x = w[v * 9], y = w[v * 9 + 1];
				if (x < minX) minX = x;
				if (x > maxX) maxX = x;
				if (y < minY) minY = y;
				if (y > maxY) maxY = y;
			}
		}
		else
		{
			MeshAttachment* ma = (MeshAttachment*)attachment;
			const int texIndex = texIndexOf((AtlasRegion*)(ma->getRendererObject()));
			if (texIndex < 0) continue;
			const size_t wvl = ma->getWorldVerticesLength();
			const size_t vcount = wvl >> 1;
			if (vcount == 0) continue;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			ma->computeWorldVertices(*slot, 0, wvl, w, 0, 9);
			float* uv = ma->getUVs().buffer();
			const size_t uvCount = ma->getUVs().size();
			const float rr = sk.getR() * slot->getR() * ma->getR();
			const float gg = sk.getG() * slot->getG() * ma->getG();
			const float bb = sk.getB() * slot->getB() * ma->getB();
			const float aa = sk.getA() * slot->getA() * ma->getA();
			for (size_t v = 0; v < vcount; v++)
			{
				if (uvCount >= (v + 1) * 2)
				{
					w[v * 9 + 2] = uv[v * 2 + 0];
					w[v * 9 + 3] = uv[v * 2 + 1];
				}
				else
				{
					w[v * 9 + 2] = 0;
					w[v * 9 + 3] = 0;
				}
				w[v * 9 + 4] = (float)texIndex;
				w[v * 9 + 5] = rr;
				w[v * 9 + 6] = gg;
				w[v * 9 + 7] = bb;
				w[v * 9 + 8] = aa;
			}
			const size_t triCount = ma->getTriangles().size();
			unsigned short* tri = ma->getTriangles().buffer();
			for (size_t t = 0; t < triCount; t++)
			{
				int idx = (int)baseVertex + (int)tri[t];
				if (idx < (int)vbo.size() / 9) ibo.push_back(idx);
			}
			for (size_t v = 0; v < vcount; v++)
			{
				const float x = w[v * 9], y = w[v * 9 + 1];
				if (x < minX) minX = x;
				if (x > maxX) maxX = x;
				if (y < minY) minY = y;
				if (y > maxY) maxY = y;
			}
		}

		// 本槽位的 ibo 区间 + 混合模式（0=normal 1=additive 2=multiply 3=screen）
		const int iboCount = (int)ibo.size() - iboStart;
		if (iboCount > 0)
		{
			const int blendId = (int)slot->getData().getBlendMode();
			if (!blendRanges.empty() && blendRanges[blendRanges.size() - 1] == blendId)
			{
				blendRanges[blendRanges.size() - 2] += iboCount;
			}
			else
			{
				blendRanges.push_back(iboStart);
				blendRanges.push_back(iboCount);
				blendRanges.push_back(blendId);
			}
		}
	}
	drawOrder = nullptr;
	if (bounds)
	{
		if (vbo.empty()) { bounds[0] = -512; bounds[1] = 512; bounds[2] = -512; bounds[3] = 512; }
		else { bounds[0] = minX; bounds[1] = maxX; bounds[2] = minY; bounds[3] = maxY; }
	}
}

GLArray* CustomSkeleton::OriginalBuffer()
{
	std::vector<float> vbo;
	std::vector<int> ibo;
	std::vector<std::string*> names;
	std::vector<int> blendRanges;
	BuildMeshData38(*this, vbo, ibo, names, blendRanges, nullptr);

	GLArray* gl_Array = new GLArray();
	gl_Array->Names = names;
	gl_Array->buffer_size = (int)vbo.size();
	gl_Array->buffer = new float[vbo.size() ? vbo.size() : 1];
	if (!vbo.empty()) memcpy(gl_Array->buffer, vbo.data(), vbo.size() * sizeof(float));
	gl_Array->ibo = new iboBuffer();
	gl_Array->ibo->size = (int)ibo.size();
	gl_Array->ibo->ibo_data = new int[ibo.size() ? ibo.size() : 1];
	if (!ibo.empty()) memcpy(gl_Array->ibo->ibo_data, ibo.data(), ibo.size() * sizeof(int));
	gl_Array->blendRanges = blendRanges;
	return gl_Array;
}

GLArraySetUp* CustomSkeleton::RangeBuffer()
{
	std::vector<float> vbo;
	std::vector<int> ibo;
	std::vector<std::string*> names;
	std::vector<int> blendRanges;
	float bounds[4];
	BuildMeshData38(*this, vbo, ibo, names, blendRanges, bounds);

	GLArraySetUp* gl_Array = new GLArraySetUp();
	gl_Array->Names = names;
	gl_Array->buffer_size = (int)vbo.size();
	gl_Array->buffer = new float[vbo.size() ? vbo.size() : 1];
	if (!vbo.empty()) memcpy(gl_Array->buffer, vbo.data(), vbo.size() * sizeof(float));
	gl_Array->ibo = new iboBuffer();
	gl_Array->ibo->size = (int)ibo.size();
	gl_Array->ibo->ibo_data = new int[ibo.size() ? ibo.size() : 1];
	if (!ibo.empty()) memcpy(gl_Array->ibo->ibo_data, ibo.data(), ibo.size() * sizeof(int));
	gl_Array->blendRanges = blendRanges;
	gl_Array->minX = bounds[0];
	gl_Array->maxX = bounds[1];
	gl_Array->minY = bounds[2];
	gl_Array->maxY = bounds[3];
	return gl_Array;
}

std::vector<std::string*>& CustomSkeleton::GetAnimationNames()
{
	return anims;
}

std::vector<std::string*>& CustomSkeleton::GetSkinNames()
{
	return skins;
}

