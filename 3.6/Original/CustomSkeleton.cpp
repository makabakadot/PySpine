#include "CustomSkeleton.h"
#include "Chunk.h"
#include <spine/Animation.h>
#include <spine/Skin.h>
#include <spine/Atlas.h>
#include <spine/RegionAttachment.h>
#include <spine/MeshAttachment.h>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <cstring>

std::array<unsigned short, 6> CustomSkeleton::QUAD_TRIANGLES = { 0, 1, 2, 2, 3, 0 };

static void AppendBlendRanges(std::vector<int>& out, DataChunk* chunks, int count)
{
	int cursor = 0;
	for (int i = 0; i < count; i++)
	{
		DataChunk* data = chunks + i;
		int n = 0;
		if (data->type == Region) n = 6;
		else if (data->type == Mesh) n = (int)((spMeshAttachment*)data->attachmentPtr)->trianglesCount;
		else continue;
		if (n <= 0) continue;
		int blend = (int)((spSlot*)data->SlotPtr)->data->blendMode;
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


CustomSkeleton::CustomSkeleton(SkeletonData* skeletonData)
{
    super = spSkeleton_create(skeletonData);
    auto data = super->data;
    auto animations =data->animations;
    anims.resize(data->animationsCount, nullptr);
    for (int i = 0; i < data->animationsCount; i++)
    {
        auto ani = animations[i]->name;
        anims[i] = new std::string(ani);
    }
    auto skinList = data->skins;
    skins.resize(data->skinsCount, nullptr);
    for (int i = 0; i < data->skinsCount; i++)
    {
        auto skin = skinList[i]->name;
        skins[i] = new std::string(skin);
    }
}

CustomSkeleton::~CustomSkeleton()
{
    for (auto s : anims) delete s;
    for (auto s : skins) delete s;
    for (auto ro : RenderObjects) delete ro;
    spSkeleton_dispose(super);

}

void CustomSkeleton::UpdateWorldTransform()
{
    spSkeleton_updateWorldTransform(super);
}

void CustomSkeleton::SetToSetupPose()
{
    spSkeleton_setToSetupPose(super);
}

void CustomSkeleton::SetSkin(const char* skinName)
{
    spSkeleton_setSkinByName(super, skinName);
}

void CustomSkeleton::Update(float delta)
{
    spSkeleton_update(super, delta);
}

void CustomSkeleton::SetSlotsToSetupPose()
{
    spSkeleton_setSlotsToSetupPose(super);
}

void CustomSkeleton::SetScale(float x, float y)
{
   
}

void CustomSkeleton::ComputeMeshVertices(spSlot* slot, spMeshAttachment* ma, std::vector<float>& v, bool pma)
{
    int numVertices = ma->super.worldVerticesLength / 2;
    if (v.size() < ma->super.worldVerticesLength)
    {
        v.resize(ma->super.worldVerticesLength*4, 0);
    }
    spVertexAttachment_computeWorldVertices((spVertexAttachment*)ma, slot, 0, ma->super.worldVerticesLength, v.data(), 0, 8);
    float* vertices = v.data();
    float alpha = this->super->color.a * slot->color.a * ma->color.a;
    float multiplier = pma ? alpha : 1.0f;
    float color_r = this->super->color.r * slot->color.r * ma->color.r * multiplier;
    float color_g = this->super->color.g * slot->color.g * ma->color.g * multiplier;
    float color_b = this->super->color.b * slot->color.b * ma->color.b * multiplier;
    float color_a = alpha;

    float* uvs = ma->uvs;
    for (int i = 0, u = 0, vIdx = 2; i < numVertices; ++i)
    {
        vertices[vIdx++] = color_r;
        vertices[vIdx++] = color_g;
        vertices[vIdx++] = color_b;
        vertices[vIdx++] = color_a;
        vertices[vIdx++] = uvs[u++];
        vertices[vIdx++] = uvs[u++];
        vIdx += 2;
    }
}

void CustomSkeleton::ComputeRegionVertices(spSlot* slot, spRegionAttachment* ra, std::vector<float>& v, bool pma)
{
    v.assign(32, 0);
    spRegionAttachment_computeWorldVertices(ra, slot->bone, v.data(), 0, 8);
    float* vertices = v.data();
    float alpha = this->super->color.a * slot->color.a * ra->color.a;
    float multiplier = pma ? alpha : 1.0f;
    float color_r = this->super->color.r * slot->color.r * ra->color.r * multiplier;
    float color_g = this->super->color.g * slot->color.g * ra->color.g * multiplier;
    float color_b = this->super->color.b * slot->color.b * ra->color.b * multiplier;
    float color_a = alpha;

    float* uvs = ra->uvs;
    for (int i = 0; i < 4; ++i)
    {
        vertices[i * 8 + 2] = color_r;
        vertices[i * 8 + 3] = color_g;
        vertices[i * 8 + 4] = color_b;
        vertices[i * 8 + 5] = color_a;
        vertices[i * 8 + 6] = uvs[i * 2];
        vertices[i * 8 + 7] = uvs[i * 2 + 1];
    }
}

std::vector<RenderObject*>& CustomSkeleton::GetRenderOrder(bool pma)
{
    spSlot** drawOrder = this->super->drawOrder;
    int Size = this->super->slotsCount;
    std::vector<float> v;
    v.reserve(32);
    unsigned short* triangles = nullptr;
    int indexRenderOrder = 0;

    for (int SlotIndex = 0; SlotIndex < Size; SlotIndex++)
    {
        spSlot* slot = drawOrder[SlotIndex];
        spAttachment* attachment = slot->attachment;
        if (!attachment) continue;

        spAtlasRegion* region = nullptr;
        int numTriangles = 0;

        if (attachment->type == SP_ATTACHMENT_REGION)
        {
            spRegionAttachment* ra = (spRegionAttachment*)attachment;
            ComputeRegionVertices(slot, ra, v, pma);
            numTriangles = 2;
            triangles = QUAD_TRIANGLES.data();
            region = (spAtlasRegion*)ra->rendererObject;
        }
        else if (attachment->type == SP_ATTACHMENT_MESH)
        {
            spMeshAttachment* ma = (spMeshAttachment*)attachment;
            ComputeMeshVertices(slot, ma, v, pma);
            numTriangles = ma->trianglesCount;
            triangles = ma->triangles;
            region = (spAtlasRegion*)ma->rendererObject;
        }
        else
        {
            continue;
        }

        if (region)
        {
            std::string* path = (std::string*)(region->page->rendererObject);
            int vertexStride = 8;
            for (int i = 0; i < numTriangles; ++i, indexRenderOrder++)
            {
                unsigned short t1 = triangles[i * 3] * vertexStride;
                unsigned short t2 = triangles[i * 3 + 1] * vertexStride;
                unsigned short t3 = triangles[i * 3 + 2] * vertexStride;

                float x0 = v[t1], y0 = v[t1 + 1];
                float x1 = v[t2], y1 = v[t2 + 1];
                float x2 = v[t3], y2 = v[t3 + 1];

                float u0 = v[t1 + 6], v0 = v[t1 + 7];
                float u1 = v[t2 + 6], v1 = v[t2 + 7];
                float u2 = v[t3 + 6], v2 = v[t3 + 7];

                if (RenderObjects.size() <= indexRenderOrder)
                {
                    RenderObjects.resize((int)(RenderObjects.size() * 1.1) + 1, nullptr);
                }
                if (RenderObjects[indexRenderOrder] == nullptr)
                {
                    RenderObjects[indexRenderOrder] = new RenderObject();
                }
                RenderObject* ro = RenderObjects[indexRenderOrder];
                ro->src[0] = x0; ro->src[1] = y0;
                ro->src[2] = x1; ro->src[3] = y1;
                ro->src[4] = x2; ro->src[5] = y2;

                ro->dst[0] = u0; ro->dst[1] = v0;
                ro->dst[2] = u1; ro->dst[3] = v1;
                ro->dst[4] = u2; ro->dst[5] = v2;
                ro->path = path;
            }
        }
    }
    return RenderObjects;
}


static void BuildMeshData36(CustomSkeleton& sk, std::vector<float>& vbo,
                            std::vector<int>& ibo, std::vector<std::string*>& names,
                            std::vector<int>& blendRanges, float* bounds)
{
	vbo.clear(); ibo.clear(); names.clear(); blendRanges.clear();
	float minX = std::numeric_limits<float>::max();
	float maxX = std::numeric_limits<float>::lowest();
	float minY = std::numeric_limits<float>::max();
	float maxY = std::numeric_limits<float>::lowest();
	const int QUAD[6] = { 0, 1, 2, 2, 3, 0 };
	spSkeleton* super = sk.super;
	spSlot** drawOrder = super->drawOrder;
	const int slotCount = super->slotsCount;
	for (int slotIndex = 0; slotIndex < slotCount; slotIndex++)
	{
		spSlot* slot = drawOrder[slotIndex];
		if (!slot) continue;
		spAttachment* attachment = slot->attachment;
		if (!attachment) continue;
		const bool isRegion = attachment->type == SP_ATTACHMENT_REGION;
		const bool isMesh = attachment->type == SP_ATTACHMENT_MESH;
		if (!isRegion && !isMesh) continue;

		const int iboStart = (int)ibo.size();
		const size_t baseVertex = vbo.size() / 9;
		std::string* texPath = nullptr;
		const float rr0 = super->color.r * slot->color.r;
		const float gg0 = super->color.g * slot->color.g;
		const float bb0 = super->color.b * slot->color.b;
		const float aa0 = super->color.a * slot->color.a;

		if (isRegion)
		{
			spRegionAttachment* ra = (spRegionAttachment*)attachment;
			spAtlasRegion* region = (spAtlasRegion*)ra->rendererObject;
			if (!region || !region->page || !region->page->rendererObject) continue;
			texPath = (std::string*)region->page->rendererObject;
			const size_t vcount = 4;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			spRegionAttachment_computeWorldVertices(ra, slot->bone, w, 0, 9);
			float* uv = ra->uvs;
			for (size_t v = 0; v < vcount; v++)
			{
				w[v * 9 + 2] = uv[v * 2 + 0];
				w[v * 9 + 3] = uv[v * 2 + 1];
				w[v * 9 + 4] = 0;
				w[v * 9 + 5] = rr0 * ra->color.r;
				w[v * 9 + 6] = gg0 * ra->color.g;
				w[v * 9 + 7] = bb0 * ra->color.b;
				w[v * 9 + 8] = aa0 * ra->color.a;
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
			spMeshAttachment* ma = (spMeshAttachment*)attachment;
			spAtlasRegion* region = (spAtlasRegion*)ma->rendererObject;
			if (!region || !region->page || !region->page->rendererObject) continue;
			texPath = (std::string*)region->page->rendererObject;
			const size_t wvl = ma->super.worldVerticesLength;
			const size_t vcount = wvl >> 1;
			if (vcount == 0) continue;
			vbo.resize(vbo.size() + vcount * 9);
			float* w = &vbo[baseVertex * 9];
			spVertexAttachment_computeWorldVertices((spVertexAttachment*)ma, slot, 0, wvl, w, 0, 9);
			float* uv = ma->uvs;
			for (size_t v = 0; v < vcount; v++)
			{
				w[v * 9 + 2] = uv[v * 2 + 0];
				w[v * 9 + 3] = uv[v * 2 + 1];
				w[v * 9 + 4] = 0;
				w[v * 9 + 5] = rr0 * ma->color.r;
				w[v * 9 + 6] = gg0 * ma->color.g;
				w[v * 9 + 7] = bb0 * ma->color.b;
				w[v * 9 + 8] = aa0 * ma->color.a;
			}
			for (int t = 0; t < (int)ma->trianglesCount; t++)
			{
				int idx = (int)baseVertex + (int)ma->triangles[t];
				if (idx < (int)(vbo.size() / 9)) ibo.push_back(idx);
			}
			for (size_t v = 0; v < vcount; v++)
			{
				float x = w[v * 9], y = w[v * 9 + 1];
				if (x < minX) minX = x; if (x > maxX) maxX = x;
				if (y < minY) minY = y; if (y > maxY) maxY = y;
			}
		}

		int texIndex = -1;
		for (int i = 0; i < (int)names.size(); i++)
			if ((*names[i]) == (*texPath)) { texIndex = i; break; }
		if (texIndex < 0) { names.push_back(new std::string(*texPath)); texIndex = (int)names.size() - 1; }
		for (size_t v = baseVertex; v < vbo.size() / 9; v++) vbo[v * 9 + 4] = (float)texIndex;

		const int iboCount = (int)ibo.size() - iboStart;
		if (iboCount > 0)
		{
			int blendId = (int)slot->data->blendMode;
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
	BuildMeshData36(*this, vbo, ibo, names, blendRanges, nullptr);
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
	BuildMeshData36(*this, vbo, ibo, names, blendRanges, bounds);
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

std::vector<std::string*>& CustomSkeleton::GetAnimationNames()
{
    return anims;
}

std::vector<std::string*>& CustomSkeleton::GetSkinNames()
{
    return skins;
}
