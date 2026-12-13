#include "CustomSkeleton.h"
#include "Chunk.h"
#include <spine/Physics.h>
#include <spine/Animation.h>
#include <spine/Array.h>
#include <spine/Skin.h>
#include <spine/Atlas.h>
#include <spine/SlotData.h>
#include <spine/Sequence.h>
#include <spine/SlotPose.h>
#include <spine/Bone.h>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <cstring>

std::array<unsigned short, 6> CustomSkeleton::QUAD_TRIANGLES = {0, 1, 2, 2, 3, 0};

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


static spine::TextureRegion *resolve_region(spine::Sequence &seq, spine::Slot *slot)
{
	int idx = seq.resolveIndex(slot->getAppliedPose());
	return seq.getRegion(idx);
}

static std::string *region_path(spine::TextureRegion *region)
{
	if (!region) return nullptr;
	spine::AtlasRegion *ar = region->getRTTI().instanceOf(spine::AtlasRegion::rtti) ? static_cast<spine::AtlasRegion *>(region) : nullptr;
	if (!ar || !ar->getPage()) return nullptr;
	return (std::string *)(ar->getPage()->texture);
}

CustomSkeleton::CustomSkeleton(SkeletonData *skeletonData) : Skeleton(*skeletonData)
{
	// 4.3 默认 yDown=true，与 4.2 及渲染管线不一致，统一为 false
	Bone::setYDown(false);
	auto &data = getData();
	auto &animations = data.getAnimations();
	anims.resize(animations.size(), nullptr);
	for (int i = 0; i < (int)animations.size(); i++)
	{
		auto ani = animations[i]->getName();
		anims[i] = new std::string(ani.buffer());
	}
	auto &skinList = data.getSkins();
	skins.resize(skinList.size(), nullptr);
	for (int i = 0; i < (int)skinList.size(); i++)
	{
		auto skin = skinList[i]->getName();
		skins[i] = new std::string(skin.buffer());
	}
}

void CustomSkeleton::UpdateWorldTransform()
{
	updateWorldTransform(Physics_Update);
}

void CustomSkeleton::SetToSetupPose()
{
	setupPose();
}

void CustomSkeleton::SetSlotsToSetupPose()
{
	setupPoseSlots();
}

void CustomSkeleton::setSlotsToSetupPose()
{
	setupPoseSlots();
}

void CustomSkeleton::SetSkin(const char *skinName)
{
	setSkin(spine::String(skinName));
}

void CustomSkeleton::Update(float delta)
{
}

void CustomSkeleton::ComputeMeshVertices(Slot *slot, MeshAttachment *ma, Array<float> &v, bool pma)
{
	int numVertices = ma->getWorldVerticesLength() / 2;
	if (v.size() < ma->getWorldVerticesLength())
	{
		v.clear();
		v.setSize(ma->getWorldVerticesLength(), 0);
	}
	ma->computeWorldVertices(*this, *slot, 0, ma->getWorldVerticesLength(), v, 0, 8);
	float *vertices = v.buffer();

	auto &sc = getColor();
	auto &slotc = slot->getAppliedPose().getColor();
	auto &mc = ma->getColor();
	float alpha = sc.a * slotc.a * mc.a;
	float multiplier = pma ? alpha : 1;

	float color_r = sc.r * slotc.r * mc.r * multiplier;
	float color_g = sc.g * slotc.g * mc.g * multiplier;
	float color_b = sc.b * slotc.b * mc.b * multiplier;
	float color_a = alpha;

	// 将 regionUVs（相对区域 0~1）换算为图集 UV
	auto &seq = ma->getSequence();
	spine::TextureRegion *region = resolve_region(seq, slot);
	if (!region)
	{
		return;
	}
	Array<float> &regionUVs = ma->getRegionUVs();
	Array<float> uvs;
	uvs.setSize(regionUVs.size(), 0);
	MeshAttachment::computeUVs(region, regionUVs, uvs);

	for (int i = 0, u = 0, wi = 2; i < numVertices; i++)
	{
		vertices[wi++] = color_r;
		vertices[wi++] = color_g;
		vertices[wi++] = color_b;
		vertices[wi++] = color_a;
		vertices[wi++] = uvs[u++];
		vertices[wi++] = uvs[u++];
		wi += 2;
	}
}

CustomSkeleton::~CustomSkeleton()
{
	for (auto s : anims) delete s;
	for (auto s : skins) delete s;
	for (auto ro : RenderObjects) delete ro;
}

void CustomSkeleton::ComputeRegionVertices(Slot *slot, RegionAttachment *ra, Array<float> &v, bool pma)
{
	auto &seq = ra->getSequence();
	spine::TextureRegion *region = resolve_region(seq, slot);
	if (!region)
	{
		return;
	}
	int idx = seq.resolveIndex(slot->getAppliedPose());
	Array<float> &offsets = seq.getOffsets(idx);
	Array<float> &uvs = seq.getUVs(idx);
	ra->computeWorldVertices(*slot, offsets.buffer(), v.buffer(), 0, 8);

	float *vertices = v.buffer();
	auto &sc = getColor();
	auto &slotc = slot->getAppliedPose().getColor();
	auto &rc = ra->getColor();
	float alpha = sc.a * slotc.a * rc.a;
	float multiplier = pma ? alpha : 1;
	float color_r = sc.r * slotc.r * rc.r * multiplier;
	float color_g = sc.g * slotc.g * rc.g * multiplier;
	float color_b = sc.b * slotc.b * rc.b * multiplier;
	float color_a = alpha;

	for (int i = 0; i < 4; i++)
	{
		float *p = vertices + i * 8;
		p[2] = color_r;
		p[3] = color_g;
		p[4] = color_b;
		p[5] = color_a;
		p[6] = uvs[i * 2];
		p[7] = uvs[i * 2 + 1];
	}
}

std::vector<RenderObject *> &CustomSkeleton::GetRenderOrder(bool pma)
{
	Array<Slot *> &drawOrder = getDrawOrder().getAppliedPose();
	Slot **slots = drawOrder.buffer();
	int Size = (int)drawOrder.size();
	auto v = new Array<float>();
	unsigned short *triangles;
	v->setSize(32, 0);
	int indexRenderOrder = 0;
	for (int SlotIndex = 0; SlotIndex < Size; SlotIndex++)
	{
		Slot *slot = slots[SlotIndex];
		Attachment *attachment = slot->getAppliedPose().getAttachment();
		if (!attachment)
		{
			continue;
		}
		int num = -1;
		std::string *path = nullptr;
		if (attachment->getRTTI().isExactly(RegionAttachment::rtti))
		{
			RegionAttachment *ra = (RegionAttachment *)attachment;
			ComputeRegionVertices(slot, ra, *v, pma);
			num = 6;
			triangles = CustomSkeleton::QUAD_TRIANGLES.data();
			path = region_path(resolve_region(ra->getSequence(), slot));
		}
		else if (attachment->getRTTI().isExactly(MeshAttachment::rtti))
		{
			MeshAttachment *ma = (MeshAttachment *)attachment;
			ComputeMeshVertices(slot, ma, *v, pma);
			num = (int)ma->getTriangles().size();
			triangles = ma->getTriangles().buffer();
			path = region_path(resolve_region(ma->getSequence(), slot));
		}
		else
		{
			continue;
		}

		if (path)
		{
			for (int i = 0; i < num; i += 3, indexRenderOrder++)
			{
				unsigned short t1 = triangles[i] * 8, t2 = triangles[i + 1] * 8, t3 = triangles[i + 2] * 8;
				float x0 = (*v)[t1], y0 = (*v)[t1 + 1], u0 = (*v)[t1 + 6], v0 = (*v)[t1 + 7];
				float x1 = (*v)[t2], y1 = (*v)[t2 + 1], u1 = (*v)[t2 + 6], v1 = (*v)[t2 + 7];
				float x2 = (*v)[t3], y2 = (*v)[t3 + 1], u2 = (*v)[t3 + 6], v2 = (*v)[t3 + 7];
				RenderObject *ro = nullptr;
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
		}
	}
	delete v;
	return RenderObjects;
}

void CustomSkeleton::SetScale(float x, float y)
{
	setScale(x, y);
}

static void fillRegionChunk(DataChunk *data, CustomSkeleton *sk, Slot *slot, RegionAttachment *ra, GLArray *gl_Array,
							Sequence *seq_out = nullptr)
{
	auto &seq = ra->getSequence();
	spine::TextureRegion *region = resolve_region(seq, slot);
	if (!region)
	{
		data->type = None;
		return;
	}
	auto &sc = sk->getColor();
	auto &slotc = slot->getAppliedPose().getColor();
	auto &rc = ra->getColor();
	data->R = sc.r * slotc.r * rc.r;
	data->G = sc.g * slotc.g * rc.g;
	data->B = sc.b * slotc.b * rc.b;
	data->A = sc.a * slotc.a * rc.a;
	std::string *path = region_path(region);
	if (!path)
	{
		data->type = None;
		return;
	}
	gl_Array->IndexName(path, &(data->IndexTexture));
}

static void fillMeshChunk(DataChunk *data, CustomSkeleton *sk, Slot *slot, MeshAttachment *ma, GLArray *gl_Array)
{
	auto &seq = ma->getSequence();
	spine::TextureRegion *region = resolve_region(seq, slot);
	if (!region)
	{
		data->type = None;
		return;
	}
	auto &sc = sk->getColor();
	auto &slotc = slot->getAppliedPose().getColor();
	auto &mc = ma->getColor();
	data->R = sc.r * slotc.r * mc.r;
	data->G = sc.g * slotc.g * mc.g;
	data->B = sc.b * slotc.b * mc.b;
	data->A = sc.a * slotc.a * mc.a;
	std::string *path = region_path(region);
	if (!path)
	{
		data->type = None;
		return;
	}
	gl_Array->IndexName(path, &(data->IndexTexture));
}


static void BuildMeshData43(CustomSkeleton& sk, std::vector<float>& vbo,
                            std::vector<int>& ibo, std::vector<std::string*>& names,
                            std::vector<int>& blendRanges, float* bounds)
{
	vbo.clear(); ibo.clear(); names.clear(); blendRanges.clear();
	float minX = std::numeric_limits<float>::max();
	float maxX = std::numeric_limits<float>::lowest();
	float minY = std::numeric_limits<float>::max();
	float maxY = std::numeric_limits<float>::lowest();
	const int QUAD[6] = { 0, 1, 2, 2, 3, 0 };

	Array<Slot*>& drawOrderArr = sk.getDrawOrder().getAppliedPose();
	Slot** drawOrder = drawOrderArr.buffer();
	const int slotCount = (int)drawOrderArr.size();
	for (int slotIndex = 0; slotIndex < slotCount; slotIndex++)
	{
		Slot* slot = drawOrder[slotIndex];
		if (!slot) continue;
		Attachment* attachment = slot->getAppliedPose().getAttachment();
		if (!attachment) continue;
		const bool isRegion = attachment->getRTTI().isExactly(RegionAttachment::rtti);
		const bool isMesh = attachment->getRTTI().isExactly(MeshAttachment::rtti);
		if (!isRegion && !isMesh) continue;

		const int iboStart = (int)ibo.size();
		const size_t baseVertex = vbo.size() / 9;
		auto& sc = sk.getColor();
		auto& slotc = slot->getAppliedPose().getColor();
		std::string* texPath = nullptr;
		const float rr0 = sc.r * slotc.r;
		const float gg0 = sc.g * slotc.g;
		const float bb0 = sc.b * slotc.b;
		const float aa0 = sc.a * slotc.a;

		if (isRegion)
		{
			RegionAttachment* ra = (RegionAttachment*)attachment;
			auto& seq = ra->getSequence();
			int idx = seq.resolveIndex(slot->getAppliedPose());
			Array<float>& offsets = seq.getOffsets(idx);
			Array<float>& uvs = seq.getUVs(idx);
			spine::TextureRegion* region = seq.getRegion(idx);
			texPath = region_path(region);
			if (!texPath) continue;
			const size_t vcount = 4;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			ra->computeWorldVertices(*slot, offsets.buffer(), w, 0, 9);
			auto& rc = ra->getColor();
			for (size_t v = 0; v < vcount; v++)
			{
				w[v * 9 + 2] = uvs[v * 2 + 0];
				w[v * 9 + 3] = uvs[v * 2 + 1];
				w[v * 9 + 4] = 0;
				w[v * 9 + 5] = rr0 * rc.r;
				w[v * 9 + 6] = gg0 * rc.g;
				w[v * 9 + 7] = bb0 * rc.b;
				w[v * 9 + 8] = aa0 * rc.a;
			}
			for (int t = 0; t < 6; t++) ibo.push_back((int)baseVertex + QUAD[t]);
			for (size_t v = 0; v < vcount; v++)
			{
				float x = w[v * 9], y = w[v * 9 + 1];
				if (x < minX) minX = x; if (x > maxX) maxX = x;
				if (y < minY) minY = y; if (y > maxY) maxY = y;
			}
		}
		else
		{
			MeshAttachment* ma = (MeshAttachment*)attachment;
			auto& seq = ma->getSequence();
			int idx = seq.resolveIndex(slot->getAppliedPose());
			spine::TextureRegion* region = seq.getRegion(idx);
			texPath = region_path(region);
			if (!texPath) continue;
			const size_t wvl = ma->getWorldVerticesLength();
			const size_t vcount = wvl >> 1;
			if (vcount == 0) continue;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			ma->computeWorldVertices(sk, *slot, 0, wvl, w, 0, 9);
			Array<float>& regionUVs = ma->getRegionUVs();
			Array<float> uvs;
			uvs.setSize(regionUVs.size(), 0);
			MeshAttachment::computeUVs(region, regionUVs, uvs);
			auto& mc = ma->getColor();
			for (size_t v = 0; v < vcount; v++)
			{
				if (uvs.size() >= (v + 1) * 2)
				{
					w[v * 9 + 2] = uvs[v * 2 + 0];
					w[v * 9 + 3] = uvs[v * 2 + 1];
				}
				else { w[v * 9 + 2] = 0; w[v * 9 + 3] = 0; }
				w[v * 9 + 4] = 0;
				w[v * 9 + 5] = rr0 * mc.r;
				w[v * 9 + 6] = gg0 * mc.g;
				w[v * 9 + 7] = bb0 * mc.b;
				w[v * 9 + 8] = aa0 * mc.a;
			}
			unsigned short* tri = ma->getTriangles().buffer();
			for (size_t t = 0; t < ma->getTriangles().size(); t++)
			{
				int idx2 = (int)baseVertex + (int)tri[t];
				if (idx2 < (int)(vbo.size() / 9)) ibo.push_back(idx2);
			}
			for (size_t v = 0; v < vcount; v++)
			{
				float x = w[v * 9], y = w[v * 9 + 1];
				if (x < minX) minX = x; if (x > maxX) maxX = x;
				if (y < minY) minY = y; if (y > maxY) maxY = y;
			}
		}

		// texture index from name (or append)
		int texIndex = -1;
		for (int i = 0; i < (int)names.size(); i++)
			if ((*names[i]) == (*texPath)) { texIndex = i; break; }
		if (texIndex < 0) { names.push_back(new std::string(*texPath)); texIndex = (int)names.size() - 1; }
		for (size_t v = baseVertex; v < vbo.size() / 9; v++) vbo[v * 9 + 4] = (float)texIndex;

		const int iboCount = (int)ibo.size() - iboStart;
		if (iboCount > 0)
		{
			int blendId = (int)slot->getData().getBlendMode();
			if (!blendRanges.empty() && blendRanges[blendRanges.size() - 1] == blendId)
				blendRanges[blendRanges.size() - 2] += iboCount;
			else { blendRanges.push_back(iboStart); blendRanges.push_back(iboCount); blendRanges.push_back(blendId); }
		}
	}
	if (bounds)
	{
		if (vbo.empty()) { bounds[0] = -512; bounds[1] = 512; bounds[2] = -512; bounds[3] = 512; }
		else { bounds[0] = minX; bounds[1] = maxX; bounds[2] = minY; bounds[3] = maxY; }
	}
}

GLArray* CustomSkeleton::OriginalBuffer()
{
	std::vector<float> vbo; std::vector<int> ibo; std::vector<std::string*> names; std::vector<int> blendRanges;
	BuildMeshData43(*this, vbo, ibo, names, blendRanges, nullptr);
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
	std::vector<float> vbo; std::vector<int> ibo; std::vector<std::string*> names; std::vector<int> blendRanges;
	float bounds[4];
	BuildMeshData43(*this, vbo, ibo, names, blendRanges, bounds);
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
	gl_Array->minX = bounds[0]; gl_Array->maxX = bounds[1]; gl_Array->minY = bounds[2]; gl_Array->maxY = bounds[3];
	return gl_Array;
}

std::vector<std::string *> &CustomSkeleton::GetAnimationNames()
{
	return anims;
}

std::vector<std::string *> &CustomSkeleton::GetSkinNames()
{
	return skins;
}