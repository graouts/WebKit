/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#if ENABLE(THREADED_ANIMATIONS)

#include "RemoteAnimationTimeline.h"
#include "RemoteProgressBasedTimeline.h"
#include <WebCore/AcceleratedEffect.h>
#include <WebCore/WebAnimationTime.h>
#include <wtf/JSONValues.h>
#include <wtf/RefCounted.h>
#include <wtf/TZoneMalloc.h>

namespace WebKit {

// The web process plays an animation played by its trigger in the remote layer tree from the same time.
struct RemoteAnimationTriggerActivation {
    WebCore::ProcessIdentifier processIdentifier;
    WebCore::WebAnimationIdentifier animationIdentifier;
    WebCore::WebAnimationTime activationTime;
};

class RemoteAnimation : public RefCounted<RemoteAnimation> {
    WTF_MAKE_TZONE_ALLOCATED(RemoteAnimation);
public:
    static Ref<RemoteAnimation> create(const WebCore::AcceleratedEffect&, const RemoteAnimationTimeline&, const RemoteProgressBasedTimeline* triggerTimeline);

    const RemoteAnimationTimeline& timeline() const LIFETIME_BOUND { return m_timeline.get(); }
    const RemoteProgressBasedTimeline* triggerTimeline() const { return m_triggerTimeline.get(); }

    const OptionSet<WebCore::AcceleratedEffectProperty>& animatedProperties() const LIFETIME_BOUND { return m_effect->animatedProperties(); }
    const Vector<WebCore::AcceleratedEffect::Keyframe>& keyframes() const LIFETIME_BOUND { return m_effect->keyframes(); }
    bool isPaused() const { return m_playbackState.paused; }

    // Animations awaiting a trigger that the remote layer tree evaluates are played as soon as it activates.
    bool isAwaitingTrigger() const { return m_triggerState == TriggerState::AwaitingActivation; }
    // Returns the activation if the trigger activated and played the animation.
    std::optional<RemoteAnimationTriggerActivation> updateTrigger();
    // The web process is not immediately aware that a trigger activated in the remote layer tree, so the
    // animation it replaces may still be awaiting its trigger. It keeps playing in that case.
    void preserveTriggerActivation(const RemoteAnimation& replacedAnimation);

    void apply(WebCore::AcceleratedEffectValues&, Seconds timeOffset = 0_s);
    WebCore::AcceleratedEffect::TransformRelatedValueChanges transformRelatedValueChanges(Seconds samplingIntervalDuration) const;

    Ref<JSON::Object> toJSONForTesting() const;

private:
    RemoteAnimation(const WebCore::AcceleratedEffect&, const RemoteAnimationTimeline&, const RemoteProgressBasedTimeline* triggerTimeline);

    enum class TriggerState : uint8_t { None, AwaitingActivation, Activated };

    const Ref<const WebCore::AcceleratedEffect> m_effect;
    const Ref<const RemoteAnimationTimeline> m_timeline;
    const RefPtr<const RemoteProgressBasedTimeline> m_triggerTimeline;
    WebCore::AcceleratedEffect::PlaybackState m_playbackState;
    TriggerState m_triggerState;
};

} // namespace WebKit

#endif // ENABLE(THREADED_ANIMATIONS)
