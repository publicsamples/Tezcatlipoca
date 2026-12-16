# Future recording memory settings

Status: design for later consideration. The current 5/10/30-second Max Record control and current recording engine remain unchanged. Implement this only if testing shows the existing limit is insufficient.

## Proposed controls

- A user-set RAM budget for recording and playback buffers.
- A musical maximum recording length, expressed in the same tempo divisions as the rest of the plug-in.
- A display of memory currently reserved and the estimated theoretical maximum required by the current tempo, sample rate, channel count, lane lengths and engine settings. The estimate must include both capture and playback storage and relevant engine overhead.

The musical maximum limits the divisions offered by per-lane record length controls. A separate RAM ceiling is still needed: a fixed number of bars takes much more memory at a very slow tempo or high sample rate. Calculate availability across all eight lanes, including simultaneous capture and playback. If a desired division would exceed the budget, show that it is unavailable and indicate the longest division that fits; do not silently truncate a musical take at an arbitrary time.

## Safe transitions

- Determine and reserve the required memory before starting a take. Do not allocate, resize or free large audio buffers on the real-time audio thread.
- Never cut off an in-progress take merely because tempo, sample rate, the RAM budget or another setting changed. Existing captured audio should remain intact.
- If tempo changes during a take, one candidate policy is to retain the start-tempo duration/reservation until that take finishes, then recalculate availability for the next take. This avoids an incomplete take but means its duration may temporarily no longer match the new tempo; make that visible. Test and confirm this policy before implementation.
- If a setting becomes unavailable, preserve the user's selection and clearly indicate why a new take cannot start with it; do not silently substitute a shorter musical length. Increasing the budget or choosing an available length can resolve it. Define what the lane does in the meantime as part of the implementation.
- Reducing the RAM budget cannot require discarding active or completed audio without an explicit policy. Account for current usage, pending changes and transient memory needed during any buffer replacement; do not promise a lower ceiling before resources have actually been released.
- Define transport, tempo and sample-rate changes, host state restore, low-memory/allocation failure, standalone tempo, and time-signature/bar interpretation before enabling the feature.

An early selector departure may intentionally produce a take shorter than its configured maximum. The constraint here is that the memory safety limit must not unexpectedly truncate a take in the middle of an otherwise allowed musical duration.
