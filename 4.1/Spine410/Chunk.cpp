#include "Chunk.h"




DataChunk::DataChunk()
{
	type = None;
	R = 1.0f;
	G = 1.0f;
	B = 1.0f;
	A = 1.0f;
	attachmentPtr = nullptr;
	SlotPtr = nullptr;
	IndexTexture = -1;
}

DataChunk::~DataChunk()
{
	if (attachmentPtr != nullptr)
	{
		attachmentPtr = nullptr;
	}

}
