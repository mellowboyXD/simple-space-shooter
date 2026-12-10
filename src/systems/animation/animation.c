#include "animation.h"
#include <assert.h>
#include <stdlib.h>

#define ASSERT_MANAGER_NOT_NULL \
	(assert(self != NULL && "Animation Manager should not be null"))
#define ASSERT_VALID_CLIP_ID(manager, id) \
	(assert((id) < (self->count) && "Invalid clipId. Out of range"))
#define ASSERT_CAN_ADD_NEW_CLIP                 \
	(assert(self->count < MAX_ANIM_CLIPS && \
		"Not enough space to add new clip"))

// validates if a clipId is valid or not
static bool _IsValidClipId(AnimClipId clipId)
{
	return clipId < MAX_ANIM_CLIPS;
}

// TODO: question: should the total number of frames be capped?
// if game is running at 60FPS only 60 frames should be rendered or are these
// comepletely different items?


// adds frames and events to an animation clip while also calculating the
// total duration of that clip.
// returns true on success, false otherwise
static bool _BulkAddToClip(AnimClip *clip, AnimFrame *frames, size_t nFrames,
			   AnimEvent *events, size_t nEvents)
{
	if (!clip)
		return false;

	if (frames) {
                float totalDurations = 0.0f;
		for (size_t i = 0; i < nFrames; i++) {
			clip->frames[i] = frames[i];
                        totalDurations += frames[i].duration;
		}
                clip->totalDurations = totalDurations;
	}

        if (events) {
                for (size_t i = 0; i< nEvents; i++)
                        clip->events[i] = events[i];
        }

        return true;
}

void AnimationInit(AnimManager *self)
{
	self->count = 0;
}

void AnimationDeinit(AnimManager *self)
{
	self->count = 0;
}

AnimClip const *AnimationGetClip(AnimManager *self, AnimClipId clipId)
{
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_VALID_CLIP_ID(self, clipId);
	if (!self || clipId >= self->count) {
		return NULL;
	}

	return self->clips + clipId;
}

bool AnimationAddFrameToClip(AnimManager *self, AnimClipId clipId,
			     AnimFrame frame)
{
        // TODO: update to use local _BulkAddToClip function
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_VALID_CLIP_ID(self, clipId);
	if (!self || clipId >= self->count) {
		return false;
	}

	AnimClip *clip = self->clips + clipId;
	clip->frames[clip->frameCount++] = frame;
	return true;
}

bool AnimationBulkAddFramesToClip(AnimManager *self, AnimClipId clipId,
				  AnimFrame *frames, size_t nFrames)
{
        // TODO: update to use local _BulkAddToClip function
	ASSERT_MANAGER_NOT_NULL;

	for (size_t i = 0; i < nFrames; i++) {
		if (!AnimationAddFrameToClip(self, clipId, frames[i])) {
			return false;
		}
	}

	return true;
}

AnimClipId AnimationAddClip(AnimManager *self, AnimClip clip)
{
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_CAN_ADD_NEW_CLIP;
	if (self->count >= MAX_ANIM_CLIPS) {
		return INVALID_ANIM_CLIP_ID;
	}

	self->clips[self->count++] = clip;
	return self->count - 1;
}

AnimClipId AnimationCreateEmptyClip(AnimManager *self)
{
        return AnimationCreateClip(self, false, NULL, 0, NULL, 0);
}

AnimClipId AnimationCreateClip(AnimManager *self, bool shouldLoop,
			       AnimFrame *frames, size_t nFrames,
			       AnimEvent *events, size_t nEvents)
{
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_CAN_ADD_NEW_CLIP;

	if (self->count >= MAX_ANIM_CLIPS) {
		return INVALID_ANIM_CLIP_ID;
	}

	AnimClip clip = { .shouldLoop = shouldLoop };

	if (nFrames > 0) {
		clip.frames = malloc(sizeof(*clip.frames) * nFrames);
		if (!clip.frames) {
			return INVALID_ANIM_CLIP_ID;
		}
	}

	if (nEvents > 0) {
		clip.events = malloc(sizeof(*clip.events) * nEvents);
		if (!clip.events) {
			free(clip.frames);
			return INVALID_ANIM_CLIP_ID;
		}
	}

        if (!_BulkAddToClip(&clip, frames, nFrames, events, nEvents)) {
                free(clip.frames);
                free(clip.events);
                return INVALID_ANIM_CLIP_ID;
        }

        AnimClipId id = AnimationAddClip(self, clip);
	if (!_IsValidClipId(id)) {
		free(clip.frames);
		free(clip.events);
		return INVALID_ANIM_CLIP_ID;
	}

        return id;
}
