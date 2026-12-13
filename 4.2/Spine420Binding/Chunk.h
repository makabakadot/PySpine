#pragma once


enum AttachmentType
{
	Region,
	Mesh,
	None
};


class DataChunk
{
public:
	DataChunk();
	~DataChunk();
	AttachmentType type;
	int IndexTexture;
	float R;
	float G;
	float B;
	float A;
	void* SlotPtr;
	void* attachmentPtr;
};