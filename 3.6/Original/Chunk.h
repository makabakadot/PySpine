#pragma once


enum cAttachmentType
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
	cAttachmentType type;
	int IndexTexture;
	float R;
	float G;
	float B;
	float A;
	void* SlotPtr;
	void* attachmentPtr;
};