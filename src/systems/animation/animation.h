// Animation Manager
// Owns all the animation components

#ifndef ANIMATION_H
#define ANIMATION_H

#include "components.h"

constexpr AnimClipId MAX_ANIM_CLIPS = 100;
constexpr AnimClipId INVALID_ANIM_CLIP_ID = MAX_ANIM_CLIPS + 1;
constexpr AnimClipId INVALID_ANIM_INDEX = MAX_ANIM_CLIPS + 1;

// AnimEvents describes what kind of event should occur at a particular frame
typedef enum { ANIM_EVENT_SHOOT } AnimEventType;

// the animation event object and what frame it resides at
typedef struct {
	size_t frameIndex;
	AnimEventType eventType;
} AnimEvent;

// the animation clip component itself
// TODO: clip should specify its source. maybe a id like TextureId to a texture
// that shall live indefinitely.
// If texture and current frame is owned by the render component how does that
// work??
typedef struct {
	AnimFrame *frames;
	size_t frameCount;
	AnimEvent *events;
	size_t eventCount;
	bool shouldLoop;
	float totalDurations; // ms round up
} AnimClip;

typedef struct {
	AnimClip clips[MAX_ANIM_CLIPS];
	AnimClipId count;
        size_t clipIdToIndexMap[MAX_ANIM_CLIPS];
        AnimClipId indexToClipIdMap[MAX_ANIM_CLIPS];
} AnimManager;

// Public Functions

// Initializes the animation manager
void AnimationInit(AnimManager *self);

// Deinitializes the animation manager
void AnimationDeinit(AnimManager *self);

// Retrieves a Clip from the clip pool
// Could return NULL
AnimClip const *AnimationGetClip(AnimManager *self, AnimClipId clipId);

// Appends a frame to the clip specified by clipId. returns true on success
bool AnimationAddFrameToClip(AnimManager *self, AnimClipId clipId,
			     AnimFrame frame);

// Appends multiple frames to the clip specified by clipId. returns true on success
bool AnimationBulkAddFramesToClip(AnimManager *self, AnimClipId clipId,
				  AnimFrame frames[], size_t nFrames);

// Add an animation clip to the pool. Returns the ID of the new clip
// if failure, returns INVALID_ANIM_CLIP_ID
AnimClipId AnimationAddClip(AnimManager *self, AnimClip clip);

// TODO: Append Events to clips
// TODO: Retrieve Events from clip
// TODO: Initialize the manager in coordinator and provide a reference that can
// be used or a helper function to retrieve clips inside coordinator

// creates an empty animation clip and return its ID. the AnimClip struct is zero-initialized
// if we could not create clip, INVALID_CLIP_ID is returned
AnimClipId AnimationCreateEmptyClip(AnimManager *self);

// creates a new animation clip with some data and return its ID
// ID is INVALID_ANIM_CLIP_ID on failure
AnimClipId AnimationCreateClip(AnimManager *self, bool shouldLoop,
			       AnimFrame *frames, size_t nFrames,
			       AnimEvent *events, size_t nEvents);

// TODO: implement this function
bool AnimationDeleteClip(AnimManager *self, AnimClipId clipId);

#endif // ANIMATION_H
