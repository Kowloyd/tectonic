#pragma once
// RANDOMIZE. Not random numbers: new sounds are bred from two factory sounds and then mutated,
// variations stay around the sound that is playing. The same seed always gives the same result.
#include "Preset.h"

namespace tecton
{
enum class RandomScope { All, Engines, Tectonics, Effects };

/** Moves the sound around where it is. amount 0..1. Never touches the player's settings, mute, solo or routing switches. */
Preset randomVariation (const Preset& base, uint32_t seed, float amount, RandomScope scope = RandomScope::All);
/** Breeds a new sound. heavy: both parents use TECTONICS; otherwise from the whole bank. */
Preset randomSound (uint32_t seed, bool heavy = true);
/** Plays the sound silently, off-line, and sets its level. Returns false when it is practically silent. Allocates: not for the audio thread. */
bool autoLevel (Preset&);
/** randomSound / randomVariation with levelling; tries further seeds until the result is audible. */
Preset makeRandomSound (uint32_t seed, bool heavy = true);
Preset makeVariation (const Preset& base, uint32_t seed, float amount, RandomScope scope = RandomScope::All);
} // namespace tecton
