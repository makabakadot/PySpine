#pragma once
#include <spine/AnimationState.h>
#include <spine/Animation.h>
#include <spine/AnimationStateData.h>
#include <unordered_map>
//#include <SpineString.h>
#include <vector>
using namespace spine;
class CustomAnimationState :public spine::AnimationState
{
public:
	CustomAnimationState(AnimationStateData* data);
	void SetAnimation(size_t trackIndex, const char* animationName, bool loop);
	void SetEmptyAnimation(size_t trackIndex, float mixDuration);
	void ClearTracks();
	void SetAllEmptyAnimations(float mixDuration);
	void ClearTrack(size_t trackIndex);
	bool Apply(Skeleton& skeleton);
	void Update(float delta);
	void SetStaticAnimation(size_t trackIndex, const char* animationName);
	void SetStaticAnimationTime(size_t trackIndex, float NormalizeTime);
private:
	std::unordered_map<size_t, TrackEntry*> layer;
	
};