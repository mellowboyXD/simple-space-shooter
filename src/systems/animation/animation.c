#include "animation.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>

#define ASSERT_MANAGER_NOT_NULL \
	(assert(self != NULL && "Animation Manager should not be null"))
#define ASSERT_VALID_CLIP_ID(id) \
	(assert((id) < MAX_ANIM_CLIPS && "Invalid clipId. Out of range"))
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
                clip->totalDurations = roundf(totalDurations);
                clip->frameCount = nFrames;
	}

        if (events) {
                for (size_t i = 0; i< nEvents; i++)
                        clip->events[i] = events[i];
                clip->eventCount = nEvents;
        }

        return true;
}

static AnimClip *_GetClip(AnimManager *self, AnimClipId clipId)
{
        ASSERT_MANAGER_NOT_NULL;
        ASSERT_VALID_CLIP_ID(clipId);
        if(!self || !_IsValidClipId(clipId)) {
                return NULL;
        }

        size_t index = self->clipIdToIndexMap[clipId];
        assert(index < self->count && "Should be a valid index");
        if (index >= self->count) {
                return NULL;
        }

        return self->clips + index;
}

void AnimationInit(AnimManager *self)
{
        ASSERT_MANAGER_NOT_NULL;
	self->count = 0;
        for(size_t i = 0; i < MAX_ANIM_CLIPS; i++) {
                self->clipIdToIndexMap[i] = INVALID_ANIM_INDEX;
                self->indexToClipIdMap[i] = INVALID_ANIM_CLIP_ID;
        }
}

void AnimationDeinit(AnimManager *self)
{
        ASSERT_MANAGER_NOT_NULL;
        for(size_t i = 0; i < self->count; i++) {
                AnimClipId clipId = self->indexToClipIdMap[i];
                AnimationDeleteClip(self, clipId);
        }
	self->count = 0;
}

AnimClip const *AnimationGetClip(AnimManager *self, AnimClipId clipId)
{
	AnimClip const *clip = _GetClip(self, clipId);
        assert(clip != NULL && "Clip should not be null");
        return clip;
}

bool AnimationAddFrameToClip(AnimManager *self, AnimClipId clipId,
			     AnimFrame frame)
{
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_VALID_CLIP_ID(clipId);
	if (!self || !_IsValidClipId(clipId)) {
		return false;
	}

	AnimClip *clip = _GetClip(self, clipId);
        assert(clip != NULL && "Clip should not be null");
	return _BulkAddToClip(clip, &frame, 1, NULL, 0);
}

bool AnimationBulkAddFramesToClip(AnimManager *self, AnimClipId clipId,
				  AnimFrame *frames, size_t nFrames)
{
	ASSERT_MANAGER_NOT_NULL;
        ASSERT_VALID_CLIP_ID(clipId);
	if (!self || !_IsValidClipId(clipId)) {
		return false;
	}

        AnimClip *clip = _GetClip(self, clipId);
        assert(clip != NULL && "Should be a valid clip");

	return _BulkAddToClip(clip, frames, nFrames, NULL, 0);
}

AnimClipId AnimationAddClip(AnimManager *self, AnimClip clip)
{
	ASSERT_MANAGER_NOT_NULL;
	ASSERT_CAN_ADD_NEW_CLIP;
	if (self->count >= MAX_ANIM_CLIPS) {
		return INVALID_ANIM_CLIP_ID;
	}

	self->clips[self->count] = clip;
        AnimClipId clipId = self->count;
        self->indexToClipIdMap[self->count] = clipId;
        self->clipIdToIndexMap[clipId] = self->count;

        self->count++;

	return clipId;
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

bool AnimationDeleteClip(AnimManager *self, AnimClipId clipId)
{
        ASSERT_MANAGER_NOT_NULL;
        ASSERT_VALID_CLIP_ID(clipId);
        if(!_IsValidClipId(clipId)) {
                return false;
        }

        AnimClip *clip = _GetClip(self, clipId);
        assert(clip != NULL && "Should be a valid clip");
        if (!clip) {
                return false;
        }

        free(clip->frames);
        clip->frames = NULL;

        free(clip->events);
        clip->events = NULL;

        clip->frameCount = 0;
        clip->eventCount = 0;

        size_t indexOfLastClip = self->count - 1;
        AnimClipId idOfLastClip = self->indexToClipIdMap[indexOfLastClip];
        size_t indexOfCurrentClip = self->clipIdToIndexMap[clipId];
        if(idOfLastClip != clipId) {
                // swap last clip with current clip
                AnimClip temp = self->clips[indexOfCurrentClip];
                self->clips[indexOfCurrentClip] = self->clips[indexOfLastClip];
                self->clips[indexOfLastClip] = temp;

                // update the maps
                self->clipIdToIndexMap[idOfLastClip] = indexOfCurrentClip;
                self->indexToClipIdMap[indexOfCurrentClip] = idOfLastClip;
        }
        // invalidate current clip's map
        self->indexToClipIdMap[indexOfLastClip] = INVALID_ANIM_CLIP_ID;
        self->clipIdToIndexMap[clipId] = INVALID_ANIM_INDEX;

        self->count--;

        return true;
}
