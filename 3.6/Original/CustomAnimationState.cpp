#include "CustomAnimationState.h"
#include "CustomSkeleton.h"
CustomAnimationState::CustomAnimationState(spAnimationStateData* data)
{
	super = spAnimationState_create(data);
}

void CustomAnimationState::SetAnimation(size_t trackIndex, const char* animationName, bool loop)
{
	layer[trackIndex] = spAnimationState_setAnimationByName(this->super,trackIndex, animationName, loop);
}

void CustomAnimationState::SetEmptyAnimation(size_t trackIndex, float mixDuration)
{
	layer[trackIndex] = spAnimationState_setEmptyAnimation(this->super,trackIndex, mixDuration);
}

void CustomAnimationState::ClearTracks()
{
	spAnimationState_clearTracks(this->super);
	layer.clear();
}

void CustomAnimationState::SetAllEmptyAnimations(float mixDuration)
{
	spAnimationState_setEmptyAnimations(this->super,mixDuration);
	layer.clear();
}

void CustomAnimationState::ClearTrack(size_t trackIndex)
{
	spAnimationState_clearTrack(this->super,trackIndex);
	layer.erase(trackIndex);
}

bool CustomAnimationState::Apply(CustomSkeleton* skeleton)
{
	return spAnimationState_apply(this->super,skeleton->super);
}

void CustomAnimationState::Update(float delta)
{
	spAnimationState_update(this->super, delta);
}

void CustomAnimationState::SetStaticAnimation(size_t trackIndex, const char* animationName)
{
	layer[trackIndex] = spAnimationState_setAnimationByName(this->super,trackIndex, animationName, true);
	layer[trackIndex]->timeScale=0;
}

void CustomAnimationState::SetStaticAnimationTime(size_t trackIndex, float NormalizeTime)
{
	if (layer.count(trackIndex))
	{
		auto time=layer[trackIndex]->animationEnd- layer[trackIndex]->animationStart;
		if (NormalizeTime >= 1)
		{
			time *= (1 - 0.000001f);
		}
		else
		{
			time *= NormalizeTime;
		}
		layer[trackIndex]->trackTime=layer[trackIndex]->animationStart + time;
	}
}

CustomAnimationState::~CustomAnimationState()
{
	layer.clear();
	spAnimationState_dispose(super);
	this->Skeleton = nullptr;
	this->super = nullptr;
}


