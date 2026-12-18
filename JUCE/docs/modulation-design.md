# Modulation design

This records the agreed direction for the modulation rebuild. The existing implementation is not yet the full matrix described here.

## Layout

Use the later fixed-canvas sketch loosely: retain its basic three-column composition and a large central modulation display. Use unboxed left/right carousel arrows at the outer edges to navigate modulators. Put the single shape/mode menu and time and trigger controls in an evenly spaced horizontal row below the display; visually separate the wider modulator area from the narrower matrix. Lower-page menus use the sketch’s text-and-chevron treatment with labels, tabs use an underline, and matrix destinations are text labels. Popup menus use a fixed width, item height and font size.

Each modulator has one shape/mode menu and a display appropriate to that mode:

- **LFO:** a live waveform oscilloscope, fixed-shape selection, a tempo-synced rate knob and a trigger menu.
- **Table:** an editable table initially containing a two-point rising ramp, a tempo-synced rate knob and a trigger menu. Single-click inserts a point; double-click or right-click removes an interior point; right-drag adjusts the curve of a segment. A playhead line shows the current position.
- **Steps:** an editable step display initially set to 0.5 on every step, a tempo-synced rate knob, a trigger menu and a step-count knob.
- **Envelope Follower:** a live oscilloscope of its selected input, Attack, Release, input attenuation and an input-source menu. The source is selected from a tiered popup: **Inputs → Input 1–8** and **Playback → Follow Selector, Playback 1–8**. Input 1 is the main input; input availability follows the host/device configuration.

The current Shape knob warps the selected waveform, but is not included in the new control set. Do not confuse it with the LFO shape-selection menu. Existing sessions that use the knob need a considered compatibility path. Likewise, the current table and steps share point parameters with ramp defaults; the new independent defaults must not overwrite saved patterns.

Individual Playback 1–8 sources listen immediately after their lane playback engine, **before the playback selector**. They can therefore follow an unselected lane. **Follow Selector** listens to the selector-weighted playback sum, so it follows crossfades and Stack as well as Switch. Both tap before lane FX. Unselected lanes may need to keep producing the signal for their follower even when they would otherwise be skipped for performance.

Place a mini modulation matrix to the right of the display. Each modulator can have up to eight destination routes. Each route shows the target, depth, and unipolar/bipolar choice. The list scrolls as needed; **Add Route remains fixed in place** and indicates when all eight slots are used.

## Assigning destinations

Continuous controls throughout the plugin are candidates. A right-click on an eligible control offers a modulator choice and creates a route in the same matrix. A sliderpack assignment targets the individual lane slider clicked; it does not automatically target all eight lanes.

Matrix edits and right-click assignment must use the same underlying routing state. Routes should persist in presets and DAW sessions, and removing a route must not change the destination's saved base value. The UI must not offer mappings that do not actually affect the destination.

## Behaviour and compatibility

The current implementation has dedicated record-select, playback-select and granular-position-depth modulation amounts. Preserve the sound of existing sessions when moving these into the new routing system.

Record Select has special existing behaviour: its LFO contribution is unipolar, mapped from the source's bipolar output to 0–1 before applying signed depth. The recording destination itself chooses a stepped lane after the contributions are summed. In contrast, playback currently uses bipolar LFO output. Envelope follower output is already 0–1. A migration must preserve these distinctions and not introduce duplicate modulation.

The requested per-route polarity controls how each source is interpreted for that route. Keep base values and modulation amounts distinct, and show modulation on the main controls. Mapping should combine multiple sources predictably, respect destination ranges and stepped/synced controls, and avoid allocation or locking in the audio callback.

Tempo-synced controls and dynamically changing effect/engine modes need particular care: their displayed control can refer to different parameters in different modes. Right-click must attach to the parameter represented by the control at the time of assignment, including its lane number.

## Implementation status

The modulation page has editable table and step displays, a live source display, outer carousel arrows, and a scrolling eight-slot route list with a fixed Add Route button. Table curves are stored per segment and evaluated by the modulator; the table and step displays show the current playhead. Right-clicking a supported control creates a route in the same saved state. A sliderpack route addresses the individual lane and the parameter currently represented by that slider, including synced alternatives. Routes have signed depth and independent unipolar/bipolar selection. Old dedicated selector and position-depth amounts migrate into route slots on load; record's existing unipolar LFO mapping is preserved.

The selectors are updated inside the audio loop; other destinations use the latest modulator output at the start of each audio block. Selector modulation has a position indicator. Indicators for the other controls remain to be designed. The global grain-size knob operates on multiple lane parameters and is not currently a single matrix destination; use the individual grain-size lane sliders. Individual pattern nodes and modulation-route depth controls are also not destinations.

Old shared table/step values migrate into separate pattern data. Existing DAW automation attached to the retired shared point parameters is not automatically transferred to the new independent parameters and needs a compatibility solution.
