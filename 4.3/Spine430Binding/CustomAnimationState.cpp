#include "CustomAnimationState.h"

CustomAnimationState::CustomAnimationState(AnimationStateData* data):AnimationState(*data)
{

}

void CustomAnimationState::SetAnimation(size_t trackIndex, const char* animationName, bool loop)
{
	layer[trackIndex] = &setAnimation(trackIndex, spine::String(animationName), loop);
}

void CustomAnimationState::SetEmptyAnimation(size_t trackIndex, float mixDuration)
{
	layer[trackIndex] = &setEmptyAnimation(trackIndex, mixDuration);
}

void CustomAnimationState::ClearTracks()
{
	clearTracks();
	layer.clear();
}

void CustomAnimationState::SetAllEmptyAnimations(float mixDuration)
{
	setEmptyAnimations(mixDuration);
	layer.clear();
}

void CustomAnimationState::ClearTrack(size_t trackIndex)
{
	clearTrack(trackIndex);
	layer.erase(trackIndex);
}

bool CustomAnimationState::Apply(Skeleton& skeleton)
{
	return apply(skeleton);
}

void CustomAnimationState::Update(float delta)
{
	update(delta);
}

void CustomAnimationState::SetStaticAnimation(size_t trackIndex, const char* animationName)
{
	layer[trackIndex] = &setAnimation(trackIndex, spine::String(animationName), false);
	layer[trackIndex]->setTimeScale(0);
}

void CustomAnimationState::SetStaticAnimationTime(size_t trackIndex, float NormalizeTime)
{
	if (layer.count(trackIndex))
	{
		auto time=layer[trackIndex]->getAnimationEnd()- layer[trackIndex]->getAnimationStart();
		if (NormalizeTime >= 1)
		{
			time *= (1 - 0.000001f);
		}
		else
		{
			time *= NormalizeTime;
		}
		layer[trackIndex]->setTrackTime(layer[trackIndex]->getAnimationStart() + time);
	}
}


