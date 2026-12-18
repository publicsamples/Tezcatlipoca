# Future recording memory settings

Status: approved direction; not yet implemented. The current 5/10/30-second Max Record control and preallocated recording engine remain in place until the replacement is ready.

## Proposed controls

- A user-set per-instance RAM budget in Settings, with an absolute ceiling of 4 GB for the plug-in’s own memory. The ceiling is not the default reservation; account for recording/playback buffers, engines, effects and temporary allocations.
- Max Record should offer durations up to two minutes; the record-length controls offer only musical divisions that fit the selected limit, current tempo and available memory.
- A display of memory currently reserved and the estimated theoretical maximum required by the current tempo, sample rate, channel count, lane lengths and engine settings. The estimate must include both capture and playback storage and relevant engine overhead.

The musical maximum limits the divisions offered by per-lane record length controls. A separate RAM ceiling is still needed: a fixed number of bars takes much more memory at a very slow tempo or high sample rate. Calculate availability across all eight lanes, including simultaneous capture and playback. Limit the record-length controls to divisions that fit rather than repeatedly displaying an oversized-length warning. Any automatically adjusted selection must be visible and must end on a musical division, never an arbitrary time. Account for automation and restored settings as well as direct manipulation.

## Safe transitions

- Determine and reserve the required memory before starting a take. Do not allocate, resize or free large audio buffers on the real-time audio thread.
- Never cut off an in-progress take merely because tempo, sample rate, the RAM budget or another setting changed. Existing captured audio should remain intact.
- If tempo changes during a take, one candidate policy is to retain the start-tempo duration/reservation until that take finishes, then recalculate availability for the next take. This avoids an incomplete take but means its duration may temporarily no longer match the new tempo; make that visible. Test and confirm this policy before implementation.
- If an existing setting becomes unavailable after a tempo or limit change, constrain the next take to the longest available musical division and ensure the effective value is visible. Preserve in-progress takes and do not silently cut them to an arbitrary duration. Define host automation and preset restoration behaviour before implementation.
- Reducing the RAM budget cannot require discarding active or completed audio without an explicit policy. Account for current usage, pending changes and transient memory needed during any buffer replacement; do not promise a lower ceiling before resources have actually been released.
- Define transport, tempo and sample-rate changes, host state restore, low-memory/allocation failure, standalone tempo, and time-signature/bar interpretation before enabling the feature.

An early selector departure may intentionally produce a take shorter than its configured maximum. The constraint here is that the memory safety limit must not unexpectedly truncate a take in the middle of an otherwise allowed musical duration.
