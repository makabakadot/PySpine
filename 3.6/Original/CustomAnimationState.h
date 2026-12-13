#pragma once
#include <spine/AnimationState.h>
#include <spine/Animation.h>
#include <spine/AnimationStateData.h>
#include <unordered_map>
#include <vector>
class CustomSkeleton;
class CustomAnimationState
{
public:
	CustomAnimationState(spAnimationStateData* data);
	void SetAnimation(size_t trackIndex, const char* animationName, bool loop);
	void SetEmptyAnimation(size_t trackIndex, float mixDuration);
	void ClearTracks();
	void SetAllEmptyAnimations(float mixDuration);
	void ClearTrack(size_t trackIndex);
	bool Apply(CustomSkeleton* skeleton);
	void Update(float delta);
	void SetStaticAnimation(size_t trackIndex, const char* animationName);
	void SetStaticAnimationTime(size_t trackIndex, float NormalizeTime);

	~CustomAnimationState();
private:
	spAnimationState* super;
	std::unordered_map<size_t, TrackEntry*> layer;
	spSkeleton* Skeleton;

};