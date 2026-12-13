#include "CustomSkeleton.h"
#include "Chunk.h"
#include <spine//Physics.h>
#include <spine/Animation.h>
#include <spine/Vector.h>
#include <spine/Skin.h>
#include <spine/Atlas.h>
#include <spine/SlotData.h>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <cstring>
//#define Debug
std::array<unsigned short, 6> CustomSkeleton::QUAD_TRIANGLES ={ 0, 1, 2, 2, 3, 0 };

static void AppendBlendRanges(std::vector<int>& out, DataChunk* chunks, int count)
{
	int cursor = 0;
	for (int i = 0; i < count; i++)
	{
		DataChunk* data = chunks + i;
		int n = 0;
		if (data->type == Region) n = 6;
		else if (data->type == Mesh) n = (int)((MeshAttachment*)data->attachmentPtr)->getTriangles().size();
		else continue;
		if (n <= 0) continue;
		int blend = (int)(((Slot*)data->SlotPtr)->getData().getBlendMode());
		if (!out.empty() && out[out.size() - 1] == blend)
			out[out.size() - 2] += n;
		else
		{
			out.push_back(cursor);
			out.push_back(n);
			out.push_back(blend);
		}
		cursor += n;
	}
}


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
	updateWorldTransform(Physics_Update);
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
	
}

void CustomSkeleton::ComputeMeshVertices(Slot* slot, MeshAttachment* ma, Vector<float>& v, bool pma)
{
	int numVertices = ma->getWorldVerticesLength() / 2;
	if (v.size() < ma->getWorldVerticesLength())
	{
		v.clear();
		v.setSize(ma->getWorldVerticesLength(), 0);
	}
	ma->computeWorldVertices(*slot, 0, ma->getWorldVerticesLength(), v, 0, 8);
	float* vertices = v.buffer();

	auto alpha = this->getA() * slot->getA() * ma->getA();
	float multiplier = pma ? alpha : 1;

	float color_r = this->getR() * slot->getR() * ma->getR() * multiplier;
	float color_g = this->getG() * slot->getG() * ma->getG() * multiplier;
	float color_b = this->getB() * slot->getB() * ma->getB() * multiplier;
	float color_a = alpha;

	auto uvs = ma->getUVs();
	for (int i = 0, u = 0, v = 2; i < numVertices; i++)
	{
		vertices[v++] = color_r;
		vertices[v++] = color_g;
		vertices[v++] = color_b;
		vertices[v++] = color_a;
		vertices[v++] = uvs[u++];
		vertices[v++] = uvs[u++];
		v += 2;
	}
}
CustomSkeleton::~CustomSkeleton()
{
	for (auto s : anims) delete s;
	for (auto s : skins) delete s;
	for (auto ro : RenderObjects) delete ro;
}
void CustomSkeleton::ComputeRegionVertices(Slot* slot, RegionAttachment* ra, Vector<float>& v, bool pma)
{
	ra->computeWorldVertices(*slot, v, 0, 2 + 2 + 4);//改
	float* vertices = v.buffer();
	//计算颜色
	auto alpha = this->getA() * slot->getA() * ra->getA();
	float multiplier = pma ? alpha : 1;

	float color_r = this->getR() * slot->getR() * ra->getR() * multiplier;
	float color_g = this->getG() * slot->getG() * ra->getG() * multiplier;
	float color_b = this->getB() * slot->getB() * ra->getB() * multiplier;
	float color_a = alpha;
	float* uvs = ra->getUVsPtr();
	vertices[2] = color_r;
	vertices[3] = color_g;
	vertices[4] = color_b;
	vertices[5] = color_a;
	vertices[6] = uvs[0];
	vertices[7] = uvs[1];

	vertices[10] = color_r;
	vertices[11] = color_g;
	vertices[12] = color_b;
	vertices[13] = color_a;
	vertices[14] = uvs[2];
	vertices[15] = uvs[3];

	vertices[18] = color_r;
	vertices[19] = color_g;
	vertices[20] = color_b;
	vertices[21] = color_a;
	vertices[22] = uvs[4];
	vertices[23] = uvs[5];

	vertices[26] = color_r;
	vertices[27] = color_g;
	vertices[28] = color_b;
	vertices[29] = color_a;
	vertices[30] = uvs[6];
	vertices[31] = uvs[7];
	vertices = nullptr;
	uvs = nullptr;
}
std::vector<RenderObject*>& CustomSkeleton::GetRenderOrder(bool pma)
{
	Slot** drawOrder = (this->getDrawOrder()).buffer();
	int Size = (this->getDrawOrder()).size();
	auto v = new Vector<float>();
	unsigned short* triangles;
	v->setSize(32, 0);
	int indexRenderOrder = 0;
	for (int SlotIndex = 0; SlotIndex < Size; SlotIndex++)
	{
		Slot* slot = drawOrder[SlotIndex];
		AtlasRegion* region = NULL;
		int num = -1;
		Attachment* attachment = slot->getAttachment();
		if (!attachment)
		{
			continue;
		}
		if (attachment->getRTTI().isExactly(RegionAttachment::rtti))
		{
			RegionAttachment* ra = (RegionAttachment*)attachment;
			ComputeRegionVertices(slot, ra, *v, pma);
			num = 6;
			triangles = CustomSkeleton::QUAD_TRIANGLES.data();
			region = (AtlasRegion*)ra->getRegion();//改
		}
		else if (slot->getAttachment()->getRTTI().isExactly(MeshAttachment::rtti))
		{
			MeshAttachment* ma = (MeshAttachment*)attachment;
			ComputeMeshVertices(slot, ma, *v, pma);
			num = ma->getTriangles().size();
			triangles = ma->getTriangles().buffer();
			region = (AtlasRegion*)ma->getRegion();//改
		}
		else
		{
			continue;
		}

		if (region)
		{
			std::string* path = (std::string*)(region->page->texture);//改
			for (int i = 0; i < num; i += 3, indexRenderOrder++)
			{
				unsigned short t1 = triangles[i] * 8, t2 = triangles[i + 1] * 8, t3 = triangles[i + 2] * 8;

				float x0 = (*v)[t1], y0 = (*v)[t1 + 1], u0 = (*v)[t1 + 6], v0 = (*v)[t1 + 7];
				float x1 = (*v)[t2], y1 = (*v)[t2 + 1], u1 = (*v)[t2 + 6], v1 = (*v)[t2 + 7];
				float x2 = (*v)[t3], y2 = (*v)[t3 + 1], u2 = (*v)[t3 + 6], v2 = (*v)[t3 + 7];
				RenderObject* ro = nullptr;
				if (RenderObjects.size() <= indexRenderOrder)
				{
					RenderObjects.resize((int)(RenderObjects.size() * 1.1), nullptr);
				}
				if (RenderObjects[indexRenderOrder] == nullptr)
				{
					ro = new RenderObject();
					RenderObjects[indexRenderOrder] = ro;
				}
				else
				{
					ro = RenderObjects[indexRenderOrder];
				}

				//计算坐标
				(ro->src)[0] = x0;
				(ro->src)[1] = y0;
				(ro->src)[2] = x1;
				(ro->src)[3] = y1;
				(ro->src)[4] = x2;
				(ro->src)[5] = y2;

	
				(ro->dst)[0] = u0;
				(ro->dst)[1] = v0;
				(ro->dst)[2] = u1;
				(ro->dst)[3] = v1;
				(ro->dst)[4] = u2;
				(ro->dst)[5] = v2;
				ro->path = path;
			}
			path = nullptr;
		}
		attachment = nullptr;
		triangles = nullptr;
	}
	delete v;
	drawOrder = nullptr;
	return RenderObjects;
}
void CustomSkeleton::SetScale(float x = 1, float y = 1)
{
	setScaleX(x);
	setScaleY(y);
}

static void BuildMeshData42(CustomSkeleton& sk, std::vector<float>& vbo,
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
			std::string* texPath = (std::string*)(region->page->texture);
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
			AtlasRegion* region = nullptr;
			Sequence* seq = ra->getSequence();
			if (seq)
			{
				int frame = slot->getSequenceIndex();
				if (frame >= 0 && frame < (int)seq->getRegions().size())
					region = (AtlasRegion*)seq->getRegions()[frame];
			}
			if (!region) region = (AtlasRegion*)ra->getRegion();
			const int texIndex = texIndexOf(region);
			if (texIndex < 0) continue;
			const size_t vcount = 4;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			ra->computeWorldVertices(*slot, w, 0, 9);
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
			AtlasRegion* region = nullptr;
			Sequence* seq = ma->getSequence();
			if (seq)
			{
				int frame = slot->getSequenceIndex();
				if (frame >= 0 && frame < (int)seq->getRegions().size())
					region = (AtlasRegion*)seq->getRegions()[frame];
			}
			if (!region) region = (AtlasRegion*)ma->getRegion();
			const int texIndex = texIndexOf(region);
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
	BuildMeshData42(*this, vbo, ibo, names, blendRanges, nullptr);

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
	BuildMeshData42(*this, vbo, ibo, names, blendRanges, bounds);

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
